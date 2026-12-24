# Items and stage objects

## Items

- Weapon energy, health, extra life, sub tank and heart tank share a pattern: pop up, fall, rest, collect. Dropped ones (param bit 7 clear) last `$F0` frames on the ground and blink for the last `$3C`.
- `OBJ_WEAKNESS` not zero means a Strike Chain holds the item. `OBJ_DAMAGE` is the life timer, `OBJ_HEALTH` the amount left to give.
- Low 7 bits of the param 0 gives 8, any other value gives 2.
- With full health, a health item adds to sub tanks: `$80` empty, `$8E` full.
- The sub tank item's param is its bit in `wram_armour`. The heart tank's param is its bit in `$1FD3`.
- Doors: open, move the player and camera, close. The blocks for each stage are at `$06:E375` and `$06:E3BD`. Type `$11` is only there when a hunter's place matches the stage.
- Doors clear enemy shots, shots and (outside stage 8) items; clearing enemies depends on the stage.

## Stage objects

- Section lines: types `$15`, `$18` load sprite graphics; `$16`, `$19` background tiles; `$17`, `$1A` palette; `$1C`, `$1D` Silk Shot kind. `$15` to `$17` and `$1C` look at x, the rest at y. The high half of the param is the section before the line (smaller x or y), the low half the one after.
- Action line: 12 pairs of actions by param: loop back, colour maths, and making or removing items `$0E`, `$0F`, `$13`, `$14`. Not in any stage's spawn list.
- Checkpoint line: param low 6 bits the number, bit 6 vertical, bit 7 the side.
- Palette zone: boxes at `$06:EE5B`, 8 bytes each; the param is also the script number.

## Stage 0 assembly line (items 08, 09)

Item 09 loads a type 13 and an effect 15 when param is 2 and fewer than three flyers are alive (`$1F61`), then slides on, slowing at each station. Trays share a state byte in `$7FCD70` by number (`OBJ_CONTACT`): bit 1 robot on the tray, bit 2 robot was hit, bit 3 robot has flown off, so the tray drops away, bit 7 player on it. It drags the player along.

## Weather (effect 19)

A queue of 16 states at `$7FCD90`. `queue_weather` adds the wanted state, and adds darken (4) before mist or rain and lighten (6) after them, but nothing between mist and rain. The Weather Crystal calls it when shot. States: 0 plain, 2 sun, 4 darken, 6 lighten, 8 rain, $0A mist. It picks by the player's x after 600 frames without a change, or at once when the player enters another stretch. Removed at player x $1780.

## Jet platform (2C) and wall walker (2D)

2C: `$33` time left, `$35` start y. Param bits 7 and 6 add a wall walker on its left and right, bit 5 moves it sideways.
2D: `$33` timer, `$34` attributes. Param bit 7 means it sits on a 2C, bit 6 faces right, bit 0 stays still.

## Rising lava (2E) and column (31)

Starts at player x $0290, rises from $0320, ends at $0490. `$34` times it was slowed near the player, `$35` bit 6 keeps the camera bound. The column edits the back map one block at a time and drops enemy shots 0F.

## Rising lift (enemy $1C)

Param 0 moves the back layer up at $0100 and spawns five platforms. The platforms rise, keep rising for 30 frames once above y $00D0, then jump down $0500. All go when the player's x is below $0880, or when x is $0A70 or more and y is less than $0350. Param 0 also hides layer 2 when the player crosses x $0A70.

## Breakable block ($64), breakable section ($66)

Two health, weakness row $19. The first swaps the block, the second changes a map section (9, or $0B when param is $1E). Pieces are effect $37, numbered from the param.

## Breakable wall (enemy 46)

- Stage 7. Health is set to ten, but the first hit that does damage starts the crumbling. Shakes for 120 frames, then goes in seven map changes 2 frames apart and drops three items.

## Sinking platform (item $12)

