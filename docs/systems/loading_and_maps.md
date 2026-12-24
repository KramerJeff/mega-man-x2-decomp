# Loading, palettes and map drawing

## Loading

- `load_graphics_set`: Y is twice the set number. The list at `$06:F831` names packed files and where their parts go in VRAM. It unpacks each through task 6 and queues the uploads. It waits, so it must run inside a task.
- `start_load_graphics_set` does the same as task 1. Only its own long form calls it, and nothing calls that.
- `start_load_section_sprites` (task 1) loads the enemy graphics and palettes of the section in `$1F18` from `$2A:B2D4`. `start_load_section_tiles` (task 2) loads background tiles for `$1F19` from `$06:9D6A`. `load_section_palettes` uses `$1F1A` and `$06:9DD1`.
- `start_unpack_fill` is a second, unused unpacker: a flag byte and a fill byte cover 8 items; a set bit reads a byte, a clear bit writes the fill byte.

## Map drawing

- `select_front_layer` and `select_back_layer` fill `$1FDE` to `$1FEE`: VRAM base, position, last position, block list, 16 x 16 block data, layout.
- `draw_front_edges` and `draw_back_edges` draw a new row or column when the position passes an 8 pixel line. `redraw_front_block` updates one 16 x 16 block at the point `$00`, `$02` if it is near the screen.

## Palettes and helpers

- `load_palette_set` (Y = set number times 2) and `load_palette_set_at` (X = colours to add to each target) read a list at `$06:817A`: colour count, source address in bank 5, first colour; a count of 0 ends it.
- `write_ram_list` copies bytes to fixed RAM addresses from a list at `$06:A423`: run count, run length, address, bytes. The camera start uses it to set up each section.
- `move_shot_to_muzzle` puts a shot at the player's gun. The table is `$06:B5F6`, indexed by the shot's `$3C`.
- `spawn_debris`: Y is the debris kind. Table `$06:EB38`: sprite set number for tiles, sprite set, animation, layer.
- `spawn_map_part_writer` makes a small object that draws a map part (`$2A:A811`) on its next run.
- Line objects (action, section)  compare player x or y with their own; the field offset is in a table.

## Changing blocks in play and other helpers

- `change_blocks_at` ($2A:A811): A is a patch number for the stage, `$002C`/`$002E` the origin in pixels. `change_blocks` ($2A:A800) uses origin 0. Patch lists start at `$04:DE24`, one per stage. A patch writes 16-pixel blocks to `wram_block_map`, and the ones near the screen are also sent to VRAM through the long queue. Bit 0 of a patch's first byte picks the layer: set is front, clear is back. Each run holds a length with a direction bit (across or down), X, Y and an offset to the block numbers.
- `spawn_debris_tinted` ($2A:D034): makes effect 37 at the object. Y is the piece number (bit 7 is added), `$0000` is added to its attributes.
- `zero_step_anim` ($29:C7A7) is only `jsl step_anim : rts`. The other callers are in the Zero code.
- `find_touching_shot` ($2A:D001): the first player shot over the hitbox. Returns A = 1 with its type in `wram_hit_shot_type`, or 0. No damage.
- `check_in_range` ($2A:CD59): carry clear when the object is within `$0000` by `$0002` of the point `$0004`,`$0006`.
- `move_by_angle` ($2A:D9E3, long at $2A:D9DF): Cx4 polar call with the angle in `$7F80` and speed in `$7F83`, then moves the object.
- `limit_x_speed` ($2A:E5E4): clamps a rightward speed to A. With a positive A a leftward speed is never clamped, so Sigma's dash is limited only to the right. After a clamp it clears the low byte of the speed.
- `move_slow_down_x` ($29:B754) / `move_speed_up_x` ($29:B75A): X acceleration against or with the direction of travel.

## Camera zone (small object 0)

The stage and param pick a record: right, left, bottom, top, then a list of numbers ending in 0. While the player is inside, each number picks a pair (address, value) at `$02:FAE4` that is written, so a zone can set any camera limit. The object goes when the box is more than 64 pixels off the left, right or top of the screen, or 96 below it.

## Water surface (effect $20)

Keeps its level in `OBJ_ANIM_STEP`: `$1F40` when set, else by player x from a table at `$06:EAD9` when player y is `$0400` or more; stage `$0A` always uses `$02E2`. Scrolls layer 3 to it unless a message is up. In stage $0A a message removes it.
