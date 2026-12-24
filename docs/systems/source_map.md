# Source map

Where each part of the game's code is, and which note describes it. File names are the names of the objects or systems they hold. `config/layout.yaml` decides which routine goes in which file.

| Folder in `asm/` | What it holds | Note |
| --- | --- | --- |
| `engine/` | reset, interrupts, tasks, camera, block changes, graphics and sound uploads | `boot_and_interrupts.md`, `loading_and_maps.md`, `sound.md` |
| `game/` | the main loop, stage select, pause, password, text, scenes and the ending | `game_flow.md`, `menus.md` |
| `title/` | title screen, menu, attract mode and opening | `game_flow.md`, `menus.md` |
| `objects/` | the object lists, movement, animation, collision and drawing | `objects.md` |
| `terrain/` | tile probes, floors, walls and ceilings | `player.md` (section on terrain) |
| `player/` | X and all his states | `player.md` |
| `weapons/` | shots of X and their effects | `weapons.md` |
| `vehicles/` | ride armour and Ride Chaser | `vehicles.md` |
| `items/`, `stage_objects/` | pickups, doors, lifts, lines and zones | `items_and_stage_objects.md`, `object_types.md` |
| `enemies/`, `enemy_shots/` | enemies and what they fire | `enemies.md`, `object_types.md` |
| `bosses/` | bosses and their parts | `bosses.md` |
| `effects/` | sparks, smoke, debris and attached parts | `object_types.md` |
| `cx4/`, `cx4.asm` | calls to the Cx4 chip, and its own program | `cx4.md` |
| `bank_XX.asm` | the data left in each bank | `data_formats.md` |

## How much the notes cover

Every file belongs to a system that has a note, and every object type has a row in `object_types.md`. The notes describe behaviour by system and by object, not routine by routine. `docs/COVERAGE.md` counts only routines whose exact name appears in a note, so its "Documented routines" line is low. For a routine it does not count, read its name, its file and the note for that file.
