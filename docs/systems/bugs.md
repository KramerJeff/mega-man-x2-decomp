# Bugs of the original game

Kept in the C port, because the disassembly shows them.

| Routine | What it does wrong |
| --- | --- |
| `light_hologram_vanish` | Plays command `$F1` with whatever is in Y as its parameter. |
| `light_capsule_wait` | The same. |
| `sonic_slicer_take_trail` | Hangs when no trail slot is free. The C returns instead. |
| `centipede_tail_shot_run` | Hangs when bit 0 of `OBJ_ATTR` is clear. |
| `mech_body_start` | Hangs until an enemy slot is free, in its last spawn. |
| `spawn_raider_killer_dust_kind`, `spawn_raider_killer_slash_smoke` | Without a free slot they go on with an 8-bit A in 16-bit code. The C skips the spawn. |
| `old_boss_gate_lock`, `old_boss_gate_scroll` | Call addresses of another bank. Nothing makes this object; the C leaves the calls out. |
| `silk_shot_bounce` | After a floor bounce it tests the new y speed, not the terrain, for a wall. |
| `crawling_gunner_patrol` | Calls `step_anim` with a 16-bit A when the player is within `$40`. |
| `garakuta_scrap_fly_to_robot` | Runs its last two calls with a 16-bit A until x is within 2. |
| `weapon_energy_refill` | Saves the leftover energy as 16 bits, which also clears `OBJ_WEAKNESS`. |
| `platform_push_player` | Can put the player's slot address (`$09D8`) into `wram_player_contact`. |
| `fishern_turn_brake` | `bit` replaces the zero flag, so one direction does not see that the speed is zero. |
| `fishern_choose_move` | A 16-bit `inc` of `$36` also adds 1 to the target y. |
| `gator_pool_calm_start` | Adds to `$0001`, not to its own state. |
| `scrambler_hop_air` | On a wall it clears half of the x speed and half of the y speed. |
| `scrambler_ride_player` | Counts button presses in a 16-bit word. |
| `sky_farmer_seed_fall` | Never moves its step on, so it falls at a constant speed. |
| `scriver_drill_begin` | Changes only the low byte of the hitbox pointer. |
| `homing_slicer_set_speed` | The speed limit is backwards: `$2FF` is followed by `$500`. |
| `death_orb_start` | Always takes the long life; the short one is never chosen. |
| `gravity_zone_heavy` | Writes `$000C,y` where the object is at x. |
| `build_opening_scroll_lines` | One scroll line writes its x offset without `,x`, so it lands on the first line. |
| `bike_scene_chaser_explode` | The random number replaces the loop counter. |
| `agile_machine_climb` | Writes `$0C10` to its own `$2C`, not to `$002C`. |
| `agile_machine_six_shots_fire` | Its test for a full list never sees one. |
| `bubble_crab_release_end`, `bubble_crab_spread_end` | Ignore their countdown. |
| `wire_sponge_choose_attack` | Clears the last attack right after saving it, so one can repeat. |
| `limit_x_speed` | Never limits the speed to the left. |
| `mech_body_wait_seen` | Leaves x 16-bit; the caller then makes one stray write. |
| `ostrich_set_run_speed` | Leaves x 16-bit. As the ostrich sets off, `ostrich_fight` reads `$36` along with its flash timer, so for one step it can pick the weakness it has while flashing. |
| `load_demo_progress` | Clears `$7F:1FAE` and `$7F:1FB1`, not the same places in bank 0. |
| `record_demo_start` | Its first two instructions are junk. Nothing calls it. |
| `installer_arm_spawn_blocks`, `installer_frame_hold`, `mecha_arm_build_chain`, `zero_wait_for_player`, `serges_on_tank_enter_begin`, `hunter_tank_spawn_parts` | Do not look whether a free slot was found. |
| `task_boot` | Skipping the logo in its second half leaves Y on the stack. |
| `change_blocks_add_visible` | A block exactly on the right edge skips the test of its y. |
