# Open issues

Things checked and not settled. Nothing here changes the built ROM.

## Names that are matched, not proved

No text in the ROM ties an official enemy name to a type. The names come from behaviour and pictures. The last column of `systems/object_types.md` marks them "likely".

- Barrier Attacker fits both enemy `3A` (`barrier_orb`) and `49` (`shield_soldier`).
- `ramming_jet`, `wall_walker`, the hopping mech, and enemies `53` and `5B` have no official name here.
- `wram_scene_vars`, `wram_boss_vars` and `$1F53-$1F61` are shared. Each stage uses them for something else.

## Not found

- What spawns item `0C` (`falling_flyer_shell`), shot `1D` (`spiral_shot`) and enemy shot `02` (homing missile).
- What effect `44`, enemy shot `27` and `sponge_rage_prop` look like.
- What breaks tile `$3C`, which the helmet can enter.
- What sets bit 0 of the ride armour's `$10`, which throws the rider off.

## Not tested

- Remarks that start with "picture:" were made by eye.
- A full playthrough from power-on with pad input only. The stage movies use pokes and held health. The C port's exit condition asks for a full playthrough too.
- `mmx2.exe` has not been played by hand.
- The traced code against the recomp's instruction list.
- About 1,000 instructions that nothing reaches. The hints mark them as unused code.

## C port: routines not proved by running

All 23 movies match on every frame. `tools.check_port` also runs each routine in random states (`docs/systems/c_port.md`), last on 2026-12-28.

These never got a usable state. Their C was compared with the assembly by eye:

| Routine | Why no state works |
| --- | --- |
| `agile_arm_drop_start`, `agile_arm_set_length`, `agile_trail_start` | need a partner object that only the fight makes |
| `load_demo_from_sram` | reads a save chip the cartridge does not have |
| `load_stage_5_scene` | waits for the sound CPU |
| `message_next_cue`, `run_boss_intro` | do not return in the states tried |
| `old_boss_gate_lock` | calls addresses that hold other code now |
| `palette_subtract`, `palette_subtract_long` | nothing calls them, so their X and Y are not known |
| `record_demo_start` | starts by reading an address where nothing is |
| `start_weapon_demo_player` | needs a player set up by the weapon screen |

These still differ in a few states:

- `sound_upload`, 4 of 1,065 states: the C waits for ever for the sound CPU. In the two states traced, the sound counter at `$7E:FFFE` is 0, so the routine does not wait for the sound CPU to be ready, and the outcome depends on timing. That is the likely cause, but it is not proved: a short wait added to the C did not help.
- `attract_mode_start`, 1 of 1,192 states: Y differs. The routine ends by letting the other tasks run, so Y is probably what one of them left. Not proved.
- `installer_finish_at_once`, 1 of 594 states, all loose: the state sends it to read its block list from scratch memory, which it has just written.
- `options_exit`, 1 of 87 states: the brightness is one step off. It did not happen again in a second run of 500 tries. Not explained.

`reset`, `irq_idle`, `crash_loop` and the two stubs that jump to them never end, so the checker leaves them out. The movies run `reset`.
