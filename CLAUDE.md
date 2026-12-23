# Mega Man X2 decompilation

## Goal
Turn Mega Man X2 (USA) (sha1 637079014421563283cded6aeaa0604597b2e33c) into a byte-matching, named, documented asar disassembly, then a behavioural C port.

The plan is `docs/ROADMAP.md`. Read it before starting a phase.

## Status
Phase 0 (scaffold) is done. No tools exist yet. Phase 1 adds them and the gate.

## Environment
- Python: `C:\Users\jeffk\AppData\Local\Programs\Python\Python312\python.exe` (call by full path; `python` on PATH is a Store stub).
- asar 1.91: `tools/bin/asar.exe` (copy it from `../mega-man-x-decomp/tools/bin/`).
- Snes9x: `C:\Program Files\Snes9x`
- Mesen2: `C:\Tools\Mesen2`
- ROM: the `.sfc` in the repo root, or the path in env `MMX2_ROM`.
- X1 decomp, the source of the tools: `../mega-man-x-decomp`.
- X2 recomp, for reading only: https://github.com/mstan/MegaManX2Recomp

## Gate
From Phase 1 on: run `python -m pytest`, then `python tools/check_build.py`, which must print `MATCH 637079014421563283cded6aeaa0604597b2e33c`.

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
- Names are `snake_case` for routines and RAM, `UPPER_SNAKE` for constants. Renames go through `tools.rename_symbols` once it exists.

## Layout
- `docs/ROADMAP.md`: the phases, exit conditions, ROM facts and X1 lessons.
- `docs/systems/`: hand-written notes per game system (from Phase 3).
- `config/`, `symbols/`, `tools/`, `tests/`: added in Phase 1, same shape as the X1 repo.
- `asm/`, `assets/`, `build/`: generated, ignored by git.
