# The Cx4 program

The Cx4 is a maths chip in the cartridge. Its program is in the ROM at `$02:8000`: 15 pages of 256 words, `$1E00` bytes. The unused end of each page is `$FF`.

## How it becomes source

`tools/cx4_decode.py` holds the instruction set. `tools/cx4_trace.py` follows the program from the entries in `cx4_programs` in `config/hints.yaml`. `tools/emit_cx4.py` writes one asar macro per instruction; the macros are in the generated `asm/cx4.asm`. Jump and page operands are labels. On the 65816 side the program address is a label; the start words are plain numbers.

## Reading it

- `A` is the working register. `r0` to `r15` are general. All are 24 bits.
- `%cx_add(8, !cx_r1)` shifts `A` left by 8 first, then adds. `%cx_load_imm($02)` then `%cx_add_imm(8, $80)` makes `$0280`.
- `sub` is `A` minus the value. `sub_from` is the value minus `A`.
- `%cx_jump` stays in the page. `%cx_jump_far` goes to the page in the page register, set by `%cx_page` or `%cx_load_page_imm`.
- `%cx_table` reads the chip's own table at index `A`: `$000` 1/x, `$100` square root, `$200` sine, `$280` arcsine, `$300` tangent, `$380` cosine.
- `%cx_wait` waits for a ROM byte. `%cx_nop` after `%cx_mul` waits for the product.

## Registers seen by the game

| Address | Use |
| --- | --- |
| `$6000-$6BFF` | Cx4 RAM |
| `$7F40-$7F42`, `$7F43-$7F44`, `$7F45-$7F47` | DMA source, length and target. Writing `$7F47` starts it |
| `$7F48` | Load the page in `$7F4D` into cache 0 or 1 |
| `$7F49-$7F4B` | Program address |
| `$7F4C` | Cache lock bits |
| `$7F4D-$7F4E` | Page to run |
| `$7F4F` | Start at this word of the page |
| `$7F5E` | Bit 6 is set while the chip is busy |
| `$7F80-$7FAF` | `r0` to `r15`, 3 bytes each |

The game starts jobs through a table of seven jumps at `$00:CCF2`, copied to `$7E:2680`. `A` is the page, `X` the cache, `Y` the word:

| Jump | Loads the page | Starts it | Waits for the end | Interrupts off |
| --- | --- | --- | --- | --- |
| `$7E:2680` | yes | yes | yes | yes |
| `$7E:2683` | no | yes | yes | yes |
| `$7E:2686` | yes | no | yes | yes |
| `$7E:2689` | starts a DMA instead | | yes | yes |
| `$7E:268C` | no | word `A` of the page set before | yes | yes |
| `$7E:268F` | yes | no | yes | no |
| `$7E:2692` | no | yes | yes | no |

"Interrupts off" keeps joypad reading on. Page 2 is kept in cache 0 during play, so its maths can start without a load.

## Angles

An angle is 9 bits: 512 steps make a circle. The wireframe and 3D routines take 8-bit angles, 256 to a circle.

## Maths: page 2

`tests/test_cx4_program.py` checks these against real maths.

| Word | Routine | In | Out |
| --- | --- | --- | --- |
| `$05` | `cx4_divide` | `r0`, `r1`, signed | `r0` = r0 / r1 |
| `$0D` | `cx4_set_length` | `r0`, `r1` = vector, `r2` = length | `r3`, `r4` = the same direction with that length |
| `$10` | `cx4_polar` | `r0` = angle, `r1` = signed 16-bit radius | `r2` = x, `r3` = y |
| `$13` | `cx4_polar_fine` | `r0` = angle, `r1` = radius | `r2`, `r3` with 8 fraction bits |
| `$15` | `cx4_distance` | `r0`, `r1`, signed 16 bits | `r0` = length |
| `$1F` | `cx4_angle` | `r0`, `r1` = vector | `r2` = angle |
| `$22` | `cx4_light_beam` | see below | |
| `$25` | `cx4_multiply` | `r0`, `r1`, signed | `r0` low, `r1` high 24 bits |
| `$2D` | `cx4_rotate_point` | see below | |

Nothing calls `cx4_sqrt` (12 fraction bits), `cx4_sqrt_small`, `cx4_sine` and `cx4_cosine` at words `$00`, `$03`, `$07` and `$0A`. Other pages use the routines behind them.

## Sprites: `cx4_build_sprites`, page 0

`$00:D2A6` runs it every frame. It turns the list of metasprites into the sprite table. The table is built in Cx4 RAM at `$6000`, with the high bits from `$6200`.

