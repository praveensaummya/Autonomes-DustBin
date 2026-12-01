# Autonomous Dustbin Rover — V07 gravity-balanced dome swing lid

## Mechanism requested
The top cover is a removable dome assembly with a gravity-return rocker flap:
1. The orange half-sphere hood is stationary and removable.
2. The black curved rocker flap is the moving part.
3. Two side trunnion/pivot pins define a horizontal left-right axis.
4. Matching socket brackets are mounted on the inside sides of the dome.
5. The user pushes the flap inward; it rotates around the side pins and opens the waste entry.
6. The flap's mass centre is intended to remain below the pivot axis in its closed/rest position so gravity returns it to the closed position.
7. A black collar seats on the upper frame, traps the liner bag edge and retains the dome assembly.

## CAD geometry (provisional, mm)
- Dome outer radius: 126; outside diameter: 252.
- Dome shell thickness: 3 (conceptual 3D-printed shell).
- Dome base flange outer radius: 134.
- Black rectangular snap collar outer envelope: 276 × 316 × 6.
- Collar opening: 256 × 296.
- Dome front aperture is cut from the stationary shell; matching spherical shell patch forms the rocker flap.
- Rocker aperture/patch width is set by an 80 mm half-width clip box; the curved intersection with the dome naturally rounds the aperture to the dome surface.
- Pivot axis: X direction (horizontal left-right).
- Pivot axis centre in this model: Y = -82, Z = dome centre + 56.
- Two nominal 8 mm diameter trunnion pins (pin geometry remains adjustable).
- Two socket brackets with 9.2 mm nominal bores (4.6 mm radius), giving 1.2 mm diametral (0.6 mm radial) clearance around the 8 mm pins.
- Adjustable Ø9 mm lower-edge ballast rod, 140 mm long, shown below the pivot to bias the centre of gravity down.
- 35-degree open reference pose is stored as a hidden object in the model.
- Two travel-stop pads and a lower aperture seal placeholder are included.

## Body support and bag retention
- The upper trash area remains open-frame: no full-height upper side walls and no inner rigid waste tub.
- Four corner uprights support the black collar.
- Four collar snap hooks engage the corner uprights.
- The bag liner is folded over the upper opening and clamped by the removable collar.
- The 3 mm acrylic deck remains the waste floor and separates waste from the lower battery/electronics compartment.

## Manufacturing proposal
- Lower chassis/enclosure: existing 2 mm and 3 mm acrylic construction.
- Dome hood, rocker flap, socket brackets and snap collar: 3D-printed parts are the practical prototype route.
- Because the 252 mm dome may exceed the usable build plate, split the dome into printable sections and join them with screw tabs or keyed joints sized to the actual printer.
- The curved rocker surface should be printed smooth; add a soft edge seal where it meets the aperture.
- Use a metal pivot rod/pins or metal inserts if printed pins show wear.
- Provide an accessible way to remove the collar and lift off the dome for cleaning.

## Gravity-return tuning — not yet validated
The CAD shows an adjustable ballast placeholder below the pivot. This gives the intended restoring tendency, but does not prove the flap will reliably close under its own weight.
Before finalizing:
1. Print/cut the flap and pivot brackets.
2. Assemble with low-friction pins and no servo.
3. Move the flap through its full travel and check for binding.
4. Adjust ballast mass and position until the flap reliably returns from several open angles.
5. Add end stops so it cannot rotate into the hood or jam.
6. Add a replaceable soft seal to reduce odor/pest gaps.
7. Test the flap with a realistic bag liner and waste load.

## Still provisional
- Dome and aperture dimensions are design estimates based on the 280 mm body width; they are not taken from a supplied physical lid.
- Exact pivot pin length/diameter, socket tolerance, flap clearance and ballast mass need prototype tuning.
- The 35-degree open pose is a visualization reference, not a validated travel limit.
- The servo may be unnecessary for this purely gravity-return manual rocker flap; keep it only if a powered release or assist is required.
- No fabrication-ready STL/STEP or cutting drawings have been released.
