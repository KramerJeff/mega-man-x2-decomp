# Vehicles

## Ride armour (vehicle 0)

- **Ride armour** (vehicle 0). `OBJ_SUB_STATE` picks the move. Up and jump together eject the rider. A direction double tap within 12 frames, or the dash button, dashes. Holding fire for 60 frames starts the drill; letting go lunges.
  - Fields: `$33` facing ($40 right), `$34` air speed, `$36/$3A` pad held and pressed, `$0B-$0D` double tap, `$26` hurt timer, `$27` health ($20), `$32/$47` blink before the blast, `$3E` blast step, `$40-$46` knockback and the saved speeds, `$48/$49` fire hold timer and state, `$4A` hover time.
  - `$10`: bit 0 asks for the rider to be thrown off, 1 knocked back, 2 blown up, 3 dash came from the button, 4 dash asked for during the drill, 6 has a rider, 7 out of health.

## Ride chaser (vehicle 1)

Sub states: parked, setting off, driving, jumping, falling, turning round.
- `$33` facing ($40 = right), `$34` animation, `$35/$36` slope now and last frame, `$37/$38` pad held, `$39/$3A` pad pressed, `$3C` fire pose timer, `$3D` boosting (2 = yes), `$3E/$3F` fuse. `OBJ_GROUP` bit 6 = ridden, bit 7 = turning, bit 1 = jumped, bit 2 = driving uphill.
- The dash button (A, after button mapping) boosts: top speed $0600, against $0400 on the flat. Uphill is slower ($0380 steep, $03C0 gentle), downhill faster ($0480, $0440).
- Leaving an uphill slope onto the flat gives a jump speed worked out by the Cx4 from the X speed.
- Up and jump together gets off. The player leaves with the bike's speed, but at least $0178.
- A wall destroys it. With health exactly $80 it lights a fuse: the flash gets faster from 30 frames down to 0, then it explodes.
- The fire button fires shot type $24. Getting off spawns shot type $25, the ram hit.

## Road rider (enemy $47)

Uses the ride chaser's drive, ramp and exhaust routines. Only one can live at a time. Turns its speed toward the player up to $0400. `$33`, `$35`, `$36`, `$3D` mean the same as on the ride chaser. A wall destroys it. Effect $30 is spawned with it.

## Ride Loid (enemy 2F)

- **Ride Loid** (enemy 2F). With parameter 0 it places an empty ride armour and jumps to it at once when hurt, or 60 frames after the player comes within $60 pixels. If the player boards first, it shoots from the ground. Bit 7 of the parameter starts it already aboard, with $30 health. `$36/$38` knockback speeds, `$3B` last health, `$10` bit 6 aboard, bit 7: jump on without the random turn back, set by a wall or by a player $18 or more above.
