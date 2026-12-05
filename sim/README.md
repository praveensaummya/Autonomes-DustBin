# Navigation simulation

Run the model-based route and heading-fusion comparison with:

```sh
python3 sim/navigation_sim.py --report
python3 -m unittest discover -s sim -p 'test_*.py'
```

The simulator models a differential-drive rover using the firmware wheel
diameter, wheel base, encoder resolution, and PWM limits. It adds wheel-speed
mismatch, gyro bias/noise, and encoder tick quantization. It exercises
multi-waypoint steering and heading fusion without requiring hardware.

The plant parameters are hypotheses until measured on the physical rover.
Before hardware deployment, calibrate wheel speed vs PWM, wheel separation,
encoder counts per revolution, gyro bias stability, and stopping distance.
The simulation does not model motor deadband, battery voltage changes,
floor friction, sensor obstruction, or ultrasonic/IR timing.

The current deterministic sweep compares two multi-waypoint routes over five
gyro-noise seeds. Its selected parameters are provisional; do not treat the
simulated improvement as a measured hardware result.
