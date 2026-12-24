# Bosses

## CF-0 (enemy 0E, opening boss)

Param: 0 body, 2 right leg, 4 left leg, 6 right arm, 8 left arm, $0A head, $0C shoulders (sides as seen on screen). The body moves the back layer. It writes a sub-state plus $80 to each part's order byte; the part clears it and sets its bit in `$1F53` when its animation ends.
Only the head has health (32). Hit while it waits in sub-state $14, it strikes back towards the player; if nothing hits it for 60 frames it carries on.
`$33` time left in the current move, `$34` pointer into the move list (body). For the head: `$33` blink, `$34` base attributes, `$35` counter step, `$36` flip, `$37` timer.

## Morph Moth, first form (enemy 3B)

- **Cocoon** (enemy 3B), Morph Moth's first form. Order: swing, let go, roll, shoot a thread, climb, spin while firing, repeat. At under 12 health it falls, climbs away, breaks blocks of the room and spawns enemy 4B with at least 12 health: it first raises its own health to $0C if lower, then copies it.
  - It is turned by the Cx4 and its tiles are uploaded over six frames (`$37`). `$38` swing speed, `$3A` angle drawn, `$3E` scale, `$35` hit flash or burning. Shots 0E, 17 and 23 set it on fire.
  - The thread is a list of effect slots in `wram_part_list`.

## Morph Moth, second form (enemy 4B)

`$33` beam time, `$34` flash time, `$36` attributes, `$38` the wings (effect 10), `$3A/$3B` wing frame and script, `$3C` beam angle. States: hover above the player, swoop that rebounds off walls and drops dust, beam. The beam is a Cx4 light beam shown through a window, and its colours come from `$06:D64F`. A hit by Speed Burner and two other shot types ($0E, $17, $23) makes it flinch.

## Wire Sponge (enemy 23)

- Enters on a chain, fills its health and picks from: jump, chain dash, spin chain, climb. Below $0A health it calls lightning.
- Chain dash: throws the hook at a wall, is pulled along, bounces off. Climb: hangs from the ceiling, goes up and down, drops seeds.
- Lightning turns on an angry mode for 600 frames.
- Shot types $0B and $14 (Sonic Slicer) knock it back. Only a last hit by $0B cuts the boss in half; any other, $14 included, makes it explode.
- `$33` timer, `$37` hit flash, `$38` palette, `$39` climb counter, `$3A` wait before the next seed, `$3B` climb step to return to (and defeat step), `$3C` seeds dropped, `$3D` last attack and repeats, then last shot type, `$3E` delay.
- `$7F:CD90` chain length, `$7F:CD91` hook landed, `$7F:CD92` seeds alive, `$7F:CD94` angry mode.

## Wire Sponge shots (enemy 23)

- **Wire Sponge shots and effects** (enemy shot 10, effect 1F). Owner in `$38` (shot) or `OBJ_SUB_STATE` as a word (effect). `$7F:CD90` is the hook's distance count, which tells each chain link when to start. `$7F:CD91` is 1 when the hook lands. When `$7F:CD94` is 2 the hooks do 4 damage and the chain throws sparks; the other shots still do 2. `$7F:CD93` removes the hooks and chain links, not seeds, vines or lightning.

## Magna Centipede (enemy 34)

- Param 0 body, 1 tail, 2 magnet pull, 3 throw. The magnet moves the player towards the boss; walking away slows it.
- Moves: wait, jump, switch between floor and ceiling, tail shots, four blades, grab, teleport.
- A grab holds the player. Enough button presses break free. If not, the player is infected one more level and thrown.
- Infection `$39`: 1 stops charging, 2 also limits shots to one, 3 also stops fast movement, 4 also cuts jump height. Each level adds the ones below.
- A knock back can destroy the tail for good (`$1F55`). Once the tail is gone the boss always picks the tail shots; the blades and the grab are what end.
- `$33` flip bits, `$34` timer, `$35` hit flash, `$36` flags (1 player held, 2 hidden, $40 tail hidden or gone, $80 grab landed), `$37/$3A` scale while teleporting, or presses made and needed.
- **Blades** (enemy shot 16). Fly out. Two blades surround and orbit the player, three when health is under 16; the others wait to be recalled. They strike together and return. `$1F53` and `$1F54` hold one ready bit per blade; `$1F56` is the shared orbit time.
- **Tail shots** (enemy shot 14). Home for a while, then keep going straight.

