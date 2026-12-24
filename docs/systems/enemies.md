# Enemies

Types, names and stages are in `object_types.md`. Fields `$33-$3F` are free for each object to use.

## Bank $01

- Installer (04): waits until the player is within `$60` by `$40`, flies to the spot at `$33` and `$35`, then its two arms (`$39`, `$3B`) push blocks together. The blocks are drawn on the map. Being squeezed on both sides does `$32` damage. If the player leaves, the rest is drawn at once. `$1F5E` allows one at a time.
- Installer arm (06): `$33` is the installer, `$37` bit 0 done and bit 7 block no longer carried (placed or lost), `$38` breaking, `$3A` parts blown up.
- Scrambler (0B): lands on the player, then picks Y, B or A at random (B twice as likely) and presses it. `$38` goes up 2 for a direction press and 1 for a button press; `$14` or more shakes it off. `$33` is set while it rides.
- CF-0 limb ends (0F): `$1F5B` bits 0 and 1 make the feet stomp, `$1F5A` makes all parts drop. A fist hit pushes the player 8 pixels a frame for up to `$3C` frames or until a wall.
- Hanged Reploid (11): four hitboxes. Cord cut: falls and hops after the player. Head box: falls and explodes. Third box: the upper half stays and shoots. Fourth box: normal damage. `$36` is the cord, `$38` the hanging x.
- Bobbing dasher (10): `$36` is the middle height, `$38` and `$39` the saved state during a dash.
- Hopping mech pilot (12): `$24` health. Hops low, hops high, dives from the air, or drops out and returns in its machine (enemy 14, slot in `$3C`). Its health is kept at `$7F:CDB7` while it rides. `$3A` and `$3B` index its attack list. Old camera limits are at `$7F:CDB1` to `$CDB6`.
- Rising floor (3E): drives layer 2 as its body. After the climb it fades to white, loads palette `$6E`, puts the player in the new area and sets checkpoint 1.
- Reaching chain (01): each link copies the angle of the one before from `$7F:CD55`; the last link steers. `$7F:CD50` counts links, `$CD52` counts hits (`$20` kills it).
- Armour piece (4E): param 0 helmet, 1 arm, 2 body, 3 legs, setting bits 1, 2, 4, 8 of `wram_armour`. In stage `$0B` param 1 also gives the uppercut (`$1FB1` bit 7).

## Claw flyer (enemy $0A), carried flyer (enemy $13), carrier door (effect $15)

The flyer comes down to 64 pixels above the player, dives at them at speed $0680, then drifts within $180 pixels of its home. `$31` home X, `$33` attributes, `$34` drift time, `$35` stop Y, `$37` hit the player, `$38` counter, `$39` arms open (picks the hit boxes), `$3A` bob centre, `$3C` bob state, `$3D` slot of its top part. New ones do not appear while 3 are alive (`$1F61`).
The carried flyer rides item 9 (`$33` = its slot, `$36` = its index into `$7FCD70`). When the carrier opens it turns into type $0A. If another object claims it in `$7FCD6A` it is held, then dropped, and explodes on terrain.

## Wall glider (enemy $1F), gas vent ($30), flame jet ($6A)

The glider slides down diagonally, clings on touching a wall, and either shoots (1 in 4, `$36`) or pushes off the other way. Block $3B ahead makes it brace; it then hops if it meets a floor and clings if it meets a wall. `$3B` = 1 while its second hit box is set. It dies below y $04F0.
The vent waits, leaks for 240 frames, and lights if a glider with `$3B` set touches it. Lit, it burns 90 frames. `$33` = lit, `$34` timer. The flame jet is the lit part only.

## Weather and plants (stage 2)

`$1F53` is the weather. In this bank 0 lets plants grow fully, 1 lets them grow small, 2 makes them sleep or hide, 3 is the storm.
- Sky farmer ($21): flies between x $0B88 and $12F0. Param 0 drops its seed when within 9 pixels of the player's x; param 1 when the player faces it within 72 pixels. Then dives at the player and leaves. After 300 frames it rises instead. `$34` top part slot, `$36` seed slot, `$38` patrol time, `$3A` has seed, `$3F` its health. Will not appear in weather 2. Shooting its top makes it crash.
- Seed ($24): becomes $27 (dropped in the storm) or $28 (any other weather). At most 4 plants (`$1F5D`).
- Clinging plant ($27): `$34` 0 free, 2 on the player, 4 floating away; `$36` storm form; `$37/$38` shake timer and count; `$39` counted in `$1F60`; `$3B` picked by lightning (makes it flash). 20 direction presses within one 128 frame period shake it off.
- Effect $21 sets the player's gravity to $80 while `$1F60` is not zero.
- Weather plant ($28): 21 health, `$34` drawn or not. Buried has no hit box.
- Lightning ($2B): works for player x below $1500. Every 120 frames in weather 3 it picks the nearest clinging plant and drops on it from the top of the screen with seven tail pieces. `$38` best distance, `$3A` target slot, `$34` hit something, `$36` drawn. With no target it only flashes the screen dimly.