Header at `$6620`: count (1 byte), camera x and y (2 each), the high-bits byte in progress, sprites used so far, the address of the next sprite (2), the low byte of the high-bits address.

Each entry at `$6220` is 16 bytes: x (2), y (2), attributes, first tile, flips, address of the metasprite (3).

A metasprite in ROM is a count, then 4 bytes per sprite: attributes, x, y, tile. Bit 5 of the attributes means a 16 by 16 sprite. Sprites fully above or below the screen are skipped. The routine stops at 128 sprites, and moves unused ones to line `$F0`.

## Turning and scaling

| Page | Routine | Work |
| --- | --- | --- |
| 3 | `cx4_rotate_scale_sprite` | Turns and scales a picture. `r0` angle, `r1`, `r2` centre, `r3`, `r4` width and height, `r5`, `r6` scale, `r7` first row and row count |
| 7 | `cx4_rotate_sprite` | The same without scaling, into a picture 64 pixels wide |
| B | `cx4_scale_sprite` | Scales only. `r0`, `r1` centre, `r2`, `r5` scale (8 fraction bits), `r3`, `r4` width and height |
| 1 | `cx4_scale_tiles` | Scales a 48 by 48 picture made of tiles, 24 rows per run. Nothing calls it |

Pages 3, 7 and B read packed 4-bit pixels from `$6600` and write 4-bit tiles from `$6000`. Pages 3 and 7 work out where each target pixel comes from. A scale of `$1000` is full size on page 3, and a larger number gives a smaller picture.

Page B goes from source to target. It shifts each pixel into its tile row in turn instead of placing it by column, so any scale other than 1 mixes columns inside a tile. Magna Centipede uses it at `$04:B782`.

## The light beam: `cx4_light_beam`, page 4

Fills two tables with the left (`$6800`) and right (`$6900`) window edge of 224 lines. The beam starts at `r2`, `r3` and is `r6` wide (8 fraction bits). `r0`, `r1` are the camera. `r4` and `r5` are the angles of the two sides. Lines with no beam get left `$FF` and right 0. Called from `$03:963A` and `$29:8EEF`; the logs reach the first in stage 3.

## Lines in 3D

Two separate routines do this.

`cx4_rotate_points` (pages 5 and 6) runs in the attract mode from `$07:80E0`. It turns `r0` points of 16 bytes at `$6000` around three axes and puts them on screen, centred on `$80`, `$50`. The angles are the low bytes of `r1` to `r3`. The rest of `r3` is the depth of the turning centre, and `r4` the distance to the eye. `cx4_build_lines` then reads pairs of point numbers at `$6B02` (count at `$6B00`) and writes 8 bytes per line at `$6600`: steps, x step, y step. The 65816 draws the lines.

`cx4_draw_wireframe` (pages 8 and A) draws a whole model. `$08:E48E` calls it for each entry in the list at `$1E28`, whose size is `$1F69`. The first call uses `cx4_clear_and_draw_wireframe`, which clears the picture first.

- `r0` is the ROM address of the lines and `$6295` their count.
- `r2` holds three 8-bit angles, `r5` the scale, `r12` the depth of the point the model turns around.
- The picture is 96 by 96 pixels in 2-bit tiles at `$6300`.
- A line is 5 bytes: start and end point (2 each), then the colour. A start point of `$FFFF` carries on from the last line's end.
- Points are in bank `$28`, six bytes each: x, y, z. Point addresses and coordinates have the high byte first.

`cx4_rotate_point` (page D) does the same turn for one point: `r0`, `r1`, `r2` in, angles in `r3`, depth of the turning centre in `r4`, scale in `r5`. `r0` and `r1` come back as the place on screen.

## The surface: `cx4_draw_surface`, page C

Keeps the last 128 heights in a ring at `$6B00` and draws them as 128 columns, 2 pixels each: clear above, the pattern at `$6A00` for 8 lines, then solid. `$01:E31D` sets it up and `$05:8732` adds two heights each time it runs. `$00:D2EC` draws it when `$1F6C` is set. It is the moving pool surface of the Wheel Gator fight in stage `$0C`, checkpoint 9.

## Self-test: page E

`cx4_test_constants`, `cx4_test_sum_table` run at power-on (`$13:F9FD`, `$13:FA2D`), each compared with stored answers. The rest of the page (`cx4_test_return_0` to `_15`, `cx4_test_sum_ram`, `cx4_test_square`) runs only in the longer test shown when B on pad 2 is held at power-on.
