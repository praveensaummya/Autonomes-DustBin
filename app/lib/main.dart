import 'dart:async';
import 'dart:convert';
import 'dart:math' as math;
import 'package:flutter/material.dart';
import 'package:http/http.dart' as http;
import 'package:web_socket_channel/web_socket_channel.dart';
import 'package:camera/camera.dart';

void main() => runApp(const RoverApp());

class RoverApp extends StatelessWidget {
  const RoverApp({super.key});
  @override
  Widget build(BuildContext context) => MaterialApp(
        title: 'Rover Controller',
        theme: ThemeData.dark(),
        home: const ControlPage(),
      );
}

class ControlPage extends StatefulWidget {
  const ControlPage({super.key});
  @override
  State<ControlPage> createState() => _ControlPageState();
}

class _Landmark {
  final String id;
  final String type;
  final double x;
  final double y;
  final double z;
  final double w;
  final double h;
  final double d;
  final double confidence;

  const _Landmark({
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

class _ControlPageState extends State<ControlPage> {
  final TextEditingController _ipCtrl = TextEditingController(text: '192.168.4.1');
  WebSocketChannel? _ws;
  String _telem = 'disconnected';
  double roomW = 5.0, roomH = 5.0;
  Offset? home;
  List<Offset> obstacles = [];
  List<_Landmark> landmarks = [];
  String editMode = 'obstacle';
  String landmarkType = 'furniture';
  List<Offset> plannedPath = [];
  double poseX = 0, poseY = 0, poseTheta = 0;
  String _battery = '';
  final TextEditingController _mountedIpCtrl = TextEditingController(text: '192.168.4.2');
  String? _frameUrl;
  Timer? _frameTimer;
  CameraController? _cam;

  String get base => 'http://${_ipCtrl.text}';

  void connectWs() {
    _ws?.sink.close();
    _ws = WebSocketChannel.connect(Uri.parse('ws://${_ipCtrl.text}:81/'));
    _fetchObstacles();
    _startFrameStream();
    _fetchBattery();
    _ws!.stream.listen((m) {
      final j = jsonDecode(m);
      final pose = j['pose'];
      if (pose != null) {
        setState(() {
          poseX = (pose['x'] as num).toDouble();
          poseY = (pose['y'] as num).toDouble();
          poseTheta = (pose['theta'] as num).toDouble();
          _telem = const JsonEncoder.withIndent('  ').convert(j);
        });
      } else {
        setState(() => _telem = const JsonEncoder.withIndent('  ').convert(j));
      }
    });
  }

  Future<void> cmd(String path) async {
    try { await http.get(Uri.parse('$base$path')); } catch (_) {}
  }

  Future<void> _fetchObstacles() async {
    try {
      final r = await http.get(Uri.parse('$base/obstacles'));
      final j = jsonDecode(r.body);
      final arr = (j['obs'] as List? ?? []);
      setState(() {
        obstacles = arr.map((e) => Offset((e['x'] as num).toDouble(), (e['y'] as num).toDouble())).toList();
      });
    } catch (_) {}
  }

  Future<void> _fetchMap() async {
    try {
      final r = await http.get(Uri.parse('$base/map'));
      final j = jsonDecode(r.body);
      final size = Size(300, 300 * (roomH / roomW).clamp(0.5, 2.0));
      setState(() {
        final room = j['room'];
        if (room is Map) {
          roomW = (room['width'] as num? ?? roomW * 1000).toDouble() / 1000;
          roomH = (room['height'] as num? ?? roomH * 1000).toDouble() / 1000;
        }
        final homePoint = j['home'];
        if (homePoint is Map) {
          final x = (homePoint['x'] as num).toDouble();
          final y = (homePoint['y'] as num).toDouble();
          home = Offset((x / (roomW * 1000)) * size.width,
              (1 - y / (roomH * 1000)) * size.height);
        }
        final list = j['landmarks'] as List? ?? [];
        landmarks = list.map((e) => _Landmark(
              id: (e['id'] ?? '').toString(),
              type: (e['type'] ?? 'landmark').toString(),
              x: (e['x'] as num? ?? 0).toDouble(),
              y: (e['y'] as num? ?? 0).toDouble(),
              z: (e['z'] as num? ?? 0).toDouble(),
              w: (e['w'] as num? ?? 500).toDouble(),
              h: (e['h'] as num? ?? 800).toDouble(),
              d: (e['d'] as num? ?? 500).toDouble(),
              confidence: (e['confidence'] as num? ?? 1).toDouble(),
            )).toList();
      });
    } catch (_) {}
  }

  Future<void> _uploadMap() async {
    final obstaclesJson = obstacles.map((o) => {
          'x': o.dx,
          'y': o.dy,
          'w': 200,
          'h': 200,
          'd': 200,
        }).toList();
    final map = {
      'version': 3,
      'units': 'mm',
      'room': {'width': roomW * 1000, 'height': roomH * 1000},
      'home': home == null
          ? null
          : {
              'x': (home!.dx / 300) * roomW * 1000,
              'y': (1 - home!.dy / (300 * (roomH / roomW).clamp(0.5, 2.0))) *
                  roomH *
                  1000,
            },
      'path': plannedPath.map((p) => {'x': p.dx, 'y': p.dy}).toList(),
      'obstacles': obstaclesJson,
      'landmarks': landmarks.map((landmark) => landmark.toJson()).toList(),
    };
    try {
      await http.post(
        Uri.parse('$base/map-upload'),
        headers: {'Content-Type': 'application/json'},
        body: jsonEncode(map),
      );
      await http.post(
        Uri.parse('$base/obstacles'),
        headers: {'Content-Type': 'application/json'},
        body: jsonEncode({'obs': obstaclesJson}),
      );
      setState(() => _telem = 'Map v3 uploaded');
    } catch (_) {
      setState(() => _telem = 'Map upload failed');
    }
  }

  Future<void> _addObstacle(Offset pos, Size size) async {
    final wx = (pos.dx / size.width) * roomW * 1000.0;
    final wy = (1.0 - (pos.dy / size.height)) * roomH * 1000.0;
    try { await http.get(Uri.parse('$base/obstacle?x=${wx.toStringAsFixed(0)}&y=${wy.toStringAsFixed(0)}')); } catch (_) {}
    await _fetchObstacles();
  }

  Future<void> _navigateToHome() async {
    if (home == null) return;
    final size = Size(300, 300 * (roomH / roomW).clamp(0.5, 2.0));
    final wx = (home!.dx / size.width) * roomW * 1000.0;
    final wy = (1.0 - (home!.dy / size.height)) * roomH * 1000.0;
    try { await http.get(Uri.parse('$base/navigate?x=${wx.toStringAsFixed(0)}&y=${wy.toStringAsFixed(0)}')); } catch (_) {}
  }

  Future<void> _planPath() async {
    if (home == null) return;
    final size = Size(300, 300 * (roomH / roomW).clamp(0.5, 2.0));
    final wx = (home!.dx / size.width) * roomW * 1000.0;
    final wy = (1.0 - (home!.dy / size.height)) * roomH * 1000.0;
    try {
      final r = await http.get(Uri.parse('$base/plan?x=${wx.toStringAsFixed(0)}&y=${wy.toStringAsFixed(0)}'));
      final j = jsonDecode(r.body);
      final arr = (j['path'] as List? ?? []);
      setState(() {
        plannedPath = arr.map((e) => Offset((e['x'] as num).toDouble(), (e['y'] as num).toDouble())).toList();
      });
    } catch (_) {}
  }

  Future<void> _navigatePlanned() async {
    if (home == null) return;
    final size = Size(300, 300 * (roomH / roomW).clamp(0.5, 2.0));
    final wx = (home!.dx / size.width) * roomW * 1000.0;
    final wy = (1.0 - (home!.dy / size.height)) * roomH * 1000.0;
    try { await http.get(Uri.parse('$base/navigate?x=${wx.toStringAsFixed(0)}&y=${wy.toStringAsFixed(0)}')); } catch (_) {}
  }

  Future<void> _fetchBattery() async {
    try {
      final r = await http.get(Uri.parse('$base/battery'));
      setState(() => _battery = r.body);
    } catch (_) {}
  }

  Future<void> _uploadObstacles() async {
    try {
      final arr = obstacles.map((o) => {'x': o.dx, 'y': o.dy}).toList();
      await http.post(Uri.parse('$base/obstacles'), headers: {'Content-Type':'application/json'}, body: jsonEncode({'obs': arr}));
    } catch (_) {}
  }

  Future<void> _clearObstacles() async {
    try { await http.get(Uri.parse('$base/obstacles-clear')); } catch (_) {}
    setState(() => obstacles = []);
  }

  void _startFrameStream() {
    _frameTimer?.cancel();
    _frameTimer = Timer.periodic(const Duration(seconds: 1), (_) {
      setState(() => _frameUrl = 'http://${_mountedIpCtrl.text}:8080/snapshot?t=${DateTime.now().millisecondsSinceEpoch}');
    });
  }

  Future<void> startCam() async {
    final cams = await availableCameras();
    if (cams.isEmpty) return;
    _cam = CameraController(cams.first, ResolutionPreset.medium, enableAudio: false);
    await _cam!.initialize();
    setState(() {});
  }

  @override
  void dispose() {
    _ws?.sink.close();
    _frameTimer?.cancel();
    _cam?.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text('Rover Controller')),
      body: SingleChildScrollView(
        child: Column(
          children: [
            Padding(
              padding: const EdgeInsets.all(8),
              child: Row(children: [
                Expanded(child: TextField(controller: _ipCtrl, decoration: const InputDecoration(labelText: 'ESP32 IP'))),
                ElevatedButton(onPressed: connectWs, child: const Text('Connect')),
              ]),
            ),
            Padding(
              padding: const EdgeInsets.all(8),
              child: Row(children: [
                Expanded(child: TextField(controller: _mountedIpCtrl, decoration: const InputDecoration(labelText: 'Mounted IP'))),
                ElevatedButton(onPressed: _startFrameStream, child: const Text('Stream')),
              ]),
            ),
            if (_frameUrl != null)
              Image.network(_frameUrl!, height: 180, gaplessPlayback: true, errorBuilder: (_,__,___) => const Text('no frame')),
            if (_cam != null && _cam!.value.isInitialized)
              AspectRatio(aspectRatio: _cam!.value.aspectRatio, child: CameraPreview(_cam!)),
            Wrap(spacing: 8, runSpacing: 8, children: [
              ElevatedButton(onPressed: startCam, child: const Icon(Icons.videocam)),
              ElevatedButton(onPressed: () => cmd('/forward'), child: const Icon(Icons.arrow_upward)),
              ElevatedButton(onPressed: () => cmd('/stop'), child: const Icon(Icons.stop)),
              ElevatedButton(onPressed: () => cmd('/left'), child: const Icon(Icons.arrow_back)),
              ElevatedButton(onPressed: () => cmd('/right'), child: const Icon(Icons.arrow_forward)),
              ElevatedButton(onPressed: () => cmd('/backward'), child: const Icon(Icons.arrow_downward)),
              ElevatedButton(onPressed: () => cmd('/mapping-start'), child: const Icon(Icons.play_arrow)),
              ElevatedButton(onPressed: () => cmd('/mapping-stop'), child: const Icon(Icons.stop)),
              ElevatedButton(onPressed: () => cmd('/return-home'), child: const Icon(Icons.home)),
              ElevatedButton(onPressed: _fetchObstacles, child: const Icon(Icons.refresh)),
              ElevatedButton(onPressed: _clearObstacles, child: const Icon(Icons.delete)),
              ElevatedButton(onPressed: () => setState(() => editMode = 'obstacle'), child: const Text('Obs')),
              ElevatedButton(onPressed: () => setState(() => editMode = 'waypoint'), child: const Text('WP')),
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
              ElevatedButton(onPressed: _fetchMap, child: const Icon(Icons.download)),
              ElevatedButton(onPressed: _uploadMap, child: const Icon(Icons.cloud_upload)),
              ElevatedButton(onPressed: _uploadObstacles, child: const Icon(Icons.cloud_upload)),
              ElevatedButton(onPressed: () => cmd('/mission-save'), child: const Icon(Icons.save)),
              ElevatedButton(onPressed: () => cmd('/mission-save'), child: const Icon(Icons.save)),
              ElevatedButton(onPressed: () => cmd('/mission-save'), child: const Icon(Icons.save)),
              ElevatedButton(onPressed: () => cmd('/mission-load'), child: const Icon(Icons.folder_open)),
              ElevatedButton(onPressed: () => cmd('/map-upload'), child: const Icon(Icons.cloud_upload)),
              ElevatedButton(onPressed: _navigateToHome, child: const Icon(Icons.navigation)),
              ElevatedButton(onPressed: () => cmd('/set-dock?x=0&y=0'), child: const Icon(Icons.add_location)),
              ElevatedButton(onPressed: () => cmd('/dock'), child: const Icon(Icons.battery_charging_full)),
              ElevatedButton(onPressed: () async { final r = await http.get(Uri.parse('$base/dock-status')); setState(() => _telem = r.body); }, child: const Icon(Icons.info)),
              ElevatedButton(onPressed: _planPath, child: const Icon(Icons.alt_route)),
              ElevatedButton(onPressed: _navigatePlanned, child: const Icon(Icons.play_arrow)),
            ]),
            Padding(
              padding: const EdgeInsets.all(8),
              child: Row(children: [
                Expanded(child: TextField(decoration: const InputDecoration(labelText: 'Room W (m)'), keyboardType: TextInputType.number, onChanged: (v)=>setState(()=>roomW=double.tryParse(v)??roomW))),
                const SizedBox(width: 8),
                Expanded(child: TextField(decoration: const InputDecoration(labelText: 'Room H (m)'), keyboardType: TextInputType.number, onChanged: (v)=>setState(()=>roomH=double.tryParse(v)??roomH))),
              ]),
            ),
            GestureDetector(
              onTapDown: (d) {
                final box = context.findRenderObject() as RenderBox;
                final pos = box.globalToLocal(d.globalPosition);
                final sz = Size(300, 300 * (roomH/roomW).clamp(0.5,2.0));
                if (editMode == 'obstacle') {
                  _addObstacle(pos, sz);
                } else if (editMode == 'waypoint') {
                  final wx = (pos.dx / sz.width) * roomW * 1000.0;
                  final wy = (1.0 - (pos.dy / sz.height)) * roomH * 1000.0;
                  cmd('/waypoint?x=${wx.toStringAsFixed(0)}&y=${wy.toStringAsFixed(0)}');
                } else if (editMode == 'landmark') {
                  final wx = (pos.dx / sz.width) * roomW * 1000.0;
                  final wy = (1.0 - (pos.dy / sz.height)) * roomH * 1000.0;
                  setState(() {
                    landmarks.add(_Landmark(
                      id: '${landmarkType}_${landmarks.length + 1}',
                      type: landmarkType,
                      x: wx,
                      y: wy,
                      w: landmarkType == 'wall' ? 2000 : 500,
                      h: landmarkType == 'door' ? 2100 : landmarkType == 'window' ? 1200 : 800,
                      d: landmarkType == 'wall' ? 100 : 500,
                    ));
                  });
                }
              },
              onLongPressStart: (d) {
                final box = context.findRenderObject() as RenderBox;
                final pos = box.globalToLocal(d.globalPosition);
                if (editMode == 'landmark' && landmarks.isNotEmpty) {
                  final size = Size(300, 300 * (roomH / roomW).clamp(0.5, 2.0));
                  _Landmark? nearest;
                  double best = 1e9;
                  for (final landmark in landmarks) {
                    final px = (landmark.x / (roomW * 1000)) * size.width;
                    final py = (1 - landmark.y / (roomH * 1000)) * size.height;
                    final distance = (Offset(px, py) - pos).distance;
                    if (distance < best) {
                      best = distance;
                      nearest = landmark;
                    }
                  }
                  if (nearest != null && best < 24) {
                    setState(() => landmarks.remove(nearest));
                  }
                  return;
                }
                if (obstacles.isEmpty) { setState(() => home = pos); return; }
                // find nearest obstacle in pixel space
                Offset? nearest;
                double best = 1e9;
                final size = Size(300, 300 * (roomH / roomW).clamp(0.5, 2.0));
                for (final o in obstacles) {
                  final px = (o.dx / (roomW * 1000.0)) * size.width;
                  final py = (1.0 - (o.dy / (roomH * 1000.0))) * size.height;
                  final dd = (Offset(px, py) - pos).distance;
                  if (dd < best) { best = dd; nearest = o; }
                }
                if (nearest != null && best < 20) {
                  obstacles.remove(nearest);
                  // best-effort: clear all then re-add? keep simple: just local remove
                  setState(() {});
                } else {
                  setState(() => home = pos);
                }
              },
              child: CustomPaint(
                size: Size(300, 300 * (roomH/roomW).clamp(0.5,2.0)),
                painter: _MapPainter(roomW, roomH, home, obstacles, landmarks, plannedPath, poseX, poseY, poseTheta),
              ),
            ),
            Container(
              width: double.infinity,
              padding: const EdgeInsets.all(8),
              child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
                Text('Mode: $editMode | Battery: $_battery | Obs: ${obstacles.length} | Path: ${plannedPath.length}', style: const TextStyle(fontFamily: 'monospace', fontSize: 12)),
                Text(_telem, style: const TextStyle(fontFamily: 'monospace', fontSize: 12)),
              ]),
            ),
          ],
        ),
      ),
    );
  }
}


