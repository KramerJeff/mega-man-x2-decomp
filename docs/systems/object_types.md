# Object types

One table per list. The type is the index into the list's table in bank 0. Stages come from the spawn lists; an empty cell means other code makes the object. Names marked "likely" or "guess" match an official name or a look, not text in the ROM.

## Special objects

| Type | Routine | Stages | What it is | Sure? |
| --- | --- | --- | --- | --- |
| `00` | `update_armour_overlay` |  | copies the player's position, frame and flags with its own sprite set ($5D + param: arms, body, legs) | sure |

## Items

| Type | Routine | Stages | What it is | Sure? |
| --- | --- | --- | --- | --- |
| `00` | `item_type_00_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `01` | `update_weapon_energy_item` | 3, 4, 6, 7, 8 | adds to the current weapon's energy, spare goes to the others | sure |
| `02` | `update_health_item` | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 | adds to player health, overflow fills sub tanks | sure |
| `03` | `update_installer_block` |  | carried by the installer's arms, pushes the player, then drawn on the map | likely |
| `04` | `update_extra_life_item` | 1, 2, 3, 4, 6, 7, 8, 9, 10, 11 | picture is a helmet; adds a life up to 9 | sure |
| `05` | `update_sub_tank_item` | 2, 3, 4, 5 | picture is an E tank; sets a sub tank to $80 | sure |
| `06` | `update_floor_hatch` | 0 | picture is a hatch in the floor, stage 0; drops the player down one screen | sure |
| `07` | `update_door` | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 | stages 1 to 11; opens, pulls the player through, closes | sure |
| `08` | `update_arm_carrier` |  | picture: robot arm on a glowing disc sliding along a track, stage 0; carries an effect 10 | sure of behaviour |
| `09` | `update_assembly_tray` |  | no picture; stage 0; stops at stations while a type 13 is built on it | likely |
| `0A` | `update_lightning_tail` |  | seven copies trail the lightning bolt | sure |
| `0B` | `update_heart_tank_item` | 1, 2, 3, 4, 5, 6, 7, 8 | raises maximum health by 2, up to $20 | sure |
| `0C` | `update_falling_flyer_shell` |  | no picture and no spawner found; falls, explodes on tile $3E | guess |
| `0D` | `update_boss_teleporter` |  | made by effect 40 in stage 12; player steps in, shakes, wram_checkpoint = param, wram_stage_end = $80 | sure |
| `0E` | `update_sigma_challenge` | 12 | stage 12; when $1FD9 = $FF shows message $30 (SIGMA), then quakes and ends the stage with wram_final_stage = 4 | sure |
| `0F` | `update_stepped_door` | 3 | stage 3; two touch boxes, opens in three block steps, shuts behind the player. Also made 12 at a time by $01:F9BC | likely |
| `10` | `update_water_drain` | 3 | stage 3; camera lock, long quake, $1F40 (water line) moves down one screen | likely |
| `11` | `update_door` | 1, 2, 4, 5, 6, 7, 8 | same code as 07, only there when a hunter is in this stage (wram_hunter_state) | likely |
| `12` | `update_sinking_platform` | 4 | stage 4: sinks to y $0710, starting 10 frames after the player steps on it | sure |
| `13` | `update_cocoon_thread_head` |  | spawned by cocoon; climbs to the ceiling and leaves thread links | sure |
| `14` | `update_scanner_part` |  | picture: green corners and pink arrows, stage 5; pieces of the scanner frame that gather and scatter | sure |
| `15` | `update_alarm_block_spawner` | 5 | stage 5; drops alarm_block while the player is between x $1018 and $14D8 | sure |
| `16` | `update_shaking_back_layer` | 8 | stage 8; scrolls the back layer and shakes the screen at times | sure |
| `17` | `update_tank_platform` |  | four platforms spawned by the tank (enemy 61), move up and down in the fight | sure |
| `18` | `update_hunter_meeting` | 5 | stage 5 list; grey palette, three figures, message $11 or $12 (SERGES, VIOLEN, AGILE) | sure |
| `19` | `update_scroll_down_until_text_ends` | 5 | stage 5 list; camera down 1 a frame until the text task ends | sure |
| `1A` | `update_scroll_right_until_text_ends` | 0 | stage 0 list; camera right 1 every 4 frames until the text ends | sure |

## Effects

| Type | Routine | Stages | What it is | Sure? |
| --- | --- | --- | --- | --- |
| `00` | `effect_type_00_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `01` | `update_cf0_limb` |  | picture shows CF-0 leg, shoulder and belly parts; falls apart on $1F5A | sure |
| `02` | `update_explosion` |  | picture | sure |
| `03` | `update_installer_glow` |  | follows the installer, picture shows a ring of dots | guess (the look) |
| `04` | `update_mecha_arm_link` |  | picture is a chain; five links between enemy 05 and claw 07 | likely |
| `05` | `update_installer_frame` |  | follows the installer and makes its two arms (enemy 06) | likely |
| `06` | `effect_nothing` |  | only a return | sure |
| `07` | `update_installer_arm_segment` |  | made by enemy 06 as it moves out, one per four steps | likely |
| `08` | `update_claw_flyer_arms` |  | picture: folding arms under enemy 0A; follows it, falls when told to | sure |
| `09` | `update_hit_spark` |  | made by spawn_hit_spark | sure |
| `0A` | `update_ready_text` |  | picture spells READY | sure |
| `0B` | `update_player_state_flash` |  | drawn on the player in states $0E (hurt), $14 (dash) and $54 only | likely |
| `0C` | `update_water_splash` |  | picture; made by spawn_splash at the water level | sure |
| `0D` | `update_cannon_smoke` |  | picture: smoke by a cannon | likely |
| `0E` | `update_death_orb` |  | picture; made by spawn_death_ring | sure |
| `0F` | `update_hanged_reploid_cord` |  | scrolling cord above enemy 11, same x | likely |
| `10` | `update_particle` |  | generic: a table at $06:E7EF gives look, sub-state gives one of 16 behaviours | sure |
| `11` | `update_thrown_part` |  | random speed and mirror, falls off screen; param is the sprite set | sure |
| `12` | `update_opening_back_scroll` | 0 | stage 0; writes an HDMA scroll table | likely |
| `13` | `effect_type_13_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `14` | `update_bike_scene` |  | made by spawn_bike_parts, spawn_bike_debris and bike_ending_begin; params 0 ridden bike, 1 chaser, 2 debris that hits it, 3 passing debris, 4 ending bike, 5 partner | likely |
| `15` | `update_carrier_door` |  | follows item 09, animates each time the carrier's step changes; picture shows red shutters | likely |
| `16` | `update_mech_dust` |  | made by the hopping mech | sure |
| `17` | `update_bubble` |  | rises while in tiles $0D or $0E; param 0 stays while its owner's step is set | likely |
| `18` | `update_wading_ripple` |  | at the player's feet on tile $0E, changes with standing and walking | likely |
| `19` | `update_weather` | 2 | stage 2 controller: sun, plain, mist, rain | sure (mist: guess) |
| `1A` | `update_floating_scrap` |  | made by effect 1B gravity_zone, stage 1; drifts between two heights, pulled by $1F53 | sure |
| `1B` | `update_gravity_zone` | 1 | stage 1; writes wram_player_y_accel $20 or $80 while the player is in a box, spawns junk $1A/$0A | likely |
| `1C` | `update_crab_water_effect` |  | params 0 and 2 splash, 4 moves the water level $1F40; made by Bubble Crab | sure |
| `1D` | `update_cf0_eyes` |  | picture: the giant robot's eyes light up; spawned by enemy 0E | sure |
| `1E` | `update_sky_farmer_top` |  | part drawn on the sky farmer with its own hit box; hitting it drops the farmer | likely |
| `1F` | `update_wire_sponge_effect` |  | spawned with shot 10; chain links, vine, glow by parameter | sure |
| `20` | `update_water_surface` | 3, 10, 12 | stages 3, 10, 12: scrolls layer 3 to the water level in $1F40 | sure |
| `21` | `update_clinging_plant_weight` | 2 | stage 2: sets the player's gravity to $80 while a type 27 clings | sure |
| `22` | `update_puff` |  | plays once and goes, picture shows grey puffs | sure |
| `23` | `update_jelly_seeker_body` |  | made by jelly_seeker, drawn on alternate frames; pictures show the see-through body | sure |
| `24` | `update_ostrich_effect` |  | picture: pale puffs; made by Overdrive Ostrich at $08:F5E3; params 0 rising, 2 slow, 4 follows an object | sure |
| `25` | `update_rematch_marker` |  | eight in a room, spawned at $2A:B28D; steady when that boss's weapon slot has bit 6, else flickers | likely |
| `26` | `update_counted_spark` |  | plays once; counts live copies in $7FCD93 | guess |
| `27` | `update_cave_glow` | 6 | stage 6: fades fixed colour red up and down, then blue | sure |
| `28` | `update_parallax_split` | 7 | stage 7; HDMA table that scrolls bands of the screen at different speeds | sure |
| `29` | `update_rushing_puff` |  | random start, speed 4 sideways, slows and rises | likely |
| `2A` | `update_message_window` |  | opens the window with HDMA, starts the text task, closes | sure |
| `2B` | `update_debris` |  | table at $06:EB38 gives sprite, layer and animation; blinks | sure |
| `2C` | `update_attached_flash` |  | plays once on its owner | sure |
| `2D` | `update_cocoon_swing_link` |  | thread link that follows the link above | sure |
| `2E` | `update_cocoon_climb_link` |  | thread link left behind by cocoon_thread_head | sure |
| `2F` | `update_parallax_split_always` | 7 | stage 7; the same table with no position test | sure |
| `30` | `update_road_rider_guns` |  | spawned by enemy 47, stage 7; copies its place and fires shot 1E at the player's side. | behaviour sure |
| `31` | `update_rising_puff` |  | made by spawn_dash_dust | sure |
| `32` | `update_sandstorm` | 7 | stage 7; moves layer 3 and blends it over the screen between x $05C0 and $1CE0 | likely |
| `33` | `update_palette_zone` | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 | runs a palette script while the player is inside a box | sure |
| `34` | `update_violen_chain_link` |  | seven made by $29:AC7B, placed between Violen and the ball | sure |
| `35` | `update_ride_chaser_spawner` | 7 | stage 7; puts vehicle type 1 here when no vehicle is live | sure |
| `36` | `update_hunter_room_opener` | 3 | stage 3; asks $04:BE69 which hunter is here, drops the water line, spawns enemy 36 | likely |
| `37` | `update_debris` |  | same as 2B with the table at $06:ED34 | sure |
| `38` | `update_tipping_beam_piece` |  | made by enemy 48, one per beam segment | sure |
| `39` | `update_capsule_spark` |  | eight or so thrown up from enemy 4D, which checks the armour bits (upgrade capsule) | likely |
| `3A` | `update_drone_flash` |  | six frame flashes from enemy 4C | guess at what it looks like |
| `3B` | `update_radar_target` | 1, 2, 3, 5, 6, 7, 8, 10, 11, 12 | invisible marker the radar scan looks for | sure |
| `3C` | `update_loose_block_maker` | 5 | stage 5; makes enemies 54 | sure |
| `3D` | `update_hunter_icon` |  | three on the stage select, driven by wram_hunter_state | sure |
| `3E` | `update_half_speed_layer_3` | 4 | stage 4; layer 3 moves at half camera speed | sure |
| `3F` | `update_zero_scene_effect` |  | seven kinds by param, spawned by enemy 68 (Zero): glows, a shot, blasts, a flash, pause lock, block changes | sure |
| `40` | `update_boss_teleporter_setup` | 12 | stage 12; makes item 0D, or closes the blocks if that boss is beaten in $1FD9 | sure |
| `41` | `update_dr_cain` | 3 | stage 3 list; picture shows Dr. Cain, messages $13 $17 $18 $37 | sure |
| `42` | `update_new_weapon_spark` |  | made at $00:AC2C on the new weapon screen; rises, then spirals round the object in enemy slot 0 | likely |
| `43` | `update_opening_portrait` | 0 | picture: large X portrait, glint and purple streaks; ends the scene with wram_stage_end | likely |
| `44` | `update_flyby_44` |  | made by bike_ending_begin (flies off left when the player is near) and by spawn_combo_effect; picture shows only text | guess |
| `45` | `effect_type_45_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |

