# Game flow

## Boot and attract mode

- Holding a button during the Capcom logo skips it: `check_logo_skip` stores the buttons in `wram_stage` as a "done" flag.
- `main_loop` picks a mode from `$38`: 0 attract mode, 2 title menu, 4 wireframe title screen. `$39` to `$3C` are the inner steps.
- Attract mode: start, opening, title logo, recorded demo. Start leaves it at any time after the first step.
- The opening plays four scenes: stage 0 checkpoints 3 and 4, stage 5 checkpoint 6, stage 0 checkpoint 5. Each has load, scroll in, play, fade.
- Every scene load moves the camera up `$100` pixels and brings it down `$20` a frame through `spawn_on_scroll`, so the objects in view get started.

## Title menu

- Three rows, row number in `$3C`: game start, password, option mode. The player object is the cursor. `$3B` counts down to the attract mode.
- Start makes the player fire a charged shot (`title_menu_shoot`), then the chosen mode begins.

## Play loop

- `wram_play_mode` 0 sets up a new game, 2 plays. `wram_play_step`: 0 stage select, 2 boss intro and stage start, 4 stage, 6 ending, 8 nothing, `$0A` game over.
- Stage sub steps: 0 load, 2 fade in, 4 play, 6 player died, 8 wait after the stage is won, `$0A` stage exit, `$0C` nothing, `$0E` reload at a new section (`wram_stage_end` negative).
- The death step takes a life, or goes to game over at 0 lives. In stage 12 the checkpoint goes back to 1.
- `run_stage_exit` shows the new weapon unless `$1FD4` is set, then chooses between a story scene, the ending and the password. Scenes load stage 5 checkpoint 5 or stage 3 checkpoint 4.
- `$1FD4` is set when the stage has no weapon to give, when its weapon is already owned, or when the player leaves from the pause menu.
- `$1F32` and `$1F33` slow the game: while bit 7 of `$1F32` is set it counts up, and frames where it has a bit in common with `$1F33` do not run.

## Boss intro

- Runs as stage `$0D`. `$0D18` holds the boss portrait: `$0C` pointer to its pose list, `$34` timer, `$33` the real stage. Text `$37` plus the stage is the name.
- A pose byte: low 6 bits are the animation, bit 7 ends the list, bit 6 removes an extra effect (second boss only).

## Weapon get screen

- Uses enemy slot `$0D18` as its own record: `$01` state, `$02` step, `$33` finished, `$34` timer, `$35` counter, `$36` stage just won, `$3A` and `$3B` streak control. Runs as stage `$0E`.
- States: load, brighten, wipe, fade flash, next, burst, demo, leave. The demo drives the real player with fake button presses.

## Boss death ($2A:BFCB)

Used by the bosses of several banks. Freezes everything (`freeze_for_boss_death`), waits `$3C` frames, unfreezes, starts the white flash task, makes blasts and effect 9 rays while the task runs, waits, locks the camera and sets `$33` to `$FF`. The caller then removes the boss. Uses `$33` done, `$34` timer, `$35` blast timer.

## Ending

- Explosion scene (stage 5 checkpoint 7): a window opens, enemy type `$6B` runs the effects, the window closes.
- Sea scene (stage 3 checkpoint 5): light rises over 14 bands in `$7F:E200`, the camera pans down, message `$21` runs.
- Ride scene (stage 7 checkpoint 4), then the logo screen with "THANKS FOR PLAYING!!" and "PRESENTED BY".
- `$1F54` is the signal between the scene and its objects: `$FF` tells them to stop.

## Last scene

- **Last scene** (`$2F:FB93-$2F:FD67`). Called from `$00:A765` with the direct page on enemy slots. A figure slides in, fires three shots, and each shot makes one line of the closing text appear, starting with "THANKS FOR PLAYING!!". Its palette is $30 when all three `wram_hunter_state` bytes have bit 7, else $32.
- **Ending blast** (enemy 6B). `$1F54` starts and, when negative, ends every part.

## Wireframe logo ($07:8000)

Used by boot and the title screen. The Cx4 turns points from bank 6; lines are drawn into a bitmap at `$7E:B000`. Angles use `$0A58`, `$0A59`, `$0A5A` (player combo timer, wall kick kind, charge flash step while no game runs). `$0A5C` is the move step, `$0A5E` is 1 while it moves. When it ends, enemy type 6C is spawned as the logo.

## Title logo ($6C)

Slides in from x -28 to $DC while the horizontal scale in `$33/$34` follows a list at `$06:DDE4` for its high byte, forward then back. The Cx4 draws it and the result is copied to bank `$7F`, one half per frame (`$37`). On arrival it loads layer 3 and stops. 4 frames later it raises `$0D54`.

## Title card model ($6D)

Drawn as two Cx4 wireframe models, queued through `$04:CB8E`. Flies in while growing (`$3A/$3B` size, `$39` its fraction, limit `$7A` on `$3A`; `$38` is the third angle), shows message `$15` without a font upload, spins once on each of two axes (`$33`, `$35`), then fades to white.
