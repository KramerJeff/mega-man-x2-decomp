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
- A full playthrough from power-on with pad input only. The stage movies use pokes and held health.
- The traced code against the recomp's instruction list.
- About 1,000 instructions that nothing reaches. The hints mark them as unused code.
