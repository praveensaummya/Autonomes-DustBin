import 'dart:async';
import 'dart:convert';
import 'package:flutter/material.dart';
import 'package:sensors_plus/sensors_plus.dart';
import 'package:geolocator/geolocator.dart';
import 'package:http/http.dart' as http;
import 'package:ota_update/ota_update.dart';
import 'package:camera/camera.dart';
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

class _MountedPageState extends State<MountedPage> {
  String _status = 'idle';
  final _ipCtrl = TextEditingController(text: '192.168.4.1');
  Timer? _timer;
  final Map<String, dynamic> _data = {};
  StreamSubscription? _accelSub;
  StreamSubscription? _gyroSub;
  CameraController? _cam;
  final List<Point2> obstacles = [];
  List<Point2> path = [];
  Point2? goal;
  Point2 pose = Point2(0, 0);

  String get base => 'http://${_ipCtrl.text}';

  void startSensors() {
    _accelSub = accelerometerEventStream().listen((e) {
      _data['ax'] = e.x; _data['ay'] = e.y; _data['az'] = e.z;
    });
    _gyroSub = gyroscopeEventStream().listen((e) {
      _data['gx'] = e.x; _data['gy'] = e.y; _data['gz'] = e.z;
    });
    _timer = Timer.periodic(const Duration(seconds: 1), (_) async {
      try {
        await http.post(Uri.parse('$base/phone-data'), headers: {'Content-Type': 'application/json'}, body: jsonEncode(_data));
        final r = await http.get(Uri.parse('$base/pose'));
        final j = jsonDecode(r.body);
        setState(() { pose = Point2((j['x'] as num).toDouble(), (j['y'] as num).toDouble()); });
      } catch (_) {}
    });
    setState(() => _status = 'sensors running');
  }

  Future<void> startGps() async {
    final perm = await Geolocator.requestPermission();
    if (perm == LocationPermission.denied) return;
    final pos = await Geolocator.getCurrentPosition();
    _data['lat'] = pos.latitude; _data['lng'] = pos.longitude;
    try { await http.post(Uri.parse('$base/phone-data'), headers: {'Content-Type': 'application/json'}, body: jsonEncode(_data)); } catch (_) {}
    setState(() => _status = 'GPS ${pos.latitude}, ${pos.longitude}');
  }

  Future<void> startCam() async {
    final cams = await availableCameras();
    if (cams.isEmpty) return;
    _cam = CameraController(cams.first, ResolutionPreset.medium, enableAudio: false);
    await _cam!.initialize();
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

  Future<void> _doOta() async {
    try { OtaUpdate().execute('https://example.com/mounted.apk', destinationFilename: 'mounted.apk').listen((_) {}); } catch (e) { if (mounted) ScaffoldMessenger.of(context).showSnackBar(SnackBar(content: Text('OTA: $e'))); }
  }

  @override
  void dispose() {
    _accelSub?.cancel(); _gyroSub?.cancel(); _timer?.cancel(); _cam?.dispose();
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
            ElevatedButton(onPressed: startSensors, child: const Text('Start IMU')),
            ElevatedButton(onPressed: startGps, child: const Text('Get GPS')),
            ElevatedButton(onPressed: plan, child: const Text('Plan A*')),
            ElevatedButton(onPressed: sendPath, child: const Text('Send Path')),
            ElevatedButton(onPressed: () => setState(() { obstacles.clear(); path.clear(); goal = null; }), child: const Text('Clear')),
            ElevatedButton(onPressed: _doOta, child: const Text('OTA')),
          ]),
          Text(_status),
          GestureDetector(
            onTapDown: (d) {
              final box = context.findRenderObject() as RenderBox;
              final local = box.globalToLocal(d.globalPosition);
              // simple mapping: canvas top-left approx; use relative to widget not precise
              setState(() { goal = Point2(local.dx * 5, local.dy * 5); });
            },
            onDoubleTapDown: (d) {
              final box = context.findRenderObject() as RenderBox;
              final local = box.globalToLocal(d.globalPosition);
              setState(() { obstacles.add(Point2(local.dx * 5, local.dy * 5)); });
            },
            child: CustomPaint(size: const Size(320,320), painter: _MapPainter(pose, obstacles, path, goal)),
          ),
        ]),
      ),
    );
  }
}

class _MapPainter extends CustomPainter {
  final Point2 pose; final List<Point2> obs; final List<Point2> path; final Point2? goal;
  _MapPainter(this.pose, this.obs, this.path, this.goal);
  double sx(double x)=> 160 + x/5;
  double sy(double y)=> 160 - y/5;
  @override
  void paint(Canvas canvas, Size size){
    final grid=Paint()..color=Colors.grey.shade800..strokeWidth=1;
    for(int i=0;i<=10;i++){ final d=i*32.0; canvas.drawLine(Offset(d,0),Offset(d,320),grid); canvas.drawLine(Offset(0,d),Offset(320,d),grid); }
    final op=Paint()..color=Colors.red;
    for(final o in obs){ canvas.drawCircle(Offset(sx(o.x), sy(o.y)), 4, op); }
    final pp=Paint()..color=Colors.blue..strokeWidth=2;
    for(int i=1;i<path.length;i++){ canvas.drawLine(Offset(sx(path[i-1].x),sy(path[i-1].y)), Offset(sx(path[i].x),sy(path[i].y)), pp); }
    if(goal!=null){ canvas.drawCircle(Offset(sx(goal!.x),sy(goal!.y)),5,Paint()..color=Colors.yellow); }
    canvas.drawCircle(Offset(sx(pose.x),sy(pose.y)),6,Paint()..color=Colors.green);
  }
  @override
  bool shouldRepaint(covariant CustomPainter oldDelegate)=>true;
}
