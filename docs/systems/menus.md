# Menus and text

## Stage select

- The camera record `$1E58` is reused: `+1` state, `+2` step, `+$26` timer, `+$27` hunter or map piece number, `+$28` brightness, `+$29` cursor square, `+$2A` last square, `+$2B` map toggle, `+$2C` number of weapons owned.
- States: load, draw map changes, fade in, hunters leave, hunters arrive, choose, leave.
- Hunters are effect type `$3D`. `$1F54` to `$1F56` are one signal per hunter: set to 1 by a hunter that has arrived (`$FF` if absent); set to 1 by the game to make it leave, and cleared by the hunter when gone.
- Map changes are drawn after Spin Wheel, Speed Burner and Bubble Splash are owned, and up to `wram_final_stage` pieces are drawn on the base.

## Stage select, second part (`$2A:AB3F-$B2D3`)

- `$1E81` is the cursor. It is a byte offset into 9-byte records at `$06:990D`: cursor X and Y, map X and Y, then the stage number. `$3F` is the centre (X-Hunter base).
- `$1E84` is the number of beaten stages (`count_beaten_stages` reads bit 6 of each weapon).
- `place_hunters` gives each hunter a stage that is not beaten and has no other hunter, once two bosses are beaten. `wram_hunter_state` holds the stage number in the low bits, bit 7 when beaten.
- The portrait at `$0D98` is scaled by the Cx4 as it flies from the map spot. Its fields: `$35/$37` target, `$39` scale, `$3E` upload step.
- Stage name text is message stage + `$23`.

## Pause menu

- Record at `$1ED8`: `+1` state (open, choose, close), `+2` section (0 weapons, 2 sub tanks, 4 exit), `+$0A` item, `+$27` leave the stage, `+$28` weapon to return to, `+$2A` fill timer, `+$2B` energy left, `+$2C` sub tank, `+$34` busy, `+$35` weapon on entry, `+$14` to `+$21` saved display registers, `+$22` to `+$25` saved visible flags of the player and three special objects, `+$26` NMI mode, `+$2F` mosaic.
- Items: weapon numbers 0 to `$14`, then `$16` to `$1C` sub tanks, `$1E` exit.
- Palettes are saved at `$7F:BC00`, HDMA at `$7F:B600`, the first seven effect slots at `$7F:C840`, VRAM `$5800` at `$7F:A400`.
- A sub tank holds up to 14 units. Two units of health cost one when the tank is full. After use, the energy left is packed into the first tanks.
- Exit works only when the stage's weapon is owned, never in stage 0, stages 9 and up, or stage 5 with `wram_final_stage` 4.
- Changing the weapon removes all shots, lets go of items held by a shot (their `OBJ_WEAKNESS` byte), and, if Crystal Hunter was in use, removes the enemies it froze.

## Password

- 16 digits of 1 to 8 (values 0 to 7), four rows of four. Cursor column in `$1E5C`, row in `$1E5F`; row 4 is the button.
- Each digit carries three bits. They fill five data bytes plus one byte with a parity bit for each and a 2-bit random key. The key is spread over the bytes with an exclusive or.
- Data: armour and sub tanks, health upgrades, weapons owned, hunter state, opening stage done, final stage.
- `start_password_palettes` puts two palette effects (type `$33`, scripts `$49` and `$4A`) in fixed slots, and `step_password_palettes` runs them.
- An accepted password clears `wram_stage` and gives 2 lives. A failed one plays sound `$5A` and clears all progress.

## Options

- Eight rows: six buttons, sound, exit. State at `$7E:FF80`: row, `$FF81` last row, `$FF84` repeat state, `$FF85` repeat timer, `$FFCA` sound mode (`$F7` stereo, `$F8` mono).
- Choosing a button already in use swaps the two.

## Messages

- `start_message`: A is the message number in the low 6 bits, bit 6 gives the letters BG priority from the first palette byte on, bit 7 leaves out the font upload. The text list is at `$27:D800`. It runs as task 3.
- A byte below `$80` is a letter. With bit 7 and bit 6 set, the low bits set the palette. With only bit 7 set it is a command: `$80` new line, `$81` wait for a button, `$82` end, `$83` move right, `$84` and `$85` a letter with a mark above, `$86` scroll, `$87` pause, `$88` letter wait, `$89` set position, `$8A` next cue, `$8B` set cue, `$8C` plain letter.
- `$1F50` is the cue that scenes wait for. `$1F51` is set while the text is not printing.

## Message window (effect $2A)

`open_message_window` takes the message number in A. It uses a fixed place: `OBJ_X_SUB` centre x, `OBJ_X` centre y, `OBJ_Y_SUB` half width, `OBJ_Y` half height, `OBJ_X+1` message. `open_message_window_at` takes these from `$0000-$0008`. The window grows a pixel a frame, starts the text task (`$00:EA07`), waits for `$0060` to clear, then shrinks. `$1F3F` bit 7 is set while it is up. It saves the first 32 bytes of `wram_palette` at `$7FBC00`. Stage 0, and stage 5 at checkpoint 6, close at once and keep layer 3.
