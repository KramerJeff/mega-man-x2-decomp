# Porting guide

How to write a routine in C. `c_port.md` explains how it is checked.

1. Read the file in `asm/`, and the note for it (`source_map.md` says which).
2. Write `port/src/<same path>.c`. Start with `#include "helpers.h"`.
3. Each routine that others call is `ROUTINE(name) { ... }`. Everything else is `static`. `build/port/all/gen/routines.h` lists the routine names; a label that is not there is a helper you write as a `static` function.
4. Run `python -m tools.check_port port/src/<path>.c --jobs 2`. Add more files to check them together.

## Reading and writing

| Use | For |
| --- | --- |
| `obj8(g, OBJ_X)`, `set_obj8` | direct page, at `g->dp` |
| `ram8(g, WRAM_NAME)`, `set_ram8` | fixed work RAM. `$7E:xxxx` is `0x0xxxx`, `$7F:xxxx` is `0x1xxxx` |
| `rom8(g, LABEL + i)` | tables in ROM, full address |
| `mem8(g, address)` | a pointer that may lead anywhere |
| `reg_read8`, `reg_write8` | hardware registers and the Cx4 (`$6000-$7FFF`), in the original's order |

The `16` forms move words, and `24` forms read pointers. Every name of the disassembly is there in capitals: RAM, fields and data labels. Never write an address that has a name.

## Registers

- `g->a`, `g->x`, `g->y` and the flags `g->c`, `g->z`, `g->n`, `g->v` carry arguments and results between routines. Inside a routine use C variables.
- Before a call set only what that routine reads. After a call read only what the original reads.
- Give back what the check asks for ("A is 0C00 not 0001"), by setting it where the original gets that value.
- An 8-bit load keeps the high byte of A: use `set_a8`.
- `helpers.h` has short forms such as `start_anim(g, 3u)` and `play_sound_here(g, 0x43u)`.
- With 8-bit index registers X and Y wrap at 256: keep the `(uint8_t)`.

## Style

- Write what the code does, not what the instructions do: `switch` for a jump table, `for` for a loop, one helper for code that repeats.
- No comments, no `goto`, no inline assembly, no variables named after registers.
- Name each constant that has a meaning. Use named fields; when one object uses a spare byte its own way, give it a `#define` at the top of the file.
- Leave out writes to `$0000-$001F` unless a routine called next reads them.
- A jump table entry the game cannot reach is left out of the `switch`, with `default: break;`.
- A routine the hints call unused is ported like the rest.