## Overdrive Ostrich (enemy 35)

- Waits until the player stands on the ground, then pulls them through the door. Two helpers play the entrance: a far runner that crosses the background, then a far leaper drawn by the Cx4 while it grows. The leaper leaves its place in `$7F:CD91-$7F:CD95` and raises `$7F:CD90`; the boss then lands there and fills its health to $20.
- Attacks, by `OBJ_SUB_STATE`: 4 run at the player, 6 the same with hops, 8 jump and throw a homing slicer, $0A leap to the player's x and throw five slicers up, $0C run off into the background and come back down on the player.
- Attack choice: a 16-entry row at `$06:CF40`, with another row at 10 health or less. The same attack comes at most four times in a row (three in stage 7). Off screen it always picks $0C. A jump with the player above becomes a leap.
- The run speed rises as health falls (table at `$06:CF24`). Touching the player during a run pushes them for 32 frames (`$38` time, `$39` speed).
- Crystal Hunter freezes it: it slides, lands, waits 65 frames, then breaks out.
- Beating it gives Sonic Slicer (`wram_weapon_energy+8`), or sets bit 6 of `$1FD9` in stage 12.
- `$33` base attributes, `$34` timer, `$35` flash time, `$3B` weakness mask, `$3C` repeats, `$3D` last attack, `$3E` forced leaps still to do at low health.

## Overdrive Ostrich's slicers (enemy shot 17)

- Param 0 homes: it falls past the player, turns, crosses, turns up and leaves. `$37` is its angle, `$39` its speed; the Cx4 turns them into X and Y speeds.
- Param 2 with a high nibble of 0 to 4 goes up off the screen and comes down at an offset from the player (`$06:E0C2`).

## Bubble Crab (1E)

`$33` death, `$34` timer, `$35` left edge of the arena, `$37` gravity ($60, or $30 when it is under the level in `$1F40`), `$38` claw touched the player, `$39` blink, `$3A` palette, `$3E` last shot type. `OBJ_TILE_SET` holds the shield's slot.
The shield (param 2) is the back layer bent with HDMA, with $23 health. The crab cannot be hurt while it is up. A claw attack that misses for 30 frames turns into a claw jump. Under 8 health it only fires the five-bubble spread instead of releasing small crabs.

## Flame Stag (enemy 38)

- Kicks off the wall on entry. Moves: wall jump, flame dash, wall climb and dive, two flames, grab dash.
- Grab: carries the player up, turns over at the top of the room and slams down for 5 damage.
- Shot types $08 and $11 (Bubble Splash) start `stag_bubble_hit`, which lets the player go and knocks the boss back.
- Health under $10, or any stage but 4, sets `$7F:CD91`: another attack row with the grab dash, and a second palette.
- `$33` explosion state in the body, owner in a child; `$36` palette, `$34` timer, `$35` hit flash, `$37` wall speed, `$39/$3A/$3B/$3C` dash timer, player touched, hold time, slam step.
- `$7F:CD90` time the antler flames stay hidden, `$7F:CD92` being knocked back, `$7F:CD93` counts fire trail pieces and fireballs together.

## Flame Stag's flames (enemy shot 1A)

`$37` owner. The aura follows the boss and ends when its sub-state and step change. `$7FCD93` counts fire trail pieces and fireballs together, `$7FCD92` cancels those not thrown yet, `$7FCD91` gives them the second palette.

