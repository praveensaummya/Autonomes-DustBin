import 'dart:async';
import 'dart:io';
import 'dart:convert';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:geolocator/geolocator.dart';
import 'package:http/http.dart' as http;
import 'package:camera/camera.dart';
import 'package:image/image.dart' as img;
import 'package:sensors_plus/sensors_plus.dart';
import 'package:tflite_flutter/tflite_flutter.dart';
import 'planner.dart';

void main() => runApp(const MountedApp());

class MountedApp extends StatelessWidget {
  const MountedApp({super.key});
  @override
  Widget build(BuildContext context) => MaterialApp(
        title: 'Rover Mounted',
        theme: ThemeData.dark(),
        home: const MountedPage(),
      );
}

class MountedPage extends StatefulWidget {
  const MountedPage({super.key});
  @override
  State<MountedPage> createState() => _MountedPageState();
}

class Landmark3D {
  final String id;
  final String type;
  final double x;
  final double y;
  final double z;
  final double w;
  final double h;
  final double d;
  final double confidence;

  const Landmark3D({
    required this.id,
    required this.type,
    required this.x,
    required this.y,
    this.z = 0,
    this.w = 500,
    this.h = 800,
    this.d = 500,
    this.confidence = 1,
  });

  Map<String, dynamic> toJson() => {
        'id': id,
        'type': type,
        'x': x,
        'y': y,
        'z': z,
        'w': w,
        'h': h,
        'd': d,
        'confidence': confidence,
      };
}

class _MountedPageState extends State<MountedPage> {
  String _status = 'idle';
  final _ipCtrl = TextEditingController(text: '192.168.4.1');
  Timer? _timer;
  final Map<String, dynamic> _data = {};
  StreamSubscription<AccelerometerEvent>? _accelSub;
  StreamSubscription<GyroscopeEvent>? _gyroSub;
  StreamSubscription<MagnetometerEvent>? _magSub;
  StreamSubscription<Position>? _gpsSub;
  CameraController? _cam;
  String _aiStatus = 'AI idle';
  Interpreter? _interpreter;
  HttpServer? _server;
  Uint8List? _latestFrame;
  final List<HttpResponse> _mjpegClients = [];
  Timer? _captureTimer;
  String _serverUrl = 'not started';
  final List<Point2> obstacles = [];
  final List<Landmark3D> landmarks = [];
  List<Point2> path = [];
  Point2? goal;
  String editMode = 'goal';
  String landmarkType = 'furniture';
  Point2 pose = Point2(0, 0);

  String get base => 'http://${_ipCtrl.text}';

  void startSensors() {
    _accelSub?.cancel();
    _gyroSub?.cancel();
    _magSub?.cancel();
    _accelSub = accelerometerEventStream(samplingPeriod: SensorInterval.normalInterval).listen((e) {
      _data['ax'] = e.x;
      _data['ay'] = e.y;
      _data['az'] = e.z;
    });
    _gyroSub = gyroscopeEventStream(samplingPeriod: SensorInterval.normalInterval).listen((e) {
      _data['gx'] = e.x;
      _data['gy'] = e.y;
      _data['gz'] = e.z;
    });
    _magSub = magnetometerEventStream(samplingPeriod: SensorInterval.normalInterval).listen((e) {
      _data['mx'] = e.x;
      _data['my'] = e.y;
      _data['mz'] = e.z;
    });
    _timer?.cancel();
    _timer = Timer.periodic(const Duration(milliseconds: 500), (_) async {
      try {
        await http.post(Uri.parse('$base/phone-data'), headers: {'Content-Type': 'application/json'}, body: jsonEncode(_data));
        final r = await http.get(Uri.parse('$base/pose'));
        final j = jsonDecode(r.body);
        if (mounted) setState(() { pose = Point2((j['x'] as num).toDouble(), (j['y'] as num).toDouble()); });
      } catch (_) {
        if (mounted) setState(() => _status = 'sensor upload failed');
      }
    });
    setState(() => _status = 'IMU sensors running');
  }

