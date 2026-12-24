# C port

The game rewritten in portable C11 under `port/`. Each routine is proved by running it beside the real one.

## Layout

| Path | What it is |
| --- | --- |
| `port/include/machine.h` | `Game`: work RAM, ROM, the registers a routine takes and gives back, and the hooks to the hardware |
| `port/include/game.h` | reading and writing RAM, object fields, ROM and hardware registers |
| `port/src/` | the game. One C file per file in `asm/`, at the same path |
| `port/host/shadow.c` | the checker |
| `tools/port.py` | finds the ported routines, writes the headers and builds the library |
| `tools/port_project.py` | what the disassembly knows about each routine |
| `tools/live_out.py` | which registers each routine hands back |
| `tools/check_port.py` | the command that runs the checks |
| `config/port.yaml` | calls that read a register nobody set |

`names.h`, `routines.h`, `registry.c` and `stubs.c` are made in `build/port/`. A routine that is not in C yet is a stub that runs the original, so C and original code mix freely.

## How a routine is checked

1. A movie plays in the emulator. When the game reaches the start of a ported routine, the whole console is saved.
2. The original routine runs until it returns. The result is kept.
3. The console is loaded back and the C routine runs.
4. These must match: all work RAM, video RAM, colours, sprites, the Cx4's memory, the DMA channels, the sound ports, the video and colour addresses and the direct page. So must every register and flag that some caller reads.
5. The console is loaded back and the game goes on, so a check never changes the game.

Three things are not compared:

- `$0000-$001F`. It is scratch. What one routine leaves there for the next is checked when the caller is in C.
- 128 bytes below the stack pointer.
- Registers that no caller reads. `live_out` finds the readers by following every caller.

## Random states

Movies do not reach every branch. After each check the RAM bytes the routine has just read are changed at random, up to 60 times a movie, and both versions run again. A routine no movie reaches is started in a state borrowed from another. If the original then runs outside the known code, the state is not possible and does not count.

`not reached` lists instructions that no run got to. The C for them was read, not proved.

## Rules

- No inline assembly.
- No code whose only purpose is to make the comparison pass.
- An original bug is kept only when the disassembly shows it, and is written up in `bugs.md`.
