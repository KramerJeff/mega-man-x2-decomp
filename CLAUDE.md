# Mega Man X2 decompilation

## Goal
Turn Mega Man X2 (USA) (sha1 637079014421563283cded6aeaa0604597b2e33c) into a byte-matching, named, documented asar disassembly, then a behavioural C port.

The plan is `docs/ROADMAP.md`. Read it before starting a phase.

## Status
Phases 0, 1 and 3 to 9 are done: all 65816, Cx4 and sound driver code is source, every routine and data label has a name, the code is split into files by system, and `docs/systems/` has the notes, checked by a second reader. Phase 2 still lacks the comparison with the recomp's list. The whole game also runs in C (`docs/systems/c_port.md`) and matches the ROM on every frame of all 23 movies and on every step of the full playthrough, `movies/tas/5628m.txt`. `docs/OPEN_ISSUES.md` lists what is not settled.

## Environment
- Python: `C:\Users\jeffk\AppData\Local\Programs\Python\Python312\python.exe` (call by full path; `python` on PATH is a Store stub).
- asar 1.91: `tools/bin/asar.exe` (copy it from `../mega-man-x-decomp/tools/bin/`).
- Snes9x and Mesen2 are not installed on this PC (checked 2026-12-23). The emulator is our own: LakeSnes plus a Cx4 core in `host/`, built to `build/host/mmx2.dll` on first use.
- ROM: the `.sfc` in the repo root, or the path in env `MMX2_ROM`.
- X1 decomp, the source of the tools: `../mega-man-x-decomp`.
- X2 recomp, for reading only: https://github.com/mstan/MegaManX2Recomp

## Gate
Run `python -m pytest`, then `python tools/check_build.py`, which must print `MATCH 637079014421563283cded6aeaa0604597b2e33c`. A bad or unused hint fails it.

## Commands
- `python -m pytest -m "not real_rom"`: fast loop without the ROM. `-n 0` runs serially.
- `python tools/check_build.py [--no-emit]`: `--no-emit` assembles `asm/` as it is.
- `python -m tools.play movies/NAME.txt ...`: replays movies from power-on and logs what ran to `build/facts/`.
- `python -m tools.import_tas LOG movies/tas/NAME.txt`: makes a movie from a speedrun played in BizHawk (`docs/TAS.md`).
- `python -m tools.play_tas tas/NAME [--parts]`: replays it on the ROM, logs what ran and saves states. About 25 minutes; `--parts` replays between saved states in parallel.
- `python -m tools.logged LOG ...`: merges logs into `config/logged_code.txt`.
- `python -m tools.table_hints OUT LOG ...`: jump tables seen in logs, as hints.
- `python -m tools.logged_pointers LOG ...`: merges pointers seen in logs into `config/logged_pointers.txt`.
- `python -m tools.play_shifted [BANK|BANK:LABEL ...] [--each] [--movies FILE ...]`: adds a byte to every bank with room (or those named) and checks that the movies play the same. About 2 minutes. The full playthrough is not in the default list: add `--movies movies/tas/5628m.txt`, which takes about half an hour.
- `python -m tools.stages [N ...] [--kit] [--seconds S]`: explores stages by random play. Slow.
- `python -m tools.unused_code`: routines nothing reaches, as `unused_code` hints.
- `python -m tools.trace`: size of the trace, stops and conflicts.
- `python -m tools.validate_hints [--redundant]`: checks every hint; prints nothing when clean.
- `python -m tools.suggest [--bank $BB] [--limit N]`: likely code pointers and tables.
- `python -m tools.name_queue [--bank $BB] [--limit N]`: unnamed routines, most called first.
- `python -m tools.object_sheet [--spawns]`: pictures of every object type, from the movies and the spawn lists.
- `python -m tools.rename_symbols old=new [--dry-run]`: the only way to rename a symbol.
- `python -m tools.symbols export`: Mesen and bsnes label files in `build/`.
- `python -m tools.check_port [FILES ...]`: runs C routines beside the original ones, in movies and random states.
- `python -m tools.port_chip [FILES ...]`: the same for the Cx4 program. `python -m tools.port_sound`: the same for the sound driver.
- `python -m tools.play_port [--movies NAME ...]`: the whole game in C beside the ROM, compared every frame. About 10 minutes for the short movies and 35 for the full playthrough.
- `python -m tools.play_port --build`: makes `build/port/play/mmx2.exe`; run it with the ROM's path.
- `python -m tools.report`: regenerates `docs/COVERAGE.md`.
- `python -m tools.progress`: named and documented routine counts.

## Rules
- Target ROM: `Mega Man X2 (USA).sfc`, 1,572,864 bytes, sha1 `637079014421563283cded6aeaa0604597b2e33c`. LoROM with a Cx4 chip.
- The ROM, and any file holding bytes copied from it (`assets/`, generated `asm/`), is never committed.
- Every commit keeps the gate passing.
- Never work on `main`; one branch per feature. All git work is done by a Sonnet agent.
- Test-driven: every tool gets its failing test first.
- No code comments in source or tools. Explanations go in `docs/`.
- Recomp code is PolyForm Noncommercial. Read it and compare against it, never copy its code or data files into this repo.
- X1 hints, names and structs are not copied. X2 shares under 15% of its code bytes with X1. Port the tools, then find X2's facts from X2.
- A note in `docs/systems/` is written only after reading every state of the routine it describes.
- Names are `snake_case` for routines and RAM, `UPPER_SNAKE` for constants. Renames go through `tools.rename_symbols`.

## Layout
- `docs/ROADMAP.md`: the phases, exit conditions, ROM facts and X1 lessons.
- `docs/systems/`: hand-written notes per game system. `source_map.md` says which note covers which folder.
- `docs/OPEN_ISSUES.md`: what is not settled.
- `docs/TAS.md`: how speedruns are imported and replayed.
- `docs/COVERAGE.md`: generated by `tools.report`; never edit it by hand.
- `movies/`: input movies from power-on. `poke` and `hold` lines are cheats. `movies/tas/` holds full speedruns, played step by step; `movies/CREDITS.md` names their authors.
- `tools/bizhawk/`: the script that logs a speedrun in BizHawk.
- `host/`: the C emulator core that logs what the game does.
- `port/`: the game in C. `src/` mirrors `asm/`, `cx4/` and `sound/` are the two other programs, the rest checks or plays it. See `docs/systems/c_port.md`.
- `config/`: `hints.yaml`, `hints_generated.yaml` (logged jump tables), `logged_code.txt` and `logged_pointers.txt` (addresses and register states only), `shift_points.txt` (where `play_shifted` adds its byte), `structs.yaml` (object fields), `layout.yaml` (which routines go in which file).
- `symbols/`: `rom.txt` and `ram.txt`, one `name = $BB:AAAA ; 0xSIZE` per line.
- `tools/`, `tests/`: one test file per tool.
- Labels: a branch target inside a routine is `.loop_N` or `.skip_N`. Data without a name in `rom.txt` is named after its reader (`walk_hitbox`, `walk_data`) or its table (`messages_1A`). Name a root table and its children follow.
- `asm/`, `assets/`, `build/`: generated, ignored by git.
