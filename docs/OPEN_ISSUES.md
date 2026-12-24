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

## C port: routines that still differ in made-up states

All 23 movies match on every frame. `tools.check_port` also tries each routine in random states, and there these still differ (2026-12-24). The hunt was stopped here on purpose. Most differ in only a few states out of hundreds. The random states change with the movies used, so another run gives a slightly different list.

| Folder | Differ | Never finished a check |
| --- | --- | --- |
| `title` | `demo_draw_unless_frozen`, `demo_end`, `demo_fade_in`, `demo_load_stage`, `demo_reset_bar_and_run`, `demo_run`, `opening_fade_scene`, `title_menu_choose`, `title_menu_options`, `title_menu_shoot` | none |
| `terrain` | `ceiling_deadly`, `ceiling_solid`, `ceiling_spikes`, `collide_floor_or_ceiling`, `collide_floor_point`, `collide_floor_tile`, `collide_terrain`, `collide_wall_point`, `collide_walls`, `floor_conveyor_left`, `floor_conveyor_right`, `floor_deadly`, `floor_quicksand`, `floor_slope_base`, `floor_snap_up`, `floor_solid`, `floor_spikes`, `probe_terrain`, `wall_deadly`, `wall_solid`, `wall_spikes`, `wall_sticky` | none |
| `objects` | `check_wall_left`, `check_wall_right`, `draw_sprites_long`, `hurt_player_on_touch`, `load_frame_tiles_cx4`, `run_bouncing_bomb`, `run_door`, `run_door_2`, `run_enemy`, `run_ride_chaser_ram_hit`, `run_wall_opener`, `spawn_column`, `update_objects_long`, `vehicle_type_01` | `play_boss_music`, `run_tipping_beam` |
| `player` | `bike_opening_begin`, `charge_reset`, `charge_sound_off`, `charge_third_level`, `check_dash_button`, `giga_crush_widen_line`, `leave_stage_begin`, `load_weapon_palette`, `player_air_second_shot`, `player_ladder_climb_off`, `player_land_begin`, `player_probe`, `player_wall_kick`, `probe_spikes_ahead`, `teleport_out_begin` | `fire_second_shot` |
| `weapons` | `big_charged_shot_hit_begin`, `charged_shot_fly`, `charged_shot_hit_begin`, `crystal_hunter_block_bounce`, `ride_chaser_shot_pierce`, `ride_chaser_shot_run`, `shield_bubble_pop`, `sonic_slicer_run`, `speed_burner_fly`, `speed_burner_light`, `spin_wheel_drop_begin`, `spiral_shot_deflected`, `update_spin_wheel_sparks` | none |
| `items` | `cocoon_thread_head_run`, `door_draw_closed`, `door_open`, `floor_hatch_close`, `lightning_tail_start`, `stepped_door_wait_front` | none |
| `vehicles` | `ride_chaser_mount`, `ride_chaser_turn_round` | none |
| `effects` | `bike_scene_ridden`, `get_water_tile_at_bubble`, `get_water_tile_at_splash`, `hunter_icon_beam_form`, `jelly_seeker_body_set_anim`, `load_hunter_icon_palette`, `sky_farmer_top_start`, `update_carrier_door`, `violen_set_anim` | none |
| `stage_objects` | none | `old_boss_gate_lock` |
| `cx4` | none | `cx4_sum_rom`, `cx4_test_rom_checksum` |

- Traced causes, for part of the list: the state holds a pointer into the stack, low RAM or open bus, which was not seen in play. This covers most of the terrain routines, `run_door`, `run_door_2`, `run_ride_chaser_ram_hit` and `spawn_column`. The rest is not explained.
- Start here if the hunt goes on: `demo_draw_unless_frozen`, `demo_end`, `demo_fade_in`, `demo_reset_bar_and_run`, `demo_run`, `opening_fade_scene` and `title_menu_shoot` fail in 12 to 23% of states, far more than most of the list. All seven leave the same block of an object at 0 where the original fills it, so they probably share one cause.
- `probe_terrain` also differs in movie states, because the checker compares 16 bits of Y where the original returns 8.
- `hurt_player_on_touch` differs in one movie state, when `garakuta_scrap_fly_to_robot` calls it with a 16-bit A.
- Not rechecked on the final code: `game`, `engine`, `enemies`, `enemy_shots`, `bosses`. Earlier runs of `bosses` had 9 to 26 that differ and 6 or 7 that never finished a check. `game` had 5 that differ and are not explained: `copy_ending_palette`, `draw_options_box`, `ending_glow_load_palette`, `opening_scroll_in`, `spawn_ending_effect`.
- `irq_idle`, `crash_loop` and the two stubs that jump to them never end, so the checker cannot run them.
- `check_port` reads the table at `$00:8468` with a wrong end. That stops `play_boss_music` and the boss starts that call it.