Starts to sink 10 frames after the player first steps on it, even if they step off, until y $0710, making smoke at y $06B0. `OBJ_FLOOR_SNAP_OFF` is its sound timer, `OBJ_FLOOR_TILE` the wait, `OBJ_WALL_TILE` the frames left.

## Light capsule (4D, 5C)

Removed when the player already owns the part. In stage 11 it needs every armour part, sub tank and heart tank, health $20 and `$1FB1` bit 7 clear. Rises out of the ground, locks the camera (old bounds kept at `$7F:F000`), opens, makes the hologram, waits for the player, then plays a scripted pad demo from `$06:D72D` with the default button map (`$7F:F008` keeps the player's).

## Smaller objects

- Drone launcher (53): only the shots listed at `$06:D870` reach its shell box; others test the core box. Breaks open by `$06:D884` health steps. `$39` flash, `$3A` step.
- Sliding block (39): `$37` pointer into a move script (direction, target), `$36` can be shot. Crushes the player with `$7F` damage when both sides are blocked.
- Rocket platform (62): `$36` pointer to its move list, `$34` index, `$39-$3E` its three flames.
- Falling girder (52): solid until shot down, then a ramp worked out in code. `$1F54+param` remembers it.
- Searchlight (55): the player is safe on terrain type `$0F`. The alarm sets `$1F57`.
- Gravity zone (1B): records of 9 bytes at `$06:E9D9`: kind, left, right, top, bottom. Kinds: light, heavy, or a cycle.
- Boss teleporter (0D): `$06:E698` maps the param to a bit in `$1FD9`.

## From banks $03 and $2F

- **Breakable crystal** (enemy 40). Drawn into the map while at rest and as a sprite while it falls. `$7F:CD90` holds each one's break stage and `$7F:CDB0` its saved y. Falling onto a vehicle also cracks it.
- **Alarm blocks** (enemy 41, item 15). One per 32 pixel column from x $1030. `$7F:CDB6` marks a busy column, `$7F:CD90` its height; the limit is at `$06:E6EE`. The alarm level sets the fall speed.
- **Particle** (effect 10). `OBJ_SUB_STATE` picks play once, hold, loop, timed, moving, or tied to an owner in `OBJ_SPAWN_FLAG` or to the player.

## Weather crystal and sponge stage back

- **Weather crystal** (enemy 20). Takes the colour of the weapon that hits it and sends it to `$07:FD27`. `$33` palette, `$36-$38` palette pointer, `$39` colour timer.
- **Sponge stage back** (small object 0C). Picks a section from the player's place with the table at `$06:F170`, hides layer 2, redraws it, then shows it.

## Small parts from banks $04, $05, $06, $13 and $15

- `aim_lob` takes a start, a target and a launch speed, searches for the angle, and returns the x and y speeds.
- `list_pickup_items` returns the slots of pickups for bank $00.
- `queue_two_big_sprites` fills two eight-byte records at `$1E28` for `cx4_draw_big_sprites`; used by the title card model (enemy 6D).
- `scroll_big_sprite_to_object` sets HDMA scroll values at `$0992/$0994` from the object's place.
- **Crab water level** (effect 1C param 4). Follows a table at `$06:EA09` and writes `$1F40`.
- **Assembly tray maker** (small object 06). Active while the player is between x $1500 and $18FF. Makes five trays, waits 44 frames.
- **RAM stubs** (bank $06). Three short stubs for NMI, IRQ and crashes.
- **Cx4 self test** (bank $13), called from `boot_cx4` at `$00:CE5F`. Eight tests: data ROM, registers, RAM, ROM checksum, program pages, squares, fixed numbers, table sum. Failures go to `$1F53-$1F5A`. Holding B on pad 2 shows the text and runs all eight tests; otherwise only five run (data ROM, registers, RAM, fixed numbers, table sum).
- **Ending windows** (end of bank $15). Fill HDMA tables at `$08D1`, `$0952` and `$0962`; first add colour, then subtract once the player has landed.
