# Player

Code: `$08:9428-$08:C672` (`update_player`). The player's slot is at `wram_player_active`. Field names are in `config/structs.yaml` under `player`.

## Each frame

`update_player` runs these in order:

1. Join the terrain sides and the solid object sides into `PLAYER_SOLID_SIDES`.
2. Work out `PLAYER_HURT_OFF`: damage is off while any of the three invulnerable flags is set.
3. Set gravity from the water level, make splashes and drips.
4. Add button presses faked by scenes (`PLAYER_SCENE_PAD_HELD`, `PLAYER_SCENE_PAD_PRESSED`) to the real ones.
5. Switch weapon, then let three weapons press the fire button by themselves (see Weapons).
6. Run `player_start` once, then `player_run`.
7. Slow and apply the push speed, make breath bubbles, load the tiles of the current frame.

`player_run` counts down the hurt blink, checks the input command, updates the charge, the dash taps and the dash button, then the low health pose. Then it takes a forced state if one is set and jumps through the state table by `PLAYER_SUB_STATE`. `PLAYER_STEP` is the step inside a state.

## States

| State | Routine | What it does |
| --- | --- | --- |
| `$00` | `player_stand` | Waits. Down on a ladder top climbs down, up on a ladder grabs it. |
| `$02` | `player_walk_start` | Five frames of slow steps, then `$04`. |
| `$04` | `player_walk` | Walks at a speed that depends on the slope. |
| `$06` | `player_jump` | Rises while the jump button is held. |
| `$08` | `player_fall` | Falls, at most `PLAYER_MAX_FALL_SPEED`. |
| `$0A` | `player_land` | Four frames on landing. |
| `$0C` | `player_die` | Freezes everything for 30 frames, bursts, fades to white. |
| `$0E` | `player_hurt` | Thrown back. With the body armour the upward throw is half as fast. 60 frames of blinking after it. |
| `$10` | `player_wall_kick` | Four frames on the wall, then jumps away. Holding the dash button gives dash speed. |
| `$12` | `player_wall_slide` | Eight frames of hanging on, then slides down. |
| `$14` | `player_dash` | Dashes for up to 33 frames (timer $20) while the button or direction is held. |
| `$20` | `player_dash_end` | Eight frames after a dash. |
| `$22` | `player_arrive` | Drops in at the start of a stage. |
| `$1A` | `player_leave_stage` | Waits where the player stands, poses, teleports out. The walk to the middle is in the code but is skipped. |
| `$24` to `$2A` | `player_ladder_grab`, `_climb_off`, `_climb_down`, `player_ladder` | Ladders. Climbs twice as fast with the arm and leg armour. |
| `$40` | `player_new_power` | Stands 10 frames, then fires for 200 frames, then goes to state `$1E`. |
| `$42` | `player_uppercut` | The secret uppercut. |
| `$48` | `player_water_jump` | Two frames, then a jump, from the water surface. |
| `$4A`, `$4C` | `player_first_shot`, `player_second_shot` | The two charged shots of the arm armour, standing. |
| `$4E`, `$50` | `player_air_first_shot`, `player_air_second_shot` | The same in the air. |
| `$54`, `$56` | `player_air_dash`, `player_air_dash_end` | Air dash, up to 17 frames (timer $10), needs the leg armour. |
| `$58` | `player_giga_crush` | See below. |
| `$5C`, `$5E` | `player_flame_dash`, `player_flame_air_dash` | The dash of the charged Speed Burner, faster and invulnerable. |

The other states belong to scenes. `$5A` rides a bike and gets off; `$62` and `$64` ride one until the stage ends, `$44` walks across the ending, `$34` teleports out, `$3A` walks to the left side of the screen and turns.

## Moving

- `PLAYER_RUN_SPEED` is the speed used in the air. It becomes `$0375` after a dash, so a dash jump keeps its speed.
- Dash: the dash button, or two taps in the same direction within 12 frames. Not possible from every state: `check_can_dash` lists them.
- Walls: `check_walls` returns the wall's tile kind. `$3E` hurts, `$3F` kills. The feet of a wall slide are tested with `probe_spikes_ahead`.
- `PLAYER_SLOPE_PUSH` moves the player on slippery slopes, up to $0400. Conveyors and moving slopes change X directly. `PLAYER_PUSH_X_SPEED` is applied but only ever cleared.
- Below the water level gravity is `$20` instead of `$40`. In water tiles it is `$21`, with maximum fall speed `$FD40` instead of `$FA80`.

## Shooting

`shoot_standing` and `shoot_while_moving` differ in how they pick the pose. Both:

1. Stop when `PLAYER_SHOT_COUNT` has reached `PLAYER_SHOT_LIMIT` for the weapon.
2. Call `choose_shot`, which takes the energy and returns the shot type. The base cost is halved with both the helmet and body armour. The extra cost of a charged shot is halved with the helmet alone.
3. Fill a shot slot and set the shooting pose for 16 frames (`PLAYER_SHOOT_POSE_TIMER`).

Charge: `PLAYER_CHARGE_TIME` counts frames with the button held. The levels start at 20, 80, 140 and 200 frames. The last two need the arm armour and give two shots, held in `PLAYER_FIRST_SHOT_READY` and `PLAYER_SECOND_SHOT_READY`. The second goes off with the next press of the fire button.

Three weapons press the button for the player:

- `repeat_fire_bubble_splash`: every second frame while held.
- `fire_silk_shot_ring`: a charged Silk Shot first gathers eight pieces around the player.
- `hold_fire_for_strike_chain`: presses the button while a chain is out and `wram_shots_after_enemies` is set.

## Giga crush

`player_giga_crush` floats the player for 30 frames, darkens the screen, and draws two circles with the window registers. The outlines are built with a circle algorithm in `build_inner_circle` and `build_outer_circle`, then written to tables that HDMA sends to the window edges. Window and colour settings are saved at `$7F:CD40` and put back at the end. Enemies, shots and effects are frozen until the wipe is over.

## Uppercut

`check_combo_input` watches for the command in four steps (`PLAYER_COMBO_STEP`), with a time limit in `PLAYER_COMBO_TIMER`. It goes straight to state `$42`, only with health exactly `$20`, `wram_uppercut` bit 7 set and the buster selected. The uppercut is a shot of type 4 that moves with the player.

# Terrain

Code: from `probe_terrain_long` (`$08:CB5C`) to `check_wall_left` (`$08:D692`). The player and all objects use the same routines; `wram_player_collision_pass` is set while the player is tested.

- `collide_floor_or_ceiling` tests three points of the hitbox: middle, left, right. Rising tests the ceiling, falling the floor. `collide_walls` tests the side.
- Each point gives a tile kind. The low six bits pick a routine from three tables: walls, ceiling and floor.

| Kind | Meaning |
| --- | --- |
| `$00`, `$0F`, `$10` | Empty, out of water |
| `$01` to `$04` | Steep slopes, two tiles per step |
| `$05` to `$0C` | Gentle slopes, four tiles per step |
| `$0D`, `$0E` | Water, water surface |
| `$11` | Quicksand: slows sideways moves, sinks slowly |
| `$12`, `$13` | Ladder, ladder top |
| `$33` to `$3D` | Solid. `$37` and `$38` are conveyors; `$39` and `$3A` lie below a slope |
| `$3C` | Solid, but the helmet breaks it |
| `$3E` | Spikes: 2 damage |
| `$3F` | Deadly |

Bit 7 of the tile makes a slope slippery, bit 6 makes it move sideways.
