# Data formats

Addresses are for the USA ROM. "Pointer" is 2 bytes in the bank named, "long" is 3 bytes. Each format is a `pointer_tables` form in `tools/pointer_tables.py`, so its pointers are labels in `asm/`.

## Stage layouts, screens and blocks

`$00:B83A` builds a stage from its number `$1FAD`. Each table has 37 longs, 3 bytes apart. Stages 0 to 12 have their own data. Entries 13 to 26 reuse it, 27 to 34 point at `$FF` filler, and 35 and 36 have a front layout with a height of 0.

| Front | Back | Holds |
| --- | --- | --- |
| `$06:8888` | `$06:8AB3` | layout |
| `$06:88F7` | `$06:8B22` | screens: 8 x 8 words, each the number of a 32 x 32 pixel block |
| `$06:8966` | `$06:8B91` | 32 x 32 blocks: 4 words, each the number of a 16 x 16 block |
| `$06:89D5` | `$06:8C00` | 16 x 16 blocks: 4 tilemap words |
| `$06:8A44` | | one collision byte per 16 x 16 block |

A layout starts with its width, height and number of screens. Runs follow until `$FF`: a count, then a screen number. With bit 7 of the count clear, the number goes up by one for each cell. With it set, the number repeats. `tools/unpack.py` reads both layouts of stages 0 to 12, and each fills its rectangle exactly.

In RAM the front layout is at `$7E:E800` and the back at `$7E:EC00`, 32 cells per row. The screens become 16 x 16 block numbers at `$7E:2800` and `$7E:A600`, `$200` bytes per screen.

## Packed graphics

The list at `$06:FA01` has 165 entries of 5 bytes: a long and the unpacked size. The task at `$00:B25E` unpacks to bank `$7F`.

A flag byte covers the next 8 items, high bit first.

- 0: one plain byte.
- 1: two bytes, `lllllldd dddddddd`. Copy `l` bytes from `d` bytes back in the output.

A stream may run from the end of one bank into the start of the next. All 165 entries unpack to their exact size.

## Tile loads and tile sets

- Tile loads, `$06:9664`: a pointer per load. Records are a size, a VRAM word address and a long. An odd size ends the list.
- Tile sets, bank `$05`: an object holds the base in its `$31`. The base is a list of offsets from itself. Records are the size divided by 16, a long and a VRAM word address, whose bit 15 marks the last record.

## Palettes

- `$06:817A`: a pointer per list. Records are a colour count, a pointer to colours in bank `$05` and the first colour to set.
- `$05:8000`: palette scripts. The first colour and the count, then frames of a delay and a pointer. A delay of 0 is followed by a signed offset to loop to.

## Sprites and animation

- `$0D:8000`: a long per sprite set. Each set is a list of longs, one per metasprite, in banks `$0D` to `$11`.
- `$2F:A000`: a long per animation set. Each set is a list of offsets from itself to scripts of 3-byte frames.
- Hitboxes are in bank `$06`. An object holds the pointer in its `$20`.

## Wireframes

`$28:E000`: a pointer and a line count per model. A line is 5 bytes: two vertex addresses with the high byte first, and a colour. The Cx4 reads them.

## Sound streams

`$09:8000`: 3-byte distances from the start of bank `$09`, with 32 KB per bank. Streams run across banks `$09` to `$0C`.

## Moving the data

`python -m tools.play_shifted` adds a byte to every bank that has room, assembles, and replays every movie. A stream crosses into bank `$27` from the one before, so `config/shift_points.txt` puts that bank's extra byte after it. The same file marks bank `$0C` as full: its last 32 bytes look free, but they are the end of a stage select portrait. Banks `$09` to `$0B`, `$1A` to `$26`, `$2A` and `$2D` are full.

`config/logged_pointers.txt` holds the pointers seen in play. The emulator remembers which ROM byte each register and RAM byte came from, and logs it when the value is used as an address.

Some code writes a pointer one byte at a time, and two routines change only its low byte: `installer_fly_to_spot` and `scriver_drill_begin`. The high byte stays from an earlier 16-bit load, so the two hitboxes must stay on the same page (`$BBxx` and `$C1xx`) when data moves.

New logs can rename a label that has no name in `rom.txt`, because it is named after its first reader. The C uses these names, so compare the address of every label in `port/` before and after a merge. A name can move to another address and still compile.
