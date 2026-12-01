# Autonomous Dustbin Rover — V11 top-hinged upward-lifting flat gate

## Change from V10
- Kept the +50 mm taller upper garbage compartment.
- Changed the flat 3 mm acrylic door from a mid-height rocker pivot to a top-edge horizontal hinge.
- Moved both side pivot pins and fixed socket brackets to the two upper corners of the door.
- Moved the MG996R servo ABOVE the gate, inside the garbage compartment.
- Added a servo crank arm and connecting rod from the overhead servo to a clevis lug on the lower portion of the gate.
- Gate opens upward and inward: the lower edge rises into the garbage compartment.
- Gate closes downward to cover the wall aperture.
- Lower LCD and Huawei phone cradle remain in the existing front positions.
- Detachable upper module interface from V08/V09 remains unchanged.

## Gate and hinge geometry (provisional, mm)
- Material: flat 3 mm acrylic.
- Door plate: 130 W × 86 H × 3 T.
- Wall aperture: 126 W × 82 H.
- Door overlaps the aperture by 2 mm around the perimeter.
- Hinge axis: horizontal left-right X axis at the TOP edge of the gate.
- Pivot centre: Y = -161.5 mm; Z = 255 mm.
- Two side trunnion pins: Ø8 mm nominal.
- Fixed pivot sockets: Ø9.2 mm nominal bores (0.6 mm radial clearance).
- Pivot carriers and socket brackets are located at the top corners.
- Reinforcement trim around the aperture and M3 bracket fasteners remain.
- A lower-edge adjustable steel ballast rod helps gravity return, but its mass/position is not tuned.

## Servo and linkage
- MG996R envelope is represented above the gate: 43 × 41 × 22 mm in the rotated CAD orientation.
- Servo output axis is horizontal (X direction), mounted above the gate pivot.
- Servo crank reference radius: approximately 15.6 mm.
- Connecting rod runs from the servo crank pin to a clevis lug on the lower part of the acrylic gate.
- Closed reference rod centre distance: approximately 71.85 mm.
- UP-open reference: servo crank rotates -70° and gate rotates +55° about the top hinge axis.
- Open reference rod length is approximately 71.64 mm, within about 0.21 mm of the closed reference length in this idealized pin-centre model.
- The connecting rod and servo horn are visual solid placeholders; final rod-end/clevis design must be selected after measuring the real servo spline and choosing metal pins/rod ends.
- Servo mounting bridge and ears are shown as 3 mm acrylic build-up; use washers and avoid over-tightening acrylic.

## Intended motion
1. Closed: flat gate hangs vertically over the aperture.
2. Open command: MG996R rotates its crank; connecting rod pulls the gate's lower clevis upward and inward.
3. Open: lower edge has lifted into the bin; gate is shown at a 55° reference angle from vertical.
4. Close command: servo reverses, lowering the gate until it rests against the soft aperture seal.
5. Gravity ballast may assist the downward closing action, but the servo should control the close position.

## Pre-fabrication checks
- Confirm actual MG996R body dimensions, shaft spline, horn length, allowable rotation and mounting-hole pattern.
- Confirm the real servo can be oriented above the opening without collision with the top frame.
- Physically test the crank/rod geometry through the full servo sweep; check for toggle/dead-centre positions and binding.
- Check that the rod and clevis do not obstruct waste entry.
- Check that acrylic around the top pivot pins and lower clevis does not crack; use larger reinforcement plates or printed/metal brackets if needed.
- Verify the gate has a positive closed stop and replaceable soft seal.
- Tune servo endpoints in firmware; do not drive hard against the acrylic stops.
- Verify stall torque/current and use a separate suitable servo power supply/regulator; do not power the MG996R from the ESP32 5 V pin.
- Measure the actual phone, LCD, battery and PCB footprints before drilling.
- No 1:1 fabrication templates or final hole schedule have been released.

## V11 geometry status
- 135 shapes passed the FreeCAD shape-validity check.
- Invalid shapes: none.
- FreeCAD archive integrity checked after save.
- The open/closed states are reference geometry, not a motion simulation or validated mechanism.
