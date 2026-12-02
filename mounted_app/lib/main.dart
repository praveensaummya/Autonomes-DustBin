import 'dart:async';
import 'dart:convert';
import 'package:flutter/material.dart';
import 'package:sensors_plus/sensors_plus.dart';
import 'package:geolocator/geolocator.dart';
import 'package:http/http.dart' as http;
import 'package:ota_update/ota_update.dart';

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
  final Map<String,dynamic> _data = {};
  StreamSubscription? _accelSub;
  StreamSubscription? _gyroSub;

  void startSensors() {
    _accelSub = accelerometerEventStream().listen((e) {
      _data['ax']=e.x; _data['ay']=e.y; _data['az']=e.z;
    });
    _gyroSub = gyroscopeEventStream().listen((e) {
      _data['gx']=e.x; _data['gy']=e.y; _data['gz']=e.z;
    });
    _timer = Timer.periodic(const Duration(seconds:1), (_) async {
      try { await http.post(Uri.parse('http://${_ipCtrl.text}/phone-data'), headers: {'Content-Type':'application/json'}, body: jsonEncode(_data)); } catch(_){}
    });
    setState(() => _status = 'sensors running');
  }

  Future<void> startGps() async {
    final perm = await Geolocator.requestPermission();
    if (perm == LocationPermission.denied) return;
    final pos = await Geolocator.getCurrentPosition();
    _data['lat']=pos.latitude; _data['lng']=pos.longitude;
    try { await http.post(Uri.parse('http://${_ipCtrl.text}/phone-data'), headers: {'Content-Type':'application/json'}, body: jsonEncode(_data)); } catch(_){}
    setState(() => _status = 'GPS ${pos.latitude}, ${pos.longitude}');
  }

  Future<void> _doOta() async {
    try { OtaUpdate().execute("https://example.com/mounted.apk", destinationFilename: "mounted.apk").listen((_) {}); } catch (e) { if (mounted) ScaffoldMessenger.of(context).showSnackBar(SnackBar(content: Text('OTA: $e'))); }
  }

  @override
  void dispose() {
    _accelSub?.cancel();
    _gyroSub?.cancel();
    _timer?.cancel();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text('Rover Mounted')),
      body: Center(
        child: Column(
          mainAxisAlignment: MainAxisAlignment.center,
          children: [
            Padding(padding: const EdgeInsets.all(8), child: TextField(controller: _ipCtrl, decoration: const InputDecoration(labelText: 'ESP32 IP'))),
            Text(_status),
            ElevatedButton(onPressed: startSensors, child: const Text('Start IMU')),
            ElevatedButton(onPressed: startGps, child: const Text('Get GPS')),
            ElevatedButton(onPressed: _doOta, child: const Text('OTA Update')),
          ],
        ),
      ),
    );
  }
}
