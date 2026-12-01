# Autonomous Dustbin Rover — V09 flat acrylic rocker door and phone-below-LCD layout

## Changes from V08
- Replaced the curved rocker flap with a flat 3 mm acrylic plate.
- Retained the horizontal side pivot pins, fixed socket brackets and MG996R servo on the upper garbage front wall.
- Servo output is shown coaxial with the rocker pivot axis through a coupling hub.
- Added two pivot-carrier blocks attached to the side edges of the acrylic door.
- Moved the LCD to the upper front wall and placed the Huawei Y6 II phone horizontally below the LCD.
- Added a removable front phone cradle with a 3 mm backplate, side guides, lower support lip, upper retaining clips and mounting arms.
- Kept the detachable upper garbage module interface from V08: four receiver L-brackets, four M4 module bolts, four M3 bracket fasteners, two Ø6 locating dowels, perimeter gasket and quick-disconnect wiring connector.

## Flat rocker door
- Material: 3 mm acrylic sheet.
- Door plate envelope: 130 W × 86 H × 3 T mm.
- Upper garbage front wall: 2 mm acrylic.
- Wall opening: 126 W × 82 H mm.
- Door overlaps opening by 2 mm on each side.
- Two Ø8 mm side trunnion pins form the horizontal left-right pivot axis.
- Fixed sockets use Ø9.2 mm nominal bores for Ø8 mm pins (0.6 mm radial clearance).
- Reinforcement strips surround the opening to reduce stress on the 2 mm wall.
- Two M3 fasteners per socket bracket are shown.
- Door open reference is 35 degrees inward.
- Lower-edge Ø7 mm steel ballast rod placeholder is included to shift the centre of mass below the pivot.
- Replaceable soft seal and travel-stop placeholders are included.

## Servo
- MG996R is shown mounted to the left of the wall opening, inside the garbage module.
- Output shaft axis is horizontal and coaxial with the door pivot.
- Coupling hub connects servo output to the left pivot.
- Servo shell and mounting brackets are simplified placeholders; actual servo case dimensions, spline orientation and horn arrangement must be checked before drilling.
- Gravity ballast may assist return, but a servo gearbox may resist back-driving. Test with the actual servo and door; use active servo return if needed.

## Front display and phone
- LCD placeholder: 72 × 28 mm screen envelope, mounted above the phone in the upper front wall strip.
- Phone placeholder: 145 W × 70 H × 9 T mm, mounted in landscape orientation directly below the LCD.
- Phone screen faces forward.
- Phone is held by a removable cradle: 153 × 78 × 3 mm backplate, side guides, lower lip, upper retaining clips and two mounting arms.
- Current phone size is an approximate envelope only. Measure the actual Huawei Y6 II including any case before finalizing the cradle.
- HC-SR04 is moved to the right of the LCD.
- Left and right IR sensors remain at the sides of the lower fascia, outside the phone width.

## Detachable upper garbage module
- Four lower receiver L-brackets support the upper module.
- Four M4 vertical bolts, washers and nuts clamp the module floor to the brackets.
- Four M3 side screws retain the receiver brackets on the lower rover side walls.
- Two Ø6 locating dowels align the upper module.
- A 2 mm perimeter gasket separates the lower electronics bay from the garbage floor.
- A 14 mm cable grommet and 6-way quick-disconnect carry servo/sensor wiring.
- Removal sequence: power off, unplug the connector, remove the four M4 bolts, then lift the upper module off the dowels.

## Current geometry verification
- 126 solids/shapes validated in the V09 geometry check.
- Invalid shapes: none.
- FreeCAD archive integrity checked separately after save.

## Before fabrication
- Measure the actual Huawei phone and case, then update the cradle.
- Measure the actual MG996R case and shaft spline; confirm the horizontal mounting orientation.
- Verify rocker opening size, pivot carrier attachment, pivot socket clearances, flap travel and seal compression on a physical prototype.
- Test whether the servo returns the door reliably and whether gravity assists without overloading the servo.
- Verify the front phone cradle does not reduce approach clearance on ramps or uneven ground.
- Measure actual PCB/battery/connector dimensions and cable bend radius.
- No 1:1 acrylic cutting or drilling templates have been released yet.
