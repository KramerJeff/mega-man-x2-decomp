# Roadmap

Goal: Mega Man X2 (USA) as named, documented 65816 source that rebuilds to a byte-identical ROM, then a C port that behaves the same frame by frame.

Done means all of these hold:

- `python tools/check_build.py` prints `MATCH 637079014421563283cded6aeaa0604597b2e33c`.
- Every routine has a real name and a note. No `code_BBAAAA` names are left.
- Every data label has a real name. Branch targets inside a routine are local labels.
- Every pointer is a label, so any bank can move by one byte and the game plays the same.
- The Cx4 program and the sound driver are source, not `db` bytes.
- The source is split into files by game system.
- The whole game runs in C and matches the ROM on every frame of a full playthrough (Phase 9).

## What we know about the ROM

Measured on 2026-12-23 from the ROM in the repo root.

| Fact | Value |
| --- | --- |
| File | `Mega Man X2 (USA).sfc`, 1,572,864 bytes, no copier header |
| sha1 | `637079014421563283cded6aeaa0604597b2e33c` |
| CRC32 | `947B0355` (the same dump the recomp uses) |
| Mapping | LoROM, header at `$00:7FC0`, 48 banks |
| Chip | Cx4 (chipset byte `$F3`, sub-type `$10` at `$00:7FBF`) |
| Save RAM | None. Passwords only. |
| Size byte | `$0B` (2 MB) on a 1.5 MB ROM, so the checksum counts the last 512 KB twice |
| Reset | `$00:8000` |
| NMI, IRQ | `$00:1FEF`, `$00:1FF3`. Both are in RAM. Every other vector is `$00:1FF7`. |

How X2 differs from X1:

