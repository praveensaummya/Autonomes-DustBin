# Autonomous Dustbin Rover — V10 taller upper garbage module

## Design change from V09
- Increased BODY_H from 190 mm to 240 mm (+50 mm).
- The lower rover chassis, 3mm divider interface, battery/electronics trays, removable mounting system, front LCD and phone cradle remain at their V09 coordinates.
- Upper corner supports and the upper front garbage wall become 50 mm taller.
- Moved the flat rocker-door opening upward by 25 mm to keep it visually balanced in the taller front wall.
- Flat door remains 3mm acrylic with side pivot pins and MG996R servo mounting.
- Existing detachable upper module attachment remains unchanged.

## Vertical dimensions (provisional, mm)
- Lower electronics bay top / divider start: Z = 100.
- Trash floor / divider top: Z = 103.
- Upper body top: Z = 290 (was Z = 240 in V09).
- Upper garbage wall height above trash floor: approximately 187 mm (was approximately 137 mm).
- Added vertical clearance: 50 mm.
- Rocker aperture: 126 W × 82 H, moved from Z=146–228 to Z=171–253.
- Phone and LCD remain at their V09 front positions.
- Battery, ESP32, BTS7960 drivers, BMS and lower trays remain unchanged.

## Structural and handling effects
- More vertical clearance is available for the bag and waste.
- Taller uprights and front wall experience more bending leverage.
- Raising the waste compartment raises the possible centre of gravity. Keep heavy waste low and check the loaded rover's stability, braking and turning behaviour before use.
- Validate that the 2mm acrylic uprights/front wall are adequately braced; consider built-up corner posts or small gussets if they flex.
- The 3mm divider should remain supported by the existing underside stiffeners.

## Geometry verification
- 126 shapes in the model check.
- Invalid shapes: none.
- FreeCAD archive integrity check passed after save.

## Still provisional / before fabrication
- Actual phone and MG996R dimensions have not been measured.
- Actual garbage-bag size and full-load mass are not specified.
- The taller frame's lateral stiffness and rover tipping margin need physical testing.
- No final hole schedule or 1:1 cutting/drilling templates have been released.
