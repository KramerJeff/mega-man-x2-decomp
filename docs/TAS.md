# Replaying a tool-assisted speedrun

A TAS file holds only button presses, and they only work if the same frames lag. Our emulator does not lag like the one the TAS was made in, so the movie also stores the timing.

## Which runs work

The run must be made in an emulator that runs the real Cx4 program, such as BizHawk with the BSNES core. Snes9x 1.43 works out the Cx4's answers with its own formulas, and `cx4_angle` differs. For the Sea Canthller's light at x -4, y 42 the chip gives `$8B` and Snes9x `$88`. The light then finds the player on another frame, one more random number is drawn, and the rest of the run goes wrong. The Snes9x runs 809M and 1392M went out of step at steps 31,473 (this fight) and before 35,173.

## Import a BizHawk run

1. Unpack BizHawk 2.9.1. Put the Cx4's table in `Firmware/SNES_cx4.rom`: 3,072 bytes, sha1 `a002f4efba42775a31185d443f3ed1790b0e949a`. It is the table `build_data_rom` in `host/cx4.c` makes, 3 bytes a word, low byte first.
2. Set `TAS_LOG` to the log's path and `TAS_LAST_FRAME` to a frame after the last credits screen.
3. Run `EmuHawk.exe --lua=tools/bizhawk/tas_log.lua --movie=RUN.bk2 ROM` with full paths. It closes itself at the last frame.
4. `python -m tools.import_tas LOG movies/tas/NAME.txt`.
5. Add the authors to `movies/CREDITS.md`.

## Replay it

- `python -m tools.play_port --movies tas/NAME`: the C game beside the ROM, compared at every step.
- `python -m tools.play_tas tas/NAME`: the ROM alone. Logs the code it runs to `build/facts/` and saves a state every 5,000 steps in `build/states/`.
- `python -m tools.play_tas tas/NAME --parts`: plays the parts between the saved states at the same time. Each part must end on exactly the next saved state. Needs one whole run first.

## Lines in a movie

| Line | Meaning |
| --- | --- |
| `steps` | Play one game step at a time; game logic takes no chip time |
| `wait N`, `press NAMES N` | N steps with these buttons |
| `lag NAMES N` | The interrupt found the game still busy |
| `drop NAMES N` | The interrupt ran but the game did not get a step |
| `cut N` | The background task stops at its Nth late check in the next step |
| `expect ADDR VAL` | RAM must hold this value, or the replay stops |
| `poke`, `hold`, `release` | Write RAM. Never used in a TAS |

## What the logger watches

| Address | Use |
| --- | --- |
| `$00:8105` | The scheduler starts a step |
| `$00:8186` | Late check of the background task; `$00:818C` when it stops there |
| `$7E:2027` | The interrupt tests the frame flag `$09CE` |
| `$7E:248F` | The split-screen interrupt's own tick |
| `$7E:25C2` | The pad has been read |
| `$09D6` | Random seed, checked at least every 1,000 steps |
