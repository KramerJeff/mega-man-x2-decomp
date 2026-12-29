# Mega Man X2 decompilation

Mega Man X2 (SNES, USA) as readable, named, documented 65816 source that rebuilds to a byte-identical ROM, plus a C port that behaves the same frame by frame.

You need your own legally obtained ROM. This repo contains no game code or data.

- The plan: [`docs/ROADMAP.md`](docs/ROADMAP.md).
- Rules and environment: `CLAUDE.md`.

## Status

All 9 phases done (2026-12-29). The whole game runs in C and matches the ROM on every frame of all 23 test movies and on every step of a full playthrough, power-on to credits ([`docs/TAS.md`](docs/TAS.md)) ([`docs/systems/c_port.md`](docs/systems/c_port.md)). All 6,216 routines and all data labels have names, the code is split into 365 files by system, and `docs/systems/` describes them; a second reader checked the notes against the code. [`docs/OPEN_ISSUES.md`](docs/OPEN_ISSUES.md) lists what is not settled. All of the game's 65816 code is traced from the vectors and checked against logs of the real game. The Cx4 chip's program is source too. Pointers in the data are labels, so data can move: with a byte added to every bank that has room, all 23 test movies and the full playthrough play the same. The sound driver is source, and every pointer in the songs and effects is a label. The ROM rebuilds byte for byte. Every instruction in the recomp's list is in the disassembly at the same address and length.

## Setup

1. Install Python 3.12.
2. Put `Mega Man X2 (USA).sfc` (sha1 `637079014421563283cded6aeaa0604597b2e33c`) in the repo root, or set env `MMX2_ROM` to its path.
3. Download asar 1.91 from https://github.com/RPGHacker/asar/releases and put `asar.exe` in `tools/bin/`.
4. Install LLVM (for `clang`) and Visual Studio's C++ tools. Put the source of LakeSnes (https://github.com/elzo-d/LakeSnes, commit `9db90b86e46a377609305e298dd92d71cd1d4c8a`) in `build/lakesnes_src/`.
5. Run `pip install -r requirements.txt`.
6. Run `python -m pytest`, then `python tools/check_build.py`. The last line must be `MATCH 637079014421563283cded6aeaa0604597b2e33c`.