## Small objects

| Type | Routine | Stages | What it is | Sure? |
| --- | --- | --- | --- | --- |
| `00` | `update_camera_zone` | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 | all stages: box from a list in this bank; inside it, sets camera limits | sure |
| `01` | `update_side_window` |  | builds a window table for x under $900 and over $0B60 | sure |
| `02` | `update_wall_opener` |  | when no enemies are left, replaces three blocks from the top down and moves the camera limit | sure |
| `03` | `update_carrier_spawner` |  | makes item 08 (stops, then flies up with its load) every $78 frames | sure |
| `04` | `update_action_line` |  | runs one action when the player crosses a line, another when crossing back | sure |
| `05` | `update_carrier_spawner_set` | 0 | makes three of small object 03, stage 0 | sure |
| `06` | `update_assembly_tray_maker` |  | stage 0; makes five items of type 09 every 44 frames | sure |
| `07` | `update_assembly_tray_trigger` | 0 | makes one small object 06 if none exists | sure |
| `08` | `small_object_type_08_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `09` | `update_effect_burst` |  | 10 rounds of three effects of type 03 | likely left over |
| `0A` | `update_old_boss_gate` |  | broken left-over code, see note | sure |
| `0B` | `update_checkpoint_line` | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 | sets wram_checkpoint | sure |
| `0C` | `update_sponge_stage_back` | 2 | stage 2; redraws the back layer when the player enters another section | sure of behaviour |
| `0D` | `update_back_layer_switch` |  | player height against $06:F174 decides whether the back layer is drawn from Y $0400 | likely |
| `0E` | `update_back_layer_switch_x` | 7 | stage 7; hides, reloads and shows the back layer by the player's x | sure |
| `0F` | `update_back_layer_switch_y` | 7 | stage 7; the same by the player's y | sure |
| `10` | `small_object_type_10_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `11` | `update_snail_stage_table` | 6 | stage 6; clears $7FCD90 and fills $7FCDB0 from $06:F17C | sure of behaviour |
| `12` | `update_gator_stage_palette` | 8 | stage 8; loads the next palette from $05:B100 every $4B0 frames | sure of behaviour |
| `13` | `update_stage_end_line` |  | sets wram_stage_end when weapon slot 8 is owned | sure |
| `14` | `update_wire_sponge_spawner` |  | clears enemies, then makes enemy 23 | sure |
| `15` | `update_section_line` | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 | loads tiles, sprites or palette, or sets the Silk Shot kind, when a line is crossed | sure |
| `16` | `update_section_line` | 0 | Same routine as type `15` | sure |
| `17` | `update_section_line` | 0, 1, 2, 3, 4, 5, 7, 10, 11 | Same routine as type `15` | sure |
| `18` | `update_section_line` | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 | Same routine as type `15` | sure |
| `19` | `update_section_line` | 0 | Same routine as type `15` | sure |
| `1A` | `update_section_line` | 0, 2, 3, 4, 5, 7, 8, 9, 11 | Same routine as type `15` | sure |
| `1B` | `update_map_part_writer` |  | draws a stage map part next frame, then goes | sure |
| `1C` | `update_section_line` | 0, 3, 7 | Same routine as type `15` | sure |
| `1D` | `update_section_line` | 6 | Same routine as type `15` | sure |
| `1E` | `small_object_type_1e_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `1F` | `small_object_type_1e_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `20` | `small_object_type_1e_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `21` | `small_object_type_1e_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `22` | `small_object_type_1e_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |

## Shots

| Type | Routine | Stages | What it is | Sure? |
| --- | --- | --- | --- | --- |
| `00` | `update_small_shot` |  | picture | sure |
| `01` | `update_charged_shot` |  | picture: green | sure |
| `02` | `update_radar_scan` |  | weapon $14 | sure |
| `03` | `update_big_charged_shot` |  | picture: pink and blue | sure |
| `04` | `update_uppercut_hit` |  | lives while the player is in state $42 and rising | sure |
| `05` | `update_swirling_shot` |  | flies on a turning path; nothing seen that fires it | sure (the motion) |
| `06` | `update_dash_shot` |  | choose_shot picks it for a small shot while dashing | sure |
| `07` | `update_crystal_hunter_shot` |  | brief's list, turns the enemy into a block | sure |
| `08` | `update_bubble_splash_shot` |  | brief's list | sure |
| `09` | `update_silk_shot` |  | param 0 is the ball, 1 to 4 the pieces; the type number depends on the material | sure |
| `0A` | `update_spin_wheel_shot` |  | brief's weapon list; drops, spins up, rolls, bounces, climbs walls | sure |
| `0B` | `update_sonic_slicer_shot` |  | brief's list | sure |
| `0C` | `update_strike_chain_shot` |  | brief's list | sure |
| `0D` | `update_magnet_mine` |  | flies, sticks, waits 60 frames, explodes, sets off other shots | sure |
| `0E` | `update_speed_burner` |  | fire shot, param 1 is the flame that slides on the ground | sure |
| `0F` | `update_giga_crush_hit` |  | made by spawn_giga_crush_hit, covers the screen | sure |
| `10` | `update_slow_time` |  | charged Crystal Hunter | sure |
| `11` | `update_bubble_splash_shield` |  | charged Bubble Splash | sure |
| `12` | `update_silk_shield` |  | charged Silk Shot, eight pieces | sure |
| `13` | `update_charged_spin_wheel_shot` |  | brief's weapon list; one core that splits into 8 pieces flying in 8 directions | sure |
| `14` | `update_charged_slicer` |  | charged Sonic Slicer | sure |
| `15` | `update_charged_chain` |  | charged Strike Chain | sure |
| `16` | `update_charged_magnet_mine` |  | code: steered up and down, eats enemy shots, pulls enemies | sure |
| `17` | `update_charged_speed_burner` |  | follows the player during the flame dash (player sub states $5C, $5E) | sure |
| `18` | `update_silk_shot` |  | Same routine as type `09` | sure |
| `19` | `update_ride_armour_punch_hit` |  | hitbox at the vehicle, on while $0CD7 bit 6 is set | likely |
| `1A` | `update_ride_armour_punch_hit` |  | Same routine as type `19` | likely |
| `1B` | `update_silk_shot` |  | Same routine as type `09` | sure |
| `1C` | `update_silk_shot` |  | Same routine as type `09` | sure |
| `1D` | `update_spiral_shot` |  | main shot plus two weaving side shots (params 1, 2) that record their path; spawner not found | likely |
| `1E` | `update_silk_shot` |  | Same routine as type `09` | sure |
| `1F` | `update_silk_shield` |  | Same routine as type `12` | sure |
| `20` | `update_silk_shield` |  | Same routine as type `12` | sure |
| `21` | `update_silk_shield` |  | Same routine as type `12` | sure |
| `22` | `update_silk_shield` |  | Same routine as type `12` | sure |
| `23` | `update_speed_burner` |  | the same routine under water: no flame, two spiralling effects | sure |
| `24` | `update_ride_chaser_shot` |  | made in bank 2 next to the vehicle, speed 8 | likely |
| `25` | `update_ride_chaser_ram_hit` |  | invisible box that follows its maker | likely |

## Shot effects

| Type | Routine | Stages | What it is | Sure? |
| --- | --- | --- | --- | --- |
| `00` | `update_giga_crush_particle` |  | made by spawn_giga_crush_sparks and spawn_giga_crush_rays | sure |
| `01` | `update_charge_sparkle` |  | made by spawn_charge_effect, follows the player while charge state >= 4 | sure |
| `02` | `update_sonic_slicer_trail` |  | made by the slicer | sure |
| `03` | `update_strike_chain_link` |  | made by the chain | sure |
| `04` | `update_silk_shot_leaf` |  | shed by the Silk Shot leaf | likely |
| `05` | `update_shot_1d_trail` |  | made by shot 1D, three parts | sure |
| `06` | `update_speed_burner_effect` |  | trail puffs, and with bit 7 the two underwater spirals | sure |
| `07` | `update_spin_wheel_sparks` |  | made by shot 0A at its foot | likely |
| `08` | `update_debris` |  | same code as effect 2B | sure |
| `09` | `update_uppercut_spark` |  | made by the uppercut | sure |
| `0A` | `update_particle` |  | the general particle, as effect `10` | sure |

## Enemy shots

| Type | Routine | Stages | What it is | Sure? |
| --- | --- | --- | --- | --- |
| `00` | `update_cannon_ball` |  | same routine as 01; no spawner found | likely |
| `01` | `update_cannon_ball` |  | picture: iron ball fired by enemy 0C, flies flat 64 frames or until a wall, explodes | sure |
| `02` | `update_homing_missile` |  | turns towards the player, explodes; lowers its owner's $37 | sure of behaviour, owner not found |
| `03` | `update_lobbed_shell` |  | from enemy 11 (flying soldier): thrown up and forward, bursts on terrain | likely |
| `04` | `update_garakuta_scrap` |  | flies from off to one side to its garakuta_robot and restores a layer | sure of behaviour |
| `05` | `update_timed_ball_shot` |  | straight line, gone after $60 frames; picture: green ball | likely |
| `06` | `update_mech_scrap_shot` |  | made by enemy 14; lobbed, bounces off tile $3B, pulled by $1F53 | sure |
| `07` | `update_straight_blast` |  | made at $07:B057 by the stage 2 enemy 1A; flies level for $60 frames, two sizes | sure |
| `08` | `update_seeker_missile` |  | from enemy 1A: homes on the player for 200 frames, can be shot | sure |
| `09` | `update_crab_bubble` |  | param 0 big bubble, 4 bouncing bubble, 6 bubble round a small crab (enemy 25) | sure |
| `0A` | `update_shaft_drifter` |  | from effect 1B, stage 1: drifts up or down, can be shot | guess at what it looks like |
| `0B` | `update_snail_crystal` |  | from Crystal Snail (1D): traps the player in crystal | sure |
| `0C` | `update_enemy_slow_time` |  | same wave as shot 10 | sure |
| `0D` | `update_snail_shell` |  | from Crystal Snail (1D): bounces, solid, a dash knocks it away | sure |
| `0E` | `update_aimed_shot` |  | made at $02:BB7D by the wall glider (enemy 1F); param is one of 32 directions | sure of behaviour |
| `0F` | `update_lava_drop` |  | from enemy 31: the lava column in bank 7: random spray with smoke, removed below y $0680 | likely |
| `10` | `update_wire_sponge_shot` |  | spawned by enemy 23; hook, seed, lightning and chain sparks by parameter | sure |
| `11` | `update_fan_shot` |  | picture: three shots fanning out from enemy 2D | sure |
| `12` | `update_drifting_bomb` |  | slows sideways, sinks, explodes on touch | sure (behaviour) |
| `13` | `update_sea_canthller_missile` |  | spawned by part 1 of enemy 2A, up to three at once; homes, can be shot | sure |
| `14` | `update_centipede_tail_shot` |  | made by Magna Centipede; homes, then flies straight | sure |
| `15` | `update_raider_killer_shot` |  | picture: ball that splits into three blades; also flat blade and a screen-wide wave on layer 3 | sure |
| `16` | `update_centipede_blade` |  | four of them; circle the player, strike, return | sure |
| `17` | `update_ostrich_slicer` |  | thrown by Overdrive Ostrich; homing or a fan of five | sure |
| `18` | `update_agile_wave` |  | made by Agile's slash | sure |
| `19` | `update_fishern_push` |  | pushes the player left half a pixel a frame while Fishern (enemy 19) is in state 8 | sure (behaviour) |
| `1A` | `update_stag_flame` |  | picture: flames on Flame Stag; param 0 dash, 2 dive, 4 low fireball, 6 high fireball, 8 grab | sure |
| `1B` | `update_alarm_turret_shot` |  | picture: round shot above the grey box; aimed at the player, lives 45 frames | sure |
| `1C` | `update_crawling_gunner_shot` |  | picture; level shot, at most three at once | sure |
| `1D` | `update_refleczer_shot` |  | picture: round shot, removed on its fourth bounce | sure |
| `1E` | `update_bouncing_bomb` |  | made at $03:F538, stage 7; bounces three times, then explodes | sure of behaviour |
| `1F` | `update_wheel_gator_shot` |  | spawned by wheel_gator; splash, wheels and spat-back shots by parameter | sure |
| `20` | `update_shield_soldier_saw` |  | picture: red and white saw; made by enemy 49 | sure |
| `21` | `update_ride_loid_shot` |  | fired by ride_loid when the player took the armour | sure |
| `22` | `update_moth_junk` |  | made by $03:AF4E and $03:B2D9 (Morph Moth cocoon); param 0 falls, 2 is pulled into the cocoon | likely |
| `23` | `update_moth_dust` |  | made by flying_moth while swooping; falls and leaves sparkles | sure |
| `24` | `update_drone_shot` |  | made by circling_drone; picture: white ball, bounces up to 4 times | sure |
| `25` | `update_serges_mine` |  | made by $29:9EB4, falls on one of five spots and opens | sure |
| `26` | `update_serges_spin_shot` |  | made during Serges's spin jump, direction from the spin angle | sure |
| `27` | `update_serges_dropped_object` |  | made at a marked frame of Serges's entrance; short falling arc, flickers | guess |
| `28` | `update_violen_bullet` |  | made by $29:ACAD, 15 directions by param | sure |
| `29` | `update_scorpion_shot` |  | picture: green and pink beams; params 0 small, 2 large, 4 tail | sure |
| `2A` | `update_agile_shot` |  | made by enemy 59 at $15:F830; params 0, 2, 4 waves, 6 scrap | likely |
| `2B` | `update_serges_tank_shot` |  | spawned by the tank (61) with params 0-6 and by Serges (63) with param 8; $0A is the split piece | sure |
| `2C` | `update_enemy_orb` |  | made by sigma_face from its mouth; turns into a random enemy ($09, $3F, $19 or $58) | sure |
| `2D` | `update_beam_hit_area` |  | from enemy 5E: an undrawn box that hurts, damage 6 | likely |
| `2E` | `update_zero_shot` |  | made by $29:C5C9; params 0 small, 2 medium, 4 large, 6 rock, 8 Sigma in the entrance scene | sure |
| `2F` | `update_sigma_image` |  | made by sigma; flash, trail, leaving, joining and entrance images | sure |
| `30` | `update_sigma_shot` |  | made by sigma; 0 claw that lifts the player, 2 large ball, 4 electric balls | sure |
| `31` | `enemy_shot_type_31_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `32` | `enemy_shot_type_31_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |

## Enemies

| Type | Routine | Stages | What it is | Sure? |
| --- | --- | --- | --- | --- |
| `00` | `enemy_type_00_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `01` | `update_reaching_chain` |  | up to 8 links that bend toward the player; not spawned in the stage lists | sure (behaviour) |
| `02` | `update_animated_tiles` | 0, 4, 7 | invisible; animates tiles while the camera is in range, stages 0, 4, 7 | sure |
| `03` | `enemy_type_03_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `04` | `update_installer` | 0, 9 | flies to a spot, two arms carry blocks in, blocks become the map; stages 0, 9 | likely |
| `05` | `update_mecha_arm` | 0, 9 | no picture; stages 0,9; hidden anchor that builds a chain of 5 links (effect 04) with claw 07 at the end | likely (official name) |
| `06` | `update_installer_arm` |  | made by effect 05 for the installer | likely |
| `07` | `update_mecha_arm_claw` |  | picture: claw on a chain; grabs the player or a type 13, carries it to a point and lets go | sure of behaviour, likely official name |
| `08` | `update_chop_register` | 5 | stage 5 miniboss; Cx4 surface, seven touch parts in a line, only four of them take damage; spins, swings and stabs. Becomes enemy 68 when wram_final_stage = 4 | likely |
| `09` | `update_scriver` | 0, 2, 3, 9 | picture: small walker with a drill arm; hops towards the player and stabs | likely (official name) |
| `0A` | `update_claw_flyer` | 0, 5, 9 | picture: round body, rotor on top, two folding arms; comes down from the top, dives at the player, drifts. Stages 0, 5, 9. Could be Scrambler | sure of behaviour, name descriptive |
| `0B` | `update_scrambler` | 1, 11 | jumps on the player and presses buttons for them; stages 1, 11 | likely |
| `0C` | `update_cannon_driver` | 0, 1, 8, 10, 11 | picture: two-barrelled green mech, stages 0,1,8,10,11; fires in pairs; first name on the ending list | likely |
| `0D` | `enemy_type_0d_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `0E` | `update_cf0` | 0 | picture: giant horned robot, stage 0, 32 health; param picks body, legs, arms, head, shoulders | sure |
| `0F` | `update_cf0_limb_end` |  | param 0 cf0_fist (spiked ball that pushes), param 2 and $82 cf0_foot | sure |
| `10` | `update_bobbing_dasher` | 1, 11 | bobs up and down, dashes when level with the player; stages 1, 11; picture unclear | sure (behaviour) |
| `11` | `update_hanged_reploid` | 1 | grey robot hanging from a cord in the junkyard; comes apart by hit place | likely |
| `12` | `update_hopping_mech_pilot` | 1 | stage 1 mid-boss, small pink robot that rides the machine of enemies 14 and 15 | likely |
| `13` | `update_carried_flyer` |  | spawned by item 09 (a carrier that slides sideways), sits inside it, then turns itself into type 0A with param 1 | sure of behaviour |
| `14` | `update_hopping_mech` |  | picture: big grey-red machine head; made by enemy 12 (stage 1); params 0 body of the first machine, 2 body of a machine the pilot calls later, 4 core with $1E health, 6 front cover; hops, stomps, shoots scrap, sheds parts | sure of behaviour, name descriptive |
| `15` | `update_hopping_mech_part` |  | made by enemy 14; params 0 to $0A are parts that trail the body, $0C the rear cover | sure of behaviour |
| `16` | `update_garakuta_robot` | 1, 10, 11 | picture: robot on a spiked wheel; loses its outer layers and calls scrap back to rebuild them; stages 1,10,11 | likely (official name) |
| `17` | `update_croak_hopper` | 2 | picture: big green robot frog, stage 2; spits three shots, acts by the weather | sure |
| `18` | `update_croak_baby` |  | picture: small frog on the back of 17; hops off and lands back on | sure |
| `19` | `update_fishern` | 3, 10 | picture: fish with a sword nose, stages 3 and 10; swims, veers at the player, turns | likely (official name) |
| `1A` | `update_sole_solar` | 2 | picture: leafy head on a pole, stage 2; charges faster in the sun, will not wake in rain | likely (official name) |
| `1B` | `update_bar_waying` | 0, 4 | stages 0 and 4; sits on ceiling or floor and pushes out a bar when the player is near (same type, param 4); sliding needs param low nibble 0, which no stage uses | likely (official name) |
| `1C` | `update_rising_lift` | 2 | stage 2: param 0 moves the back layer up and spawns five platforms (params 1-5) that carry the player up and wrap round | likely |
| `1D` | `update_crystal_snail` | 6, 12 | boss of stage 6, spins in a shell, slows time | sure |
| `1E` | `update_bubble_crab` | 3, 12 | picture and stage 3; param 2 is its bubble shield (crab_shield) | sure |
| `1F` | `update_wall_glider` | 4 | stage 4: glides down between walls, clings, shoots enemy shot 0E, hops on landing; lights the gas vents. Picture shows no sprite | sure of behaviour, name descriptive |
| `20` | `update_weather_crystal` | 2 | picture: purple crystal ball, stage 2; changes colour with the weapon that hits it | likely (official name) |
| `21` | `update_sky_farmer` | 2 | stage 2: flies back and forth and drops seeds that grow into plants; ending name Sky Farmer. Picture shows no sprite | likely |
| `22` | `update_ramming_jet` | 4 | picture: blue flying machine with thrusters, stage 4; lines up with the player's height and rams; can be ridden | sure of behaviour, name descriptive (official name unknown) |
| `23` | `update_wire_sponge` | 2, 12 | stages 2 and 12; chain, seeds, lightning; win gives Strike Chain | sure |
| `24` | `update_sky_farmer_seed` |  | carried under 21, falls, breaks and becomes type 27 or 28 | likely |
| `25` | `update_bubble_crab_drone` |  | made by Bubble Crab at $07:C8FF; rises in a bubble to the water level, then flies at the player | likely |
| `26` | `enemy_type_26_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `27` | `update_clinging_plant` |  | grows from seed param 0, chases and clings to the player, changes form with the weather | sure of behaviour, name descriptive |
| `28` | `update_weather_plant` |  | grows from seed param 1, buried / small / big by weather | sure of behaviour, name descriptive |
| `29` | `update_sea_canthller` | 3 | no picture of its own; steers the eight 2A parts, which draw a big fish; stage 3; follows a path and breaks walls | likely (official name) |
| `2A` | `update_sea_canthller_part` |  | picture: armoured fish head; eight parts spawned by enemy 29, stage 3; one is a search light, one launches missiles | likely |
| `2B` | `update_lightning` | 2 | stage 2: storm only, screen flash, strikes the nearest type 27 | sure |
| `2C` | `update_jet_platform` | 2, 3, 6, 9, 10 | picture: upright cylinder with exhaust; platform the player can stand on; goes up and down or side to side | sure of behaviour |
| `2D` | `update_wall_walker` | 3, 4, 5, 9, 10 | picture: round eye gun on two suction feet; flies to a wall, walks up or down, fires three shots; can also sit on a 2C | sure of behaviour (could be Slidame) |
| `2E` | `update_rising_lava` | 4 | no picture; stage 4; back layer that rises behind the player, 8 damage or $7F when deep | likely |
| `2F` | `update_ride_loid` | 6, 8 | stages 6,8; a rider who jumps to an empty ride armour, boards it and fights; with param bit 7 set starts aboard | likely |
| `30` | `update_gas_vent` | 4 | stage 4: leaks (flickers) until a type 1F touches it, then burns 90 frames and hurts | likely |
| `31` | `update_lava_column` |  | no picture; spawned by 2E; param 0 is a column that jumps out of the lava, param 1 only animates tiles | guess at what it looks like |
| `32` | `update_jelly_seeker` | 3 | picture: jellyfish, stage 3 | sure |
| `33` | `update_raider_killer` | 5 | picture: spiked green mech, stage 5; boss that gains attacks from each scan of the player | likely |
| `34` | `update_magna_centipede` | 5, 12 | stages 5 and 12; params 0 body, 1 tail, 2 pulls the player, 3 throws the player | sure |
| `35` | `update_overdrive_ostrich` | 7, 12 | stages 7 and 12; gives Sonic Slicer | sure |
| `36` | `update_agile` | 1, 2, 4, 5, 6, 7, 8 | X-Hunter, stages 1, 2 and 4 to 8; messages $1A and $1B (AGILE); params 1 and 2 are trailing images | sure |
| `37` | `update_alarm_turret` | 5 | picture: grey box X stands on, stage 5; solid until the alarm rings, then drops, opens and fires aimed shots | behaviour sure, no official name |
| `38` | `update_flame_stag` | 4, 12 | stages 4 and 12; params 0 body, 2 antler flames, 4 fire trail | sure |
| `39` | `update_sliding_block` | 5 | picture: big metal block with a red core, stage 5; slides by script and crushes the player | sure (behaviour) |
| `3A` | `update_barrier_orb` | 5, 9, 11 | picture: purple round machine behind a shell, stages 5,9,11; patrols with a front barrier that one shot removes; may be Barrier Attacker, but bank 04 gives that name to its own enemy | behaviour sure |
| `3B` | `update_cocoon` | 1, 12 | stages 1,12; hangs on a thread, swings, rolls, climbs, hatches enemy 4B; ends the stage at once if Silk Shot is already owned | sure (Morph Moth, first form) |
| `3C` | `update_wheel_gator` | 8, 12 | stages 8,12; dives, bites from below, throws wheels, drills; win gives Spin Wheel | sure |
| `3D` | `update_scanner` | 5 | picture: cross-hair that locks on to X and shows data, stage 5; each scan adds one to $1F59 | behaviour sure, no official name |
| `3E` | `update_rising_floor` | 7 | stage 7; touched from above it rumbles, rises, whites out and moves the player to a new area | sure (behaviour) |
| `3F` | `update_crawling_gunner` | 8, 11 | picture: crawling gunner in a yellow helmet, stages 8,11; patrols a ledge, stops near the player and fires | behaviour sure, official name unknown (Tiranos or Aclanda?) |
| `40` | `update_breakable_crystal` | 6 | no picture, stage 6; block drawn in the map, two sets of 8 hits break it, falls when it has no floor | likely |
| `41` | `update_alarm_block` |  | spawned by item 15, stage 5; falls in a 32 pixel column and becomes map tiles | sure |
| `42` | `update_blast_wall` | 8 | stage 8; solid wall with $20 health, opens the map and camera when it breaks | sure |
| `43` | `update_boss_scanner` |  | spawned by raider_killer; the same scan played on the boss, once per scan of the player | sure |
| `44` | `update_refleczer` | 6 | picture: purple and gold gem on a wall, stage 6; its shot bounces off walls | likely |
| `45` | `update_gator_pool` | 8, 12 | stages 8 and 12, same place as Wheel Gator; no health or touch damage; moves the liquid surface at $6B00 | sure of behaviour |
| `46` | `update_breakable_wall_46` | 7 | stage 7; crumbles in seven map changes | sure |
| `47` | `update_road_rider` | 7 | shares the ride chaser's sprite set and driving code, steers at the player, stage 7; ending name Road Riders. Picture shows no sprite | likely |
| `48` | `update_tipping_beam` | 7 | stage 7; shots tip it over, then player and vehicle can ride on it | sure of behaviour |
| `49` | `update_shield_soldier` | 1, 8, 11 | picture: green soldier with a shield, stages 1, 8 and 11; guards, throws a saw, jumps | sure of behaviour, may be the official Barrier Attacker |
| `4A` | `update_soldier_shield` |  | made by enemy 49; held in front, knocked off by hits, caught again | sure |
| `4B` | `update_flying_moth` |  | made by enemy 3B's code at $03:B29E; gives Silk Shot; hovers, swoops, colour beam. Second form of Morph Moth | sure |
| `4C` | `update_circling_drone` |  | picture: helmeted flying drone, made by enemy 53 | sure (behaviour) |
| `4D` | `update_light_capsule` | 1, 6, 7, 8, 11 | stages 1, 6, 7, 8, 11; checks wram_armour, talks through 5C, gives the part through 4E | sure |
| `4E` | `update_armour_piece` |  | gives helmet, arm (uppercut in stage $0B), body or legs | sure |
| `4F` | `update_vehicle_wall` | 6 | stage 6; breaks when the vehicle touches it | likely |
| `50` | `update_batton_bone` | 3, 6, 9, 10, 11 | picture: bat, stages 3 6 9 10 11; Batton Bone G | sure |
| `51` | `update_sliding_crystal` | 6 | picture: big green block, stage 6; slides and drops along a move list and becomes solid tiles | sure of behaviour |
| `52` | `update_falling_girder` | 7 | picture: tall girder that falls to a ramp, stage 7 | sure |
| `53` | `update_drone_launcher` | 6 | picture: purple machine marked M, stage 6; makes drones and breaks open in steps | sure (behaviour), official name unknown |
| `54` | `update_loose_block` | 5 | stage 5 floor; waits for $1F57, shakes, falls; carries the player | sure of behaviour |
| `55` | `update_searchlight` | 5 | picture: yellow disc, stage 5; catching the player starts a red alarm | sure |
| `56` | `update_serges` |  | messages $1E, $1F (SERGES), wram_hunter_state+1; params 2 platform, 4 barrier | sure |
| `57` | `update_dart_launcher` | 8, 11 | picture: low launcher on the ground, stages 8, 11 | sure (behaviour) |
| `58` | `update_dart` | 8 | picture: blue dart with a flame, stage 8 | sure (behaviour) |
| `59` | `update_agile_machine` | 11 | stage 11; param 0 core, 2 and 4 arms; defeat message $38 is "(AGILE) NO!!"; sets wram_final_stage to 3 | sure |
| `5A` | `update_violen` | 9 | messages $1C, $1D, $39 (VIOLEN), wram_hunter_state+2; param 2 is the ball | sure |
| `5B` | `update_scorpion_robot` | 2, 7, 9 | picture: low walker with a long jointed tail, stages 2 7 9; param 2 is the tail | sure (behaviour), official name unknown |
| `5C` | `update_light_hologram` |  | made by 4D, runs messages $0B-$0E and $19 (LIGHT); param 1 is the portrait beside the text | sure |
| `5D` | `update_scrap_ball` |  | made by enemy 59 ($15:F422) from flying scrap; shrinks, crosses, scaled by the Cx4 | likely |
| `5E` | `update_sigma_face` |  | made by enemy 67; Cx4 wireframe with a jaw, last fight, message $36 (SIGMA) | sure |
| `5F` | `enemy_type_5f_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `60` | `enemy_type_5f_nothing` |  | the routine is a bare rts; no stage list spawns it | sure |
| `61` | `update_hunter_tank` | 10 | stage 10 boss; body on the back layer, four guns, two extra parts, spawns enemy 63 as the pilot | likely |
| `62` | `update_rocket_platform` | 4, 6, 8, 9, 11 | picture: platform with jet flames, stages 4 6 8 9 11; dips when stood on | sure |
| `63` | `update_serges_on_tank` |  | message $3A "(SERGES) This is impossible!"; health $20; rides tank type 61. Param 2 is serges_front, a part drawn on him that follows his pose | sure |
| `64` | `update_breakable_block` | 1, 3, 10 | stages 1, 3, 10: shot until broken, then swaps the block and drops pieces | sure |
| `65` | `update_crash_roader` | 7, 9 | picture: red robot with a big wheel, stages 7 9; drives, hits a wall, bounces and turns | likely |
| `66` | `update_breakable_section` | 7 | stage 7: same, but changes a map section through $2A:A811 | sure |
| `67` | `update_sigma` | 5 | message $35 (SIGMA); dash, claw, balls, wall jump; makes 5E at the end | sure |
| `68` | `update_zero` |  | messages $31-$34 and $14 (ZERO); three shots, dash grab, floor punch | sure |
| `69` | `update_boss_intro_corner` |  | four mirrored corner pieces of the boss intro screen | sure |
| `6A` | `update_flame_jet` | 10 | stage 10: the always-burning form of 30, same box and sound; picture shows a nozzle in the wall | likely |
| `6B` | `update_ending_blast` |  | only spawned by the ending; seven jobs by parameter: flash, explosions, prop, shake, glow, palette steps, brighten | sure |
| `6C` | `update_title_logo` |  | picture: the X2 logo; slides in and turns on the title screen | sure |
| `6D` | `update_title_card_model` | 0, 6 | stages 0 and 6: Cx4 drawn shape flies in growing, shows message $15 "MEGA MAN X2 Versus X-Hunters" without a font upload, spins on two axes, fades to white | likely |
