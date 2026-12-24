# Weapons

## Buster shots

- `choose_shot` uses 00 for no charge, 06 for no charge while dashing with no other dash shot alive, 01, 03 and 1D for charged shots. 1D is the arm armour's second shot.
- Charged shots stay on the gun while they grow, then fly at 6 (01) or 8 (03).
- `$33` and `$35` hold the hit point, used by the hit and deflect animations.

## Crystal Hunter, Bubble Splash, Silk Shot, Sonic Slicer, Strike Chain, radar scan

- Crystal Hunter: the shot's `$38` is the caught enemy, whose state becomes 6. The block falls, bounces, can be stood on and shatters when the player runs into it at speed 3 or more. `$3A` is a life timer, only set when `$1F72` is not zero. `$1F45` counts blocks.
- Crystal Hunter does not hold enemy type `$35` (Overdrive Ostrich).
- Bubble Splash: up to seven bubbles, one bit each in `$1F64`. They rise faster in tile `$0D`.
- Bubble Splash charged: one controller adds bubbles that follow a list of moves at `$39`. Each costs `$20` energy. The controller pushes the player up 3 pixels when jumping in tile `$0D`.
- Silk Shot: the kind comes from `wram_section_data+3` at the time of firing. Kinds 0 to 4 are balls of local material; kind 3 glides like a leaf. Kinds 5 and 6 give the energy back uncharged.
- Silk Shot charged: eight pieces gather while the button is held and are thrown when it is let go. With kinds 5 and 6 they gather into the player and drop health (5) or weapon energy (6).
- Sonic Slicer: 2 blades, 3 floor or ceiling hits each. Each blade records 32 positions at `$7F:B800` plus `$80` per slot; `$39` is the buffer, `$3D` the place in it, `$38` the bit in `$1F64`.
- Sonic Slicer charged: five blades go up, then fall.
- Strike Chain: `$7F:B800` holds the chain height (`$FFFF` removes the links), `$B802` on the x of nine links. `$3D` is the item it holds, `$37` the reach timer, `$38` the facing at the start.
- Strike Chain pulls the player to a wall, except wall tiles `$39` and `$3A`, or brings an item by setting the item's `OBJ_WEAKNESS`.
- `check_item_can_be_pulled` lets types 1, 2 and 4 through.
- Slow time (shot 10, enemy shot 0C): waves the screen with HDMA for `$B4` frames. The player's copy then sets `$1F32` to `$80` and `$1F33` to 1, which skips every other game frame until `$F0` frames have run, about `$1E0` real frames.
- Radar scan: looks for effect `$3B`, flies to it with the Cx4 angle maths and beeps on it.
- Giga crush hit: a screen-size box for `$78` frames, on every other frame.

## Spin Wheel (shots 0A and 13)

0A: `$37` speed (its high byte `$38` is also the strength left, and it breaks when negative), `$39` last strength, `$3A/$3B` saved sub-state and step, `$3C` hit delay, `$3D` timer, `$3E` slot of the spark effect (shot effect 07). It falls, spins for 30 frames, rolls, halves its speed on a bounce, and grinds or climbs a wall.
13: `$38` counts the pieces, `$39/$3A` saved sub-state and step. Param 0 is the core, 1 to 8 the pieces.

## Magnet Mine (shot $0D)

Flies at $0200 (`$08:E6C4` is called each frame), sticks when it meets terrain or another player shot, opens, waits 60 frames (`$37`), then explodes. The explosion puts every player shot it overlaps into state 8. `$38` bit 6 = already taken off the shot count, `$3A` = explosion sub state. `$1F45` is raised while it lives.

## Charged Magnet Mine (shot 16)

Code: `update_charged_magnet_mine` (`$08:E57F`). Flies at $0080, steered up and down with the pad. It eats enemy shots: 16 of them make it bigger, 32 bigger still (`$37` counts). With the body armour each one eaten also adds to the giga crush energy. It pulls enemy shots whose `$28` is not zero towards itself, 5 pixels across and 3 down or up per frame (`pull_enemy_shots`).

## Speed Burner (shots $0E, $23, effect $06)

Flies at $0500. Every fourth frame, if the ground is just below, it drops a flame (param 1) that falls, slides at $0200 for up to 60 frames and dies out. In water it becomes type $23, which does not burn and carries two effects that circle it from a table at `$06:B5A7`.

## Charged Speed Burner (shot $17)

Sits on the player while the player sub state is $5C or $5E. Drawn every frame, with a palette per frame. It can hit on every other frame. In water it is hidden, the player stops being invulnerable, and puffs appear.