  Future<void> startGps() async {
    if (!await Geolocator.isLocationServiceEnabled()) {
      await Geolocator.openLocationSettings();
      if (mounted) setState(() => _status = 'GPS disabled');
      return;
    }

    var permission = await Geolocator.checkPermission();
    if (permission == LocationPermission.denied) {
      permission = await Geolocator.requestPermission();
    }
    if (permission == LocationPermission.denied ||
        permission == LocationPermission.deniedForever) {
      if (mounted) setState(() => _status = 'GPS permission denied');
      return;
    }

    _gpsSub?.cancel();
    const settings = LocationSettings(
      accuracy: LocationAccuracy.best,
      distanceFilter: 1,
    );
    _gpsSub = Geolocator.getPositionStream(locationSettings: settings).listen((position) {
      _data['lat'] = position.latitude;
      _data['lng'] = position.longitude;
      _data['gps_accuracy'] = position.accuracy;
      if (mounted) setState(() => _status = 'GPS ${position.latitude.toStringAsFixed(6)}, ${position.longitude.toStringAsFixed(6)}');
    }, onError: (_) {
      if (mounted) setState(() => _status = 'GPS unavailable');
    });
  }

  Future<void> _loadAi() async {
    try {
      _interpreter?.close();
      final options = InterpreterOptions()..threads = 4;
      _interpreter = await Interpreter.fromAsset(
        'assets/models/model.tflite',
        options: options,
      );
      options.delete();
      final input = _interpreter!.getInputTensors().first;
      final outputs = _interpreter!.getOutputTensors();
      if (mounted) {
        setState(() {
          _aiStatus =
              'AI loaded: input ${input.shape} ${input.type.name}; '
              'outputs ${outputs.map((tensor) => '${tensor.shape} ${tensor.type.name}').join(', ')}';
        });
      }
    } catch (e) {
      if (mounted) setState(() => _aiStatus = 'AI model unavailable: $e');
    }
  }

  Future<void> _runAiInference(Uint8List jpegBytes) async {
    final interpreter = _interpreter;
    if (interpreter == null) return;

    try {
      final image = img.decodeImage(jpegBytes);
      if (image == null) return;

      final inputTensor = interpreter.getInputTensors().first;
      final inputShape = inputTensor.shape;
      if (inputShape.length != 4) {
        if (mounted) setState(() => _aiStatus = 'AI: unsupported input shape $inputShape');
        return;
      }

      final bool channelsLast = inputShape[3] == 1 ||
          inputShape[3] == 3 ||
          inputShape[3] == 4;
      final int height = channelsLast ? inputShape[1] : inputShape[2];
      final int width = channelsLast ? inputShape[2] : inputShape[3];
      final int channels = channelsLast ? inputShape[3] : inputShape[1];
      if (height <= 0 || width <= 0 || channels <= 0) return;

      final resized = img.copyResize(image, width: width, height: height);
      Object input;
      if (channelsLast) {
        input = _buildNhwcInput(resized, channels, inputTensor.type);
      } else {
        input = _buildNchwInput(resized, channels, inputTensor.type);
      }

      final outputTensor = interpreter.getOutputTensors().first;
      final outputShape = outputTensor.shape;
      Object output;
      if (outputTensor.type == TensorType.float32 ||
          outputTensor.type == TensorType.float16 ||
          outputTensor.type == TensorType.float64) {
        output = List<double>.filled(
          Tensor.computeNumElements(outputShape),
          0,
        ).reshape(outputShape);
      } else {
        output = List<int>.filled(
          Tensor.computeNumElements(outputShape),
          0,
        ).reshape(outputShape);
      }

      interpreter.run(input, output);
      final values = _flattenOutput(output).toList();
      if (values.isEmpty) return;

      double bestValue = double.negativeInfinity;
      int bestIndex = 0;
      for (var i = 0; i < values.length; i++) {
        final value = (values[i] as num).toDouble();
        if (value > bestValue) {
          bestValue = value;
          bestIndex = i;
        }
      }

      var label = 'class $bestIndex';
      try {
        final labels = await rootBundle.loadString('assets/models/labels.txt');
        final lines = labels.split(RegExp(r'\r?\n')).where((line) => line.trim().isNotEmpty).toList();
        if (bestIndex < lines.length) label = lines[bestIndex].trim();
      } catch (_) {}

      if (mounted) {
        setState(() => _aiStatus =
            'AI: $label (${bestValue.toStringAsFixed(3)})');
      }
    } catch (e) {
      if (mounted) setState(() => _aiStatus = 'AI inference failed: $e');
    }
  }

