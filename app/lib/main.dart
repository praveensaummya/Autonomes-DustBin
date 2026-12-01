import 'dart:convert';
import 'package:flutter/material.dart';
import 'package:http/http.dart' as http;
import 'package:web_socket_channel/web_socket_channel.dart';
import 'package:camera/camera.dart';
import 'package:font_awesome_flutter/font_awesome_flutter.dart';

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
              ElevatedButton(onPressed: startCam, child: const Icon(FontAwesomeIcons.video)),
              ElevatedButton(onPressed: () => cmd('/forward'), child: const Icon(FontAwesomeIcons.arrowUp)),
              ElevatedButton(onPressed: () => cmd('/stop'), child: const Icon(FontAwesomeIcons.stop)),
              ElevatedButton(onPressed: () => cmd('/left'), child: const Icon(FontAwesomeIcons.arrowLeft)),
              ElevatedButton(onPressed: () => cmd('/right'), child: const Icon(FontAwesomeIcons.arrowRight)),
              ElevatedButton(onPressed: () => cmd('/backward'), child: const Icon(FontAwesomeIcons.arrowDown)),
            ]),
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