class _MapPainter extends CustomPainter {
  final double w, h;
  final Offset? home;
  final List<Offset> obstacles;
  final List<_Landmark> landmarks;
  final List<Offset> plannedPath;
  final double poseX, poseY, poseTheta;
  _MapPainter(this.w, this.h, this.home, this.obstacles, this.landmarks, this.plannedPath, this.poseX, this.poseY, this.poseTheta);
  @override
  void paint(Canvas canvas, Size size) {
    final p = Paint()..color = Colors.grey.shade700..strokeWidth = 1;
    for (int i = 0; i <= 10; i++) {
      final x = size.width * i / 10;
      final y = size.height * i / 10;
      canvas.drawLine(Offset(x,0), Offset(x,size.height), p);
      canvas.drawLine(Offset(0,y), Offset(size.width,y), p);
    }
    if (home != null) {
      final pp = Paint()..color = Colors.green;
      canvas.drawCircle(home!, 6, pp);
    }
    final pp = Paint()..color = Colors.blue..strokeWidth = 2;
    for (int i = 1; i < plannedPath.length; i++) {
      final a = plannedPath[i-1], b = plannedPath[i];
      final ax = (a.dx / (w * 1000.0)) * size.width;
      final ay = (1.0 - (a.dy / (h * 1000.0))) * size.height;
      final bx = (b.dx / (w * 1000.0)) * size.width;
      final by = (1.0 - (b.dy / (h * 1000.0))) * size.height;
      canvas.drawLine(Offset(ax, ay), Offset(bx, by), pp);
    }
    final op = Paint()..color = Colors.red;
    for (final o in obstacles) {
      final px = (o.dx / (w * 1000.0)) * size.width;
      final py = (1.0 - (o.dy / (h * 1000.0))) * size.height;
      canvas.drawCircle(Offset(px, py), 4, op);
    }
    for (final landmark in landmarks) {
      final px = (landmark.x / (w * 1000)) * size.width;
      final py = (1 - landmark.y / (h * 1000)) * size.height;
      final typePaint = Paint()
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
      final radius = (5 + (landmark.h / 300).clamp(0, 8)).toDouble();
      canvas.drawCircle(Offset(px, py), radius, typePaint);
      final label = landmark.type.toUpperCase();
      final builder = TextPainter(
        text: TextSpan(text: label, style: const TextStyle(color: Colors.white, fontSize: 8)),
        textDirection: TextDirection.ltr,
      )..layout();
      builder.paint(canvas, Offset(px + radius + 2, py - builder.height / 2));
    }
    final rx = (poseX / (w * 1000.0)) * size.width;
    final ry = (1.0 - (poseY / (h * 1000.0))) * size.height;
    final rp = Paint()..color = Colors.green;
    canvas.drawCircle(Offset(rx, ry), 6, rp);
    canvas.drawLine(Offset(rx, ry), Offset(rx + 12 * math.cos(poseTheta), ry - 12 * math.sin(poseTheta)), rp);
  }
  @override
  bool shouldRepaint(covariant CustomPainter oldDelegate) => true;
}
