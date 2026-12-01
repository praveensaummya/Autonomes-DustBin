import 'dart:async';
import 'package:flutter/material.dart';
import 'package:sensors_plus/sensors_plus.dart';
import 'package:geolocator/geolocator.dart';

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
  StreamSubscription? _accelSub;
  StreamSubscription? _gyroSub;

  void startSensors() {
    _accelSub = accelerometerEventStream().listen((e) {
      // stream to backend/controller here
    });
    _gyroSub = gyroscopeEventStream().listen((e) {});
    setState(() => _status = 'sensors running');
  }

  Future<void> startGps() async {
    final perm = await Geolocator.requestPermission();
    if (perm == LocationPermission.denied) return;
    final pos = await Geolocator.getCurrentPosition();
    setState(() => _status = 'GPS ${pos.latitude}, ${pos.longitude}');
  }

  @override
  void dispose() {
    _accelSub?.cancel();
    _gyroSub?.cancel();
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
            Text(_status),
            ElevatedButton(onPressed: startSensors, child: const Text('Start IMU')),
            ElevatedButton(onPressed: startGps, child: const Text('Get GPS')),
          ],
        ),
      ),
    );
  }
}