## Crystal Snail (1D)

`$33` timer, `$34` spin direction, `$36/$37` tile base and attributes, `$38` blink, `$39` flip, `$3A` flags (bit 0 has put the shell back on, bit 1 hit a wall while shell-less, bit 6 inside the shell, bit 7 shell-less), `$3B` shell angle, `$3D` which third of the turned shell picture is being drawn, `$3E` spin speed.
Magnet Mine, plain or charged (shot types $0D and $16), knocks the shell off. Hitting the wall then costs 2 more health.
Slow time: `OBJ_SPAWN_FLAG` counts 600 frames; the player and shots are frozen every other frame. It ends when the player dies.

## Snail crystal and shell (enemy shots $0B, $0D)

The crystal flies, breaks on terrain, or traps the player (`$1F55` raised). In the air it falls with them, shakes the screen on landing and bounces once. On the ground 50 presses of any button free them. The shell bounces three times, is solid, and a dash into it knocks it away at $0200.

## Wheel Gator (enemy 3C)

- **Wheel Gator** (enemy 3C). Works against a moving liquid surface, read from `$6B00` with the start in `$1F57`. Attacks: dive, bite from below, wheel from below, throw 2 or 4 wheels, drill, catch.
  - Bite: holds the player and hurts every 64 frames; 36 button presses break free.
  - Drill: flies sideways and breaks any wall except tile $3E, which stops it. The replacement tiles are at `$06:D3EC`.
  - Catch: used when the player has shots out and is on the ground. It swallows a shot and spits it back four times. The table at `$06:D444` says which shot types work.
  - Shots 0C and 15 pull it out. `$37` stays set after half health and changes the choice table row. `$3E` last attack.
- **Wheel Gator shots** (enemy shot 1F). Parameter 0 splash; 2 wheel under the player; 4 and 6 thrown wheels in front and behind; 8 and $0A spat shots; $0C wheel on the surface. `$1F55` counts live wheels and splashes.

## Wheel Gator's pool (enemy 45)

- Keeps 128 surface heights in a ring at `$6B00`, start in `$1F57`. Each frame it writes its height to two new slots at the front. Small waves run until `$1F53` asks for big ones; five rounds of big waves clear it.
- Lifts the player to the surface unless `$1F54` is set. `$33-$35` speed, `$36` acceleration, `$39` wave size, `$3A` limit, `$3C` repeats.

## Raider Killer (enemy 33, stage 5)

- **Raider Killer** (enemy 33). Before the fight it plays `update_boss_scanner` `$1F59` times and changes its palette each time. Level 0 and 1 choose jump slash or slash; level 2 adds the plain jump; level 3 adds the wave. It also uses the wave after a slash or a landing whenever the player is charging and no wave is alive. `$34` slashes left, `$36` low or high slash, `$37` hit flash, `$38` wave shot alive.
  - The wave is drawn on layer 3, with an invisible object for its hitbox.

## Serges (56) and Violen (5A)

Both: `$34` facing, `$35` flash time, and a record of the meeting in `wram_hunter_state` bit 5 so the first talk plays once.
- Serges: `$37` flags for the platform (bit 0 normal platform animation (7), bit 6 leave, bit 7 mine-laying platform animation (8)), `$38` mine spot, `$39` mines in place. He guards when the player presses shoot, and the barrier blocks shots for a while after that. A hit starts the spin jump, drawn by the Cx4.
- Violen: `$37` shot count, `$38` ball flags (bit 6 done, bit 7 out), `$3C` wall set. In stage 9 he also changes the walls of the room and has other weaknesses. The ball reports back through its parent's `$38`.

## The tank (enemy 61, stage 10)

- **Hunter tank** (enemy 61). Parameter 0 body, 2 guns, 4 and 6 extra parts. The body is the back layer. It shifts after each of the first three guns, halts after the fourth, and becomes a wreck when the beaten Serges lands. `$7F:CD94` stage of the fight, `$7F:CD95` which gun fires, `$7F:CD98-9B` broken guns, `$7F:CD9C` finished.