  Object _buildNhwcInput(img.Image image, int channels, TensorType type) {
    final pixels = List.generate(
      1,
      (_) => List.generate(
        image.height,
        (y) => List.generate(
          image.width,
          (x) => List.generate(channels, (channel) {
            final pixel = image.getPixel(x, y);
            final source = channel == 0
                ? pixel.r
                : channel == 1
                    ? pixel.g
                    : pixel.b;
            return _toTensorValue(source.toDouble(), type);
          }),
        ),
      ),
    );
    return pixels;
  }

  Object _buildNchwInput(img.Image image, int channels, TensorType type) {
    final pixels = List.generate(
      1,
      (_) => List.generate(
        channels,
        (channel) => List.generate(
          image.height,
          (y) => List.generate(image.width, (x) {
            final pixel = image.getPixel(x, y);
            final source = channel == 0
                ? pixel.r
                : channel == 1
                    ? pixel.g
                    : pixel.b;
            return _toTensorValue(source.toDouble(), type);
          }),
        ),
      ),
    );
    return pixels;
  }

  num _toTensorValue(double pixel, TensorType type) {
    if (type == TensorType.float32 ||
        type == TensorType.float16 ||
        type == TensorType.float64) {
      return pixel / 255.0;
    }
    if (type == TensorType.uint8) return pixel.round();
    if (type == TensorType.int8) return (pixel - 128).round();
    if (type == TensorType.int32) return pixel.round();
    throw ArgumentError('Unsupported input tensor type: $type');
  }

  Iterable<Object> _flattenOutput(Object value) sync* {
    if (value is Iterable) {
      for (final item in value) {
        yield* _flattenOutput(item);
      }
    } else {
      yield value;
    }
  }

  Future<void> startCam() async {
    final cams = await availableCameras();
    if (cams.isEmpty) return;
    _cam = CameraController(cams.first, ResolutionPreset.medium, enableAudio: false);
    await _cam!.initialize();
    await _startServer();
    _startCapture();
    setState(() {});
  }

  void plan() {
    if (goal == null) return;
    setState(() => path = GridAStar.plan(start: pose, goal: goal!, obstacles: obstacles));
  }

  Future<void> sendPath() async {
    for (final p in path) {
      try { await http.get(Uri.parse('$base/waypoint?x=${p.x.toStringAsFixed(0)}&y=${p.y.toStringAsFixed(0)}')); } catch (_) {}
    }
    setState(() => _status = 'sent ${path.length} waypoints');
  }

  Future<void> _startServer() async {
    try {
      _server = await HttpServer.bind(InternetAddress.anyIPv4, 8080);
      _server!.listen((req) async {
        if (req.uri.path == '/snapshot') {
          final bytes = _latestFrame;
          if (bytes == null) { req.response.statusCode = 404; await req.response.close(); return; }
          req.response.headers.contentType = ContentType('image', 'jpeg');
          req.response.add(bytes);
          await req.response.close();
        } else if (req.uri.path == '/stream') {
          req.response.headers.contentType = ContentType('multipart', 'x-mixed-replace', parameters: {'boundary': 'frame'});
          _mjpegClients.add(req.response);
          req.response.done.then((_) => _mjpegClients.remove(req.response));
        } else {
          req.response.headers.contentType = ContentType.html;
          req.response.write('<html><body><h3>Rover Mounted Camera</h3><img src="/snapshot" width="100%"></body></html>');
          await req.response.close();
        }
      });
      final ip = await _localIp();
      setState(() => _serverUrl = 'http://$ip:8080/snapshot');
    } catch (e) {
      setState(() => _serverUrl = 'server error: $e');
    }
  }

  Future<String> _localIp() async {
    try {
      final ifaces = await NetworkInterface.list(type: InternetAddressType.IPv4);
      for (final i in ifaces) {
        for (final a in i.addresses) {
          if (!a.isLoopback) return a.address;
        }
      }
    } catch (_) {}
    return '127.0.0.1';
  }

  void _startCapture() {
    _captureTimer?.cancel();
    _captureTimer = Timer.periodic(const Duration(seconds: 1), (_) async {
      if (_cam == null || !_cam!.value.isInitialized) return;
      try {
        final file = await _cam!.takePicture();
        final bytes = await file.readAsBytes();
        setState(() => _latestFrame = bytes);
        await _runAiInference(bytes);
        for (final c in List<HttpResponse>.from(_mjpegClients)) {
          try {
            c.write('--frame\r\nContent-Type: image/jpeg\r\nContent-Length: ${bytes.length}\r\n\r\n');
            c.add(bytes);
            c.write('\r\n');
            await c.flush();
          } catch (_) { _mjpegClients.remove(c); }
        }
      } catch (_) {}
    });
  }