## Banks $03 and $2F

- **Cannon driver** (enemy 0C). The parameter picks three parts from `$06:C29D`: body `$34`, mortar `$35`, legs `$36`. Body 0 waits for `$1F53`, breaks out, falls, then keeps firing one shot at a time. Body 2 keeps up to six shots alive at once. `$37/$3B` count live mortar shells and shots. `$3D` is the body step.
- **Sea Canthller parts** (enemy 2A). Follow the owner in `$33`. The parameter reads 8 bytes at `$06:CC5A`: hitbox, health, layer, animation, broken animation, job. A hit that breaks a part takes one from the owner's `$3F`.
  - Light: swings an angle in `$1F`. When it finds the player it narrows to a beam that hurts for one damage, then widens again. The Cx4 builds the window tables; they are double buffered at `$7F:E000`.
  - Three boxes at `$06:CD52` hide the player from the light.
- **Scanner** (enemy 3D). Three trigger points at `$06:D485`; each scanner spawns the next. It gathers eight parts, then moves to where the player was. On touch it freezes the game, scans, and adds one to `$1F59` (at most 3). It gives up past the x in `$3C`. `$35` counts parts still moving.
- **Alarm turret** (enemy 37). Solid box until `$1F57` is set. While the alarm rings the wait before the first shot is $32 frames and before later ones $1E, from the table at `$06:D040`.
- **Barrier orb** (enemy 3A). Checks up to four hitboxes a frame, chosen by the animation frame. `$35` set means the barrier is up. Breaking it stuns the enemy for 30 frames, then the barrier returns. `$38/$3A` patrol limits.
- **Crawling gunner** (enemy 3F). Turns at ledges and walls. `$3A` live shots. `$1F72` loads another palette and later destroys it.
- **Refleczer** (enemy 44). The parameter gives the wall in bits 2 and up and the mirror in bits 0-1. Waits 60 frames between firing animations. Shot field `$37` counts bounces, `$35` live trail pieces.

## Mecha-Arm (enemies 05 and 07)

05 builds 5 links, then the claw. Claw: `$33` last link, `$35` swing step ($0E to $32, $20 is centre), `$39` swing delay, `$3A` base attributes, `$3B` value given to the last link when it is destroyed. It looks for the player, then for type 13, within $30 pixels on both axes. Param 0 lets the player go; any other param throws them down for 4 damage.

## Scriver (enemy 09)

`$33` turn-round timer (150 frames), `$34` can turn, `$35` base palette, `$36` stand timer, `$38` start x. It hops until it is $80 pixels or more from its start and facing away, then turns. Param low nibble 0 starts awake; otherwise it sleeps until the player is within $60 by $20 pixels.

## Garakuta Robot (enemy 16) and scrap (enemy shot 04)

`$36` layers lost, `$33` wait before repair, `$34` scraps called, `$37` cannot be hurt while rebuilding, `$38` speed, `$3A` direction, `$3C/$3E` slots of the two scraps. The third loss destroys it. Scrap: `$37` owner, `$39` arrived.

## Croak Hopper (17) and baby (18)

17: `$37` baby slot, `$39` start x, `$3B` pointer to the action table, `$3F` baby is on its back (picks the hit box). With param set and sun, it smokes for 180 frames and explodes.
18: `$37` parent, `$3A` answer to the parent (6 falling back, 8 landed, $FF dead), `$3B` order from the parent (1 ride, 2 hop up, 3 hop at the player, 4 parent died), `$3C` hidden, `$39` destroy.

## Sole Solar (1A)

`$33` stem effect, `$35` charge effect, `$37` start y, `$3C` charge, `$3E` rapid shots alive, `$3B` timer. Param 0 fires one big shot (enemy shot 07), other params fire rapid shots (08), at most five alive at once. The charge step depends on the weather: 6 in sun, 3 plain, 1 mist. Param 0 needs weather 0 or 1, other params 0 to 2.

