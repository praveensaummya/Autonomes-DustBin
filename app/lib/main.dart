import 'dart:convert';
import 'package:flutter/material.dart';
import 'package:http/http.dart' as http;
import 'package:ota_update/ota_update.dart';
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

class _ControlPageState extends State<ControlPage> {
  final TextEditingController _ipCtrl = TextEditingController(text: '192.168.4.1');
  WebSocketChannel? _ws;
  String _telem = 'disconnected';
  double roomW = 5.0, roomH = 5.0;
  Offset? home;
  CameraController? _cam;

  String get base => 'http://${_ipCtrl.text}';

  void connectWs() {
    _ws?.sink.close();
    _ws = WebSocketChannel.connect(Uri.parse('ws://${_ipCtrl.text}:81/'));
    _ws!.stream.listen((m) {
      setState(() => _telem = const JsonEncoder.withIndent('  ').convert(jsonDecode(m)));
    });
  }

  Future<void> cmd(String path) async {
    try { await http.get(Uri.parse('$base$path')); } catch (_) {}
  }

  Future<void> _doOta() async {
    try {
      OtaUpdate().execute("https://example.com/app.apk", destinationFilename: "app.apk").listen((_) {});
    } catch (e) {
      if (mounted) ScaffoldMessenger.of(context).showSnackBar(SnackBar(content: Text('OTA: $e')));
    }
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
              ElevatedButton(onPressed: _doOta, child: const Icon(Icons.system_update)),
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
                setState(() => home = pos);
              },
              child: CustomPaint(
                size: Size(300, 300 * (roomH/roomW).clamp(0.5,2.0)),
                painter: _MapPainter(roomW, roomH, home),
              ),
            ),
            Container(
              width: double.infinity,
              padding: const EdgeInsets.all(8),
              child: Text(_telem, style: const TextStyle(fontFamily: 'monospace', fontSize: 12)),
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
  _MapPainter(this.w, this.h, this.home);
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
  }
  @override
  bool shouldRepaint(covariant CustomPainter oldDelegate) => true;
}