  Future<void> _uploadObstacles() async {
    try {
      await http.post(Uri.parse('$base/obstacles'), headers: {'Content-Type':'application/json'}, body: jsonEncode({'obs': obstacles.map((o) => {'x': o.x, 'y': o.y}).toList()}));
    } catch (_) {}
  }

  Future<void> _uploadMap() async {
    try {
      final map = {
        'version': 3,
        'units': 'mm',
        'room': {'width': 5000, 'height': 5000},
        'home': goal == null ? null : {'x': goal!.x, 'y': goal!.y, 'z': 0},
        'path': path.map((point) => {'x': point.x, 'y': point.y, 't': 0}).toList(),
        'obstacles': obstacles.map((point) => {
              'x': point.x,
              'y': point.y,
              'w': 200,
              'h': 200,
              'd': 200,
            }).toList(),
        'landmarks': landmarks.map((landmark) => landmark.toJson()).toList(),
      };
      await http.post(
        Uri.parse('$base/map-upload'),
        headers: {'Content-Type': 'application/json'},
        body: jsonEncode(map),
      );
      await http.post(
        Uri.parse('$base/obstacles'),
        headers: {'Content-Type': 'application/json'},
        body: jsonEncode({
          'obs': obstacles.map((point) => {
                'x': point.x,
                'y': point.y,
                'w': 200,
                'h': 200,
                'd': 200,
              }).toList(),
        }),
      );
      setState(() => _status = 'Map v3 uploaded');
    } catch (_) {}
  }

  @override
  void dispose() {
    _accelSub?.cancel();
    _gyroSub?.cancel();
    _magSub?.cancel();
    _gpsSub?.cancel();
    _timer?.cancel();
    _captureTimer?.cancel();
    _server?.close(force: true);
    _cam?.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text('Rover Mounted')),
      body: SingleChildScrollView(
        child: Column(children: [
          Padding(padding: const EdgeInsets.all(8), child: TextField(controller: _ipCtrl, decoration: const InputDecoration(labelText: 'ESP32 IP'))),
          if (_cam != null && _cam!.value.isInitialized)
            AspectRatio(aspectRatio: _cam!.value.aspectRatio, child: CameraPreview(_cam!)),
          Wrap(spacing: 8, runSpacing: 8, children: [
            ElevatedButton(onPressed: startCam, child: const Text('Camera')),
            ElevatedButton(onPressed: _loadAi, child: const Text('Load AI')),
            ElevatedButton(onPressed: startSensors, child: const Text('Start IMU')),
            ElevatedButton(onPressed: startGps, child: const Text('Get GPS')),
            ElevatedButton(onPressed: plan, child: const Text('Plan A*')),
            ElevatedButton(onPressed: sendPath, child: const Text('Send Path')),
            ElevatedButton(onPressed: () => setState(() { obstacles.clear(); landmarks.clear(); path.clear(); goal = null; }), child: const Text('Clear')),
            ElevatedButton(onPressed: () => setState(() => editMode = 'goal'), child: const Text('Goal')),
            ElevatedButton(onPressed: () => setState(() => editMode = 'obstacle'), child: const Text('Obstacle')),
            ElevatedButton(onPressed: () => setState(() => editMode = 'landmark'), child: const Text('Landmark')),
            DropdownButton<String>(
              value: landmarkType,
              items: const [
                DropdownMenuItem(value: 'door', child: Text('Door')),
                DropdownMenuItem(value: 'window', child: Text('Window')),
                DropdownMenuItem(value: 'wall', child: Text('Wall')),
                DropdownMenuItem(value: 'furniture', child: Text('Furniture')),
                DropdownMenuItem(value: 'charging_dock', child: Text('Dock')),
              ],
              onChanged: (value) => setState(() => landmarkType = value ?? 'furniture'),
            ),
            ElevatedButton(onPressed: _uploadMap, child: const Text('Upload Map')),
            ElevatedButton(onPressed: _uploadObstacles, child: const Text('Upload Obs')),
          ]),
          Text(_status),
          Text(_serverUrl, style: const TextStyle(fontSize: 12)),
          Text(_aiStatus, style: const TextStyle(fontSize: 12)),
          GestureDetector(
            onTapDown: (d) {
              final box = context.findRenderObject() as RenderBox;
              final local = box.globalToLocal(d.globalPosition);
              if (editMode == 'landmark') {
                setState(() {
                  landmarks.add(Landmark3D(
                    id: '${landmarkType}_${landmarks.length + 1}',
                    type: landmarkType,
                    x: local.dx * 5,
                    y: (320 - local.dy) * 5,
                    w: landmarkType == 'wall' ? 2000 : 500,
                    h: landmarkType == 'door' ? 2100 : landmarkType == 'window' ? 1200 : 800,
                    d: landmarkType == 'wall' ? 100 : 500,
                  ));
                });
              } else if (editMode == 'goal') {
                setState(() { goal = Point2(local.dx * 5, (320 - local.dy) * 5); });
              } else {
                setState(() { obstacles.add(Point2(local.dx * 5, (320 - local.dy) * 5)); });
              }
            },
            onDoubleTapDown: (d) {
              final box = context.findRenderObject() as RenderBox;
              final local = box.globalToLocal(d.globalPosition);
              setState(() { obstacles.add(Point2(local.dx * 5, (320 - local.dy) * 5)); });
            },
            onLongPressStart: (d) {
              final box = context.findRenderObject() as RenderBox;
              final local = box.globalToLocal(d.globalPosition);
              if (editMode == 'landmark' && landmarks.isNotEmpty) {
                Landmark3D? nearest;
                double best = 1e9;
                for (final landmark in landmarks) {
                  final dx = 160 + landmark.x / 5 - local.dx;
                  final dy = 160 - landmark.y / 5 - local.dy;
                  final dd = dx * dx + dy * dy;
                  if (dd < best) { best = dd; nearest = landmark; }
                }
                if (nearest != null && best < 24 * 24) {
                  setState(() => landmarks.remove(nearest));
                }
                return;
              }
              if (obstacles.isEmpty) return;
              Point2? nearest; double best=1e9;
              for (final o in obstacles) {
                final dx = (160 + o.x/5) - local.dx;
                final dy = (160 - o.y/5) - local.dy;
                final dd = dx*dx + dy*dy;
                if (dd < best) { best=dd; nearest=o; }
              }
              if (nearest != null && best < 24 * 24) setState(() => obstacles.remove(nearest));
            },
            child: CustomPaint(size: const Size(320,320), painter: _MapPainter(pose, obstacles, landmarks, path, goal)),
          ),
        ]),
      ),
    );
  }
}

