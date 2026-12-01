# Autonomous Dustbin Rover — V08 wall-mounted rocker lid and removable garbage module

## Corrected lid concept
There is NO dome or hemispherical hood in V08.
- The rocker mechanism is installed directly in a vertical 2 mm acrylic front wall of the upper garbage compartment.
- A curved black rocker flap covers a rectangular wall aperture.
- Two side pins form a horizontal left-right pivot axis.
- Two socket brackets and standoff arms support the pivot axis from the same wall.
- An MG996R servo is mounted beside the aperture on the inside of the front wall (front-facing location in V08).
- The servo output shaft is aligned coaxially with the left rocker pin through a coupling hub.
- A lower-edge ballast rod is included to bias the flap's centre of mass below the pivot axis.
- Aperture reinforcement, travel stops and a replaceable soft seal are included.
- The 35-degree open pose is a hidden reference object; it is shown separately in the open-state preview.

## Provisional wall mechanism dimensions (mm)
- Upper front wall: 276 W × 137 H × 2 T.
- Aperture: 126 W × 82 H.
- Curved flap: cylindrical-shell segment, 3 mm nominal thickness, 126 mm wide.
- Pivot pins: Ø8 mm nominal.
- Socket bores: Ø9.2 mm nominal (0.6 mm radial clearance around Ø8 mm pins).
- MG996R placeholder housing: 41 × 22 × 43.
- Servo coupling hub: Ø12 × 13 long, aligned to rocker pivot.
- Gravity ballast rod: Ø7 × 100 long (adjustable position/mass placeholder).
- Stops and soft seal are concept parts; actual clearances need testing.

## Removable garbage module to lower rover compartment
The upper trash module is removable from the lower battery/electronics rover body.
1. Four lower receiver L-brackets support the upper module floor.
2. Four M4 vertical bolts with washers and nuts clamp the upper floor to the receiver brackets.
3. Four M3 side screws secure the receiver L-brackets to the lower rover side walls.
4. Two Ø6 locating dowels (13 mm model length, 3 mm engagement through the divider) align the upper module before the M4 bolts are tightened.
5. A 2 mm perimeter gasket lies between the upper module floor and lower rover frame, sealing the electronics compartment.
6. A cable grommet and 6-way quick-disconnect plug carry servo/sensor wires across the interface.

### Removal sequence
1. Power the rover off.
2. Unplug the 6-way upper-module connector.
3. Remove the four M4 module bolts.
4. Lift the upper garbage module vertically off the two locating dowels.
5. Leave the lower receiver brackets and lower electronics installed.

The four M3 bracket-to-wall screws are not removed during normal bin-module servicing; they retain the receiver brackets on the lower body.

## Lower and upper compartment arrangement
- The 3 mm divider is the trash floor and ceiling of the lower electronics compartment.
- Battery, ESP32, BTS7960 motor drivers and power/BMS remain below it.
- The upper garbage module carries the four corner uprights, bag retention, front rocker wall and servo.
- The upper floor remains a removable 3 mm acrylic plate.
- The two alignment pins and perimeter gasket make the module repeatably locate and seal after reassembly.

## Manufacturing notes
- 2 mm and 3 mm acrylic are used for the chassis, front wall, divider and bracket plates.
- The curved rocker flap can be 3D printed in PETG or made as a formed/laminated prototype; its pivot features should be reinforced.
- Use a metal pivot rod/pins or metal inserts if printed pins or acrylic sockets wear.
- Use broad washers and avoid overtightening acrylic fasteners to prevent cracking.
- The MG996R orientation is a placeholder. Check the real output spline orientation, horn geometry and case dimensions before drilling its mount.

## Gravity-return and servo note
The ballast below the pivot provides the intended gravity-return tendency, but an MG996R gearbox may resist being back-driven when unpowered. Therefore V08 represents a servo-assisted rocker, not a proven freely swinging passive lid. A physical test must verify whether:
- the servo can command open/closed reliably;
- gravity assists closure without excessive servo load;
- the flap does not bind at the pivot or seal;
- the return works from several opening angles.

If true passive gravity return is required while the servo is unpowered, use a back-drivable linkage, disengageable coupling or a suitable clutch rather than forcing the MG996R gearbox.

## Not fabrication-ready yet
- Confirm actual MG996R case size and output spline/horn orientation.
- Measure the wall opening and required garbage-entry size.
- Confirm pivot pin material/diameter, bearing friction, socket clearance and ballast mass.
- Verify the upper module's actual mass and centre of gravity.
- Measure actual battery, PCB, connector and wire clearances.
- No 1:1 cutting/drilling templates or final hardware hole schedule have been released.