## Serges on the tank (enemy $63), platforms (item $17)

The tank is enemy $61. In the first phase Serges cannot be hurt: he moves in steps of 30 pixels between four rows and orders the gun on his row to fire. When all is lost he fights himself: moves away from the player's height, shoots enemy shot $2B, flinches when hit. Beaten: freeze, message $3A, armour breaks, falls, explodes and ends the stage (`wram_final_stage` = 2).
`$33` timer, `$34` hurt flash, `$35` palette, `$36` wait before next shot, `$37` startled time, `$38/$39` state to go back to (`$39` is also the defeat step).
Param 2 is a part drawn over him; it copies his place and picks an animation from `$7FCD96`.
The platforms ride in with the tank, then swing about their start height (kept in `OBJ_DAMAGE`). They hold still when his health reaches 0, and fall when the tank passes them.

## Serges' tank shots (enemy shot 2B)

Param 0 bounces along the floor, 2 flies out and back, 4 homes (`$3B` angle), 6 flies straight, 8 stops and splits into four of param $0A (`$3D` direction). `$39` is a timer.

## Agile (enemy 36)

- Drops in, talks (message $1A), fills health, then fights with a dash, a jump slash that sends a wave, and a guard. Loses with message $1B and leaves upwards.
- Stage hunters share `$04:BE69`, which says who is in this stage from `wram_hunter_state`: 0 Agile, 1 Serges, 2 Violen. Agile's intro starts enemy 56 or 5A when it is not Agile's stage.
- Two more objects (params 1 and 2) replay its old heights from `$7F:D000`.
- `$33` timer, `$34` mirror, `$35` hit flash, `$36` saved weakness, `$37` saved section, `$38` slot of the other hunter.

## Agile's machine (enemy 59, bank $15)

- Core (param 0) and two arms (params 2 and 4). It drifts, then picks an arm attack, a ram or six shots. If both arms land they turn into floor and the camera goes up; if one hits the player, both shatter and there is no climb. At the top (`$38` set) only the ram and the six shots are left.
- The six-shot attack starts enemy 5D and waits for `$1F57`.
- Core: `$33/$34` timers, `$36` hit flash, `$37` ramming flag, keeps the glow on, `$38` top reached, `$39/$3B` arm slots.
- Arm: `$33` timer, `$35` length, `$3D` core slot. The length picks the animation, the solid box and the tiles it becomes.
- Beaten: message $38, arms explode (`$1F5E`), explosions, `wram_final_stage` = 3.

## Agile's scrap (2A, 5D)

Six scraps fly in; the marked one passes its position and speed through `$1F58-$1F5D`, and the ball flies on from there. `$37` is its scale.

## Zero (68)

`$34` palette, `$35` flash, `$36` rock count, `$3B` holding the player. If all three hunters are beaten the Zero that appears is a copy, and the real Zero destroys it in a scene, breaks the floor and leaves. If not, the player fights him. After the fight he breaks the floor too. The ground punch throws rocks in three steps.

## Zero scene effect (effect $3F)

Params 0 and 2 follow Zero's slot (`OBJ_Y_ACCEL`). 4 is a shot flying right to x $0EA8. 6 makes random explosions for 60 frames. 8 is a six frame flash. $0A sets `wram_pause_off`. $0C changes three map sections in a row downward.

## Sigma (67) and his face (5E)

- Sigma: `$36` no touch damage, `$37` flash time, `$38` player's zone. Attack odds at `$06:DC67`, with another table below 16 health. `$1F60` counts his images and electric balls.
- The face is two wireframes, head and jaw. It charges, teleports, spits two orbs that become enemies, sweeps the floor with a beam, and can stick to the player until buttons have been pressed `$1E` times. Its working values use `$0880-$08AB`, the fade palette memory.