| Difference | What it means for us |
| --- | --- |
| Interrupt handlers and a driver block run from RAM at `$7E:2000` and up. Reset copies them out of ROM. | The tracer needs a new hint for code that runs at a different address than it is stored at. asar builds it with `base`. |
| Cx4 chip. Its program is in the game ROM, in a different instruction set (Hitachi HG51B). | We need a small HG51B decoder and encoder. Any emulator we log from must run the Cx4. |
| Code is in banks `$00-$04`, `$07`, `$08`, and some in `$15`, `$29`, `$2A` (from the recomp's instruction list, which covers only 4.6% of the ROM). | Do not assume X1's bank map. |
| Under 15% of the bytes in any code bank match X1. | X1's hints, names and structs cannot be copied. They are a guide to what to look for. |
| Banks `$09`, `$2D`, `$2E` share 29%, 44% and 31% of their bytes with X1. | Likely the sound driver and shared samples or graphics. Not checked yet. |

## What the recomp gives us

Repo: https://github.com/mstan/MegaManX2Recomp (PolyForm Noncommercial).

Rule: read it and compare against it. Never copy its code or data files into this repo.

| Source in the recomp | Use |
| --- | --- |
| `docs/systems/cx4.md` | Cx4 register map at `$7F40-$7FAF`, how the program starts, the boot self-test |
| `README.md` | RAM interrupt handlers, the un-armed IRQ spin loop, when NMI is armed |
| `symbols/instruction_metadata.tsv` | 32,462 instruction starts with M/X flags. A local cross-check for our tracer. It comes from bogaa/dizProjects (kandowontu). |
| `recomp/tier2_coverage.json` | 805 call and jump sites inside the RAM code. A cross-check for Phase 3. |
| `docs/COVERAGE_2026-10-18.md` | Checkpoint variable `$1FB4`, loader at `$00:976C`, stage numbers `$01-$0C` |
| `docs/OAM_SURVEY.md`, `docs/WIDESCREEN.md` | Sprite, HUD and camera findings to check our names against |

It has no names: the upstream label file holds one label (`Emulation_RESET`).

## Lessons from the X1 decomp

Each row is something X1 found late. X2 does it from the start.

| X1 lesson | What X2 does |
| --- | --- |
| Static tracing left 22 data reads and 732 data-bank guesses open until `rom_facts` logged the real ROM, 10 days in. | Build the logging emulator and test movies in Phase 2, before deep tracing. |
| No full playthrough was ever recorded. The movies used pokes. | Record one full input movie, intro to ending, in Phase 2. Keep it as the main test. |
| 63 hints were workarounds for pushes and pulls not being paired. | Port the final tracer, with paired pushes, direct page and index tracking, in Phase 1. |
| 550 generated one-word tables were later replaced by `record_pointers`. | Use `record_pointers` and `offset_tables` from the first data wave. |
| 60 of 191 enemy notes were wrong because they were written from helpers only. | A note is written only after reading every state of the routine. |
| 49 enemies kept `enemy_type_NN` because graphics were never compared. | Render each object's sprites in Phase 7 and name from the picture and the official name list. |
| 7,700 of 12,068 labels kept generated names. | Data labels are named with their table. Branch labels become local labels. |
| 4 trace stops and 560 conflicts were explained but never modelled. | Zero stops and zero conflicts is an exit condition of Phase 3. |
| Relative-offset tables broke shifted builds until they were typed. | `shift_build --all` runs at the end of every data wave, not once at the end. |
| The suite got slow (110 s) before xdist was added. | xdist and the `real_rom` marker from the first test. |
| Unknown hint keys and unused hints hid mistakes. | Strict hint loading and `validate_hints` are part of the gate from Phase 1. |

## Phases

Times assume the X1 pace (phases 1 to 3 of X1 took 8 days). Total: about 15 to 19 working days.

Every phase ends with the gate passing: `python -m pytest`, then `python tools/check_build.py` printing `MATCH`.

### Phase 0: scaffold (done 2026-12-23)

- Git repo, `.gitignore` that keeps the ROM and generated files out, `CLAUDE.md`, `README.md`, this roadmap.

### Phase 1: foundation tools (done 2026-12-23)

Port the generic tools from `../mega-man-x-decomp`, one tool per commit, its test file first.

1. `rom` (X2 name, sha1, env `MMX2_ROM`, checksum with the mirrored tail), `opcodes`, `decode`.
2. `hints`, `validate_hints`, `trace`, `structs`, `hardware`.
3. `emit`, `emit_data`, `layout`, `symbols`, `rename_symbols`, `check_build`.
4. `suggest`, `name_queue`, `report`, `progress`.

Leave out everything X1-specific: the hint files, `shift_build`'s bank list, the X1 scheduler rules.

Also left for later: the sound parts of `emit` (Phase 6), the X1 forms in `offset_words` (Phase 5), the logged data banks (Phase 2) and the C port count in `progress` (Phase 9). A stack switch leaves the data bank unknown.

Exit: `check_build` prints `MATCH` from a trace of the reset vector alone, with the rest as `db`.

### Phase 2: ground truth from play (done 2026-12-29)

Result: LakeSnes has no Cx4, so `host/` adds our own core. 23 movies start at power-on. They cover every stage, the attract mode, options, right and wrong passwords, deaths, game over, stage clears and the ending with its credits. The stage and ending movies use pokes. The logs hold 52,046 instructions, and all but two are traced (`docs/systems/quirks.md`). The ending scene code never reads the Zero parts, so there is one ending scene, not two.

The full playthrough (2026-12-29) is `movies/tas/5628m.txt`, a tool-assisted speedrun by Akiteru: 130,959 steps from power-on to the last credits screen, with pad input only. `docs/TAS.md` tells how it was imported. With it the logs hold 80,747 instructions. The 28,701 new ones were all traced already.

The recomp's list (2026-12-29, their commit `f290845`) holds 32,462 instructions. Every one starts at the same address in our trace and has the same length. 1,893 of them never ran in our movies, so the list is a second source for those. The list is a third of our trace, so it says nothing about the other 72,878. Its register widths and data banks differ from ours at some addresses, because each side notes one state where the code can run in several. Where our movies ran such an instruction with a different state noted, the logs show their state too. The other 18 cases were read by eye: 17 can be reached with either width or do not use it, and one is a block move, which changes the data bank while it runs.

1. Pick the logging emulator. First choice is the LakeSnes core X1 used, if it runs the Cx4. If not, drive Mesen2 by Lua script.
2. Record input movies: one full playthrough, plus short ones per stage, password screen, deaths and both endings.
3. Port `rom_facts`, `import_cdl`, `import_db_trace`. Log which bytes run as code, with M/X, data bank and direct page.
4. Compare the logged instruction starts with the recomp's list. Explain every difference.

Exit: a committed facts file (addresses only, no ROM bytes) and a movie set that reaches every stage.

### Phase 3: full code coverage (done 2026-12-23)

1. New hint `ram_code` (ROM start, RAM base, length). Trace the block at `$7E:2000` and the vectors that point into it.
2. Boot, NMI, IRQ, the main loop and whatever X2 uses to dispatch tasks. Write `docs/systems/boot_and_interrupts.md`.
3. Jump tables and code pointers, wave by wave: engine, player, objects, enemies, bosses, menus.
4. Every jump, call and code pointer is a label.

Exit: every logged instruction is traced. Raw jumps 0, raw table words 0, stops 0, conflicts 0.

### Phase 4: Cx4 (done 2026-12-23)

Result: all 3,051 instructions are asar macros, one per Cx4 instruction, and no word is raw. Notes are in `docs/systems/cx4.md`.

1. Find the Cx4 program in the ROM from the entry addresses the game writes to `$7F49-$7F4F`.
2. Write `tools/cx4_decode.py` and an encoder, test-first, against the HG51B instruction set.
3. Emit the program as source that assembles back to the same bytes.
4. Name each Cx4 routine by what the game uses it for (wireframes, sprite scaling, maths). Write `docs/systems/cx4.md`.

Exit: no Cx4 program byte is `db`.

### Phase 5: typed data and relocation (done 2026-12-29)

Result: raw data refs 0. With an extra byte in every bank that has room, all 23 movies draw the same as on the original. So does the full playthrough (Phase 2). It found two pointers the short movies never used, and reading the code for more of the same kind found 26 others. The emulator logs which ROM bytes each address came from, and those pointers are labels. Notes are in `docs/systems/data_formats.md`.

1. Data bank tracking, data labels, `data_tables`, `record_pointers`, `offset_tables`.
2. Stage data: layouts, screens, chunks, blocks, collision.
3. Graphics: find the compression format (check against X1's `gfx_decompress`), stream headers, tile banks, DMA records.
4. Sprites: metasprites, animation tables, palettes, hitboxes.
5. Port `shift_build` and `play_shifted`. Run `shift_build --all` after each wave.

Exit: raw data refs 0. One ROM with an extra byte in every bank that has room plays the full movie the same as the original.

### Phase 6: sound (done 2026-12-23)

Result: the driver is a later version of X1's (2,559 of 2,783 bytes are the same) and is source. Uploads are read from the ROM's own table, and no sound pointer is raw. Notes are in `docs/systems/sound.md`.

1. Find the upload routine and table. Compare bank `$09` with X1's driver.
2. Port `spc_decode`, `spc_trace`, `emit_spc`, `spc_track`. The driver becomes source.
3. Type samples, tracks and sound effects.

Exit: the driver is matching source and every track pointer is a label.

### Phase 7: names, structs, file layout, notes (2 to 3 days)

1. RAM map and object structs first, from the logs: player, object slots, camera, stage state.
2. Name wave by wave with `name_queue`: engine, player, weapons, objects, enemies, bosses, menus, story scenes.
3. Each wave also moves its code into files with `config/layout.yaml` and writes its note in `docs/systems/`.
4. Render every object's sprites. Name enemies, bosses and items from the picture and the official names.
5. Name data labels with their tables. Turn branch labels into local labels.

Exit: named routines 100%, named data labels 100%, one note per system.

### Phase 8: audit (1 day)

1. Check every note against its code again, by a reviewer that did not write it.
2. Run the full movie on the all-bank shifted ROM one last time.
3. Regenerate `docs/COVERAGE.md` and the README status table. Close or log every open issue.

Exit: every "Done" line at the top of this file holds, except the C port line.

### Phase 9: behavioural C port (done 2026-12-29)

Result: every entry point, the Cx4 program and the sound driver are in C. The game matches the ROM on all 143,058 frames of the 23 movies. It also matches on all 130,959 steps of the full playthrough (Phase 2), which found one mistake in the C, in the Overdrive Ostrich fight. Routines that still differ in made-up states are in `docs/OPEN_ISSUES.md`.

A C port cannot match bytes. It is proved by playing in step with the ROM.

1. Harness: `port/`, a headless emulator core that runs the Cx4, and a routine harness. Each routine runs in the ROM and in C; all work RAM, registers and flags must match.
2. Bus layer for hardware registers, the Cx4 registers at `$7F40-$7FAF`, and the code that the original runs from RAM.
3. Port in the Phase 7 order: shared helpers, player, weapons, objects, enemies, bosses, menus, story scenes, the main loop and boot.
4. The Cx4 program in C, checked against the chip core routine by routine.
5. The sound driver in C, checked tick by tick.
6. Whole game: `mmx2.exe` plays the game in C, and `--verify` compares it with the ROM after every frame over the full playthrough movie.

Rules:

- No inline assembly.
- No code whose only purpose is to make the RAM comparison pass.
- Keep an original-game bug only when the disassembly shows it, and write it up in `docs/systems/bugs.md`.

Exit: every routine is in C, and the full playthrough movie from Phase 2 matches the ROM on every frame.

## Open questions

- Is the X2 sound driver the X1 driver? Yes, a later version of it (`docs/systems/sound.md`).