class _MapPainter extends CustomPainter {
  final Point2 pose; final List<Point2> obs; final List<Landmark3D> landmarks; final List<Point2> path; final Point2? goal;
  _MapPainter(this.pose, this.obs, this.landmarks, this.path, this.goal);
  double sx(double x)=> 160 + x/5;
  double sy(double y)=> 160 - y/5;
  @override
  void paint(Canvas canvas, Size size){
    final grid=Paint()..color=Colors.grey.shade800..strokeWidth=1;
    for(int i=0;i<=10;i++){ final d=i*32.0; canvas.drawLine(Offset(d,0),Offset(d,320),grid); canvas.drawLine(Offset(0,d),Offset(320,d),grid); }
    final op=Paint()..color=Colors.red;
    for(final o in obs){ canvas.drawCircle(Offset(sx(o.x), sy(o.y)), 4, op); }
    for (final landmark in landmarks) {
      final paint = Paint()
        ..color = landmark.type == 'door'
            ? Colors.purple
            : landmark.type == 'window'
                ? Colors.cyan
                : landmark.type == 'wall'
                    ? Colors.orange
                    : landmark.type == 'charging_dock'
                        ? Colors.amber
                        : Colors.teal
        ..style = PaintingStyle.stroke
        ..strokeWidth = 2;
      canvas.drawCircle(Offset(sx(landmark.x), sy(landmark.y)),
          (5 + (landmark.h / 300).clamp(0, 8)).toDouble(), paint);
    }
    final pp=Paint()..color=Colors.blue..strokeWidth=2;
    for(int i=1;i<path.length;i++){ canvas.drawLine(Offset(sx(path[i-1].x),sy(path[i-1].y)), Offset(sx(path[i].x),sy(path[i].y)), pp); }
    if(goal!=null){ canvas.drawCircle(Offset(sx(goal!.x),sy(goal!.y)),5,Paint()..color=Colors.yellow); }
    canvas.drawCircle(Offset(sx(pose.x),sy(pose.y)),6,Paint()..color=Colors.green);
  }
  @override
  bool shouldRepaint(covariant CustomPainter oldDelegate)=>true;
}