## Ramming jet (22)

`$36/$38` part effects, `$3A` rising, `$3C` highest y, `$3E` flags (bits 0 and 1 while ramming, bit 2 crash), `$33` ram time. Starts when the player touches a wall of tile $33. It rises while the player stands on it, and hurts them if they are pressed into the ceiling. Hitting a tile $33 wall destroys it and opens the wall.

## Sea-Canthller (29)

`$35` place in the path table at `$06:CB7D`, `$37` speed, `$39` angle, `$3B` attack, `$3C` rest, `$3D` attack table, `$3F` parts left. Path orders: 0 swim to a point, 2 break wall, 4 skip, 6 random branch, 8 jump, $0A stop, $0C end. Speed depends on the distance to the player. Drops four items.

## Chop Register (enemy 08)

Drawn as a Cx4 surface on layer 3. Angles in `$33-$35`, position in `$36-$3B`, layer 3 follows it. Seven hit points along its length at `$06:C0EE`: the first three only block shots, the last four can be hurt. Picks an attack from a 16-entry table; the third wait forces the stab and sweep. When beaten it explodes in place, frees the camera and may drop a random item. If `wram_final_stage` is 4 it turns into Zero at once.

## Dart launcher and dart (enemies 57 and 58)

- Stages 8 and 11. The launcher waits 30 frames between firing animations, and fires a dart while fewer than three are alive (`$1F61`). The dart rises to the player's height, at most 192 pixels, then flies level and speeds up to $0480. Shot down, it keeps flying for up to 20 frames, sinks and explodes.

## Hopping mech, scrap and other stage 1 and 2 enemies

- **Hopping mech** (enemies 14 and 15), ridden by enemy 12. The body starts nine objects: six parts, the core and two covers. It rises out of the ground, hops, stomps, shoots scrap, rests and repeats. After a stomp there is a 1 in 4 chance that a part breaks off. When beaten it sheds its parts, drops the pilot and sinks.
  - Body: `OBJ_HEALTH` is the innermost step, `OBJ_TILE_BASE` the timer, `$33` the pilot's slot, `$35/$36` the place in the move list, `$37/$38` new and old pose, `$39` bit 0 core destroyed, bit 1 attack over.
  - The core (param 4) holds the health, $1E. Parts copy the pose from the body. Params 0 to 4 trail it by 1 frame, 6 and 8 by 2; $0A and the covers follow it directly.
  - `$7F:CD90` ring index, from `$7F:CD91` the body's last places, `$7F:CDA1-$CDAD` the part slots.
- **Scrap shot** (enemy shot 06). Thrown the way the mech faces at a fixed speed, not aimed; the gravity zone's `$1F53` changes its path. Tile $3B makes it bounce.
- **Floating scrap** (effect 1A). Drifts between two heights. `$1F53` flips the pull.

## Other enemies from bank $04

- **Fishern** (19). Swims, and every $14 frames picks a move. Stops at the surface and stays within $48 of its home height. `$1F72` destroys it. `$33` palette, `$34` decide timer, `$37` target y, `$39` timer, `$3C` home y.
- **Bar Waying** (1B). In the stages it waits until the player is within $70 pixels, then pushes out a bar that locks the way, without moving. The sliding code runs only for param low nibble 0, which is never spawned. `$35` timer, `$36` probe side, `$37` bar slot or owner, `$39/$3A` bar length.
- **Shield soldier** (49), **shield** (4A), **saw** (enemy shot 20). `$34` choice, `$35` timer, `$36` shield held, `$37` shield raised, `$38` saw out. Shield and saw keep the owner in `$37`. The soldier waits to catch a shield that was knocked off.
- **Bubble Crab's drone** (25). Rises in enemy shot 09 to the water level, floats, aims once, flies.
- **Tipping beam** (48) with effect 38. Starts at angle $1A0 and tips to $1E4 when shot. `$33` angle, `$36-$3B` saved place, `$3C` piece count, `$3E` tip time. Piece slots are at `$7F:D400`.
- **Vehicle wall** (4F). Breaks into debris when the vehicle touches it.
- **Sliding crystal** (51). Reads moves from `$06:D825`: a state, then a 16-bit target. `$33` timer, `$34` list index, `$35` target, `$37` speed, `$39` twice the number of walls broken.
- **Loose block** (54) and its maker, effect 3C. Waits for `$1F57` when param bit 7 is clear; those made by effect 3C start at once. It loosens for $1E frames, falls, and carries the player.
