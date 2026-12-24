#include "helpers.h"

static void (*const UPDATE_VEHICLE_HANDLERS[])(Game *) = {
    vehicle_type_00,
    vehicle_type_01,
};

static void (*const UPDATE_SPECIAL_OBJECTS_HANDLERS[])(Game *) = {
    run_armour_overlay,
};

static void (*const RUN_ITEM_TYPE_HANDLERS[])(Game *) = {
    item_type_00_nothing,
    run_weapon_energy_item,
    run_health_item,
    run_installer_block,
    run_extra_life_item,
    run_sub_tank_item,
    run_floor_hatch,
    run_door,
    run_arm_carrier,
    run_assembly_tray,
    run_lightning_tail,
    run_heart_tank_item,
    run_falling_flyer_shell,
    run_boss_teleporter,
    run_sigma_challenge,
    run_stepped_door,
    run_water_drain,
    run_door_2,
    run_sinking_platform,
    run_cocoon_thread_head,
    run_scanner_part,
    run_alarm_block_spawner,
    run_shaking_back_layer,
    run_tank_platform,
    run_hunter_meeting,
    run_scroll_down_until_text_ends,
    run_scroll_right_until_text_ends,
};

static void (*const UPDATE_EFFECTS_HANDLERS[])(Game *) = {
    effect_type_00_nothing,
    run_cf0_limb,
    run_explosion,
    run_installer_glow,
    run_mecha_arm_link,
    run_installer_frame,
    run_effect_nothing,
    run_installer_arm_segment,
    run_claw_flyer_arms,
    run_hit_spark,
    run_ready_text,
    run_player_state_flash,
    run_water_splash,
    run_cannon_smoke,
    run_death_orb,
    run_hanged_reploid_cord,
    run_particle,
    run_thrown_part,
    run_opening_back_scroll,
    effect_type_13_nothing,
    run_bike_scene,
    run_carrier_door,
    run_mech_dust,
    run_bubble,
    run_wading_ripple,
    run_weather,
    run_floating_scrap,
    run_gravity_zone,
    run_crab_water_effect,
    run_cf0_eyes,
    run_sky_farmer_top,
    run_wire_sponge_effect,
    run_water_surface,
    run_clinging_plant_weight,
    run_puff,
    run_jelly_seeker_body,
    run_ostrich_effect,
    run_rematch_marker,
    run_counted_spark,
    run_cave_glow,
    run_parallax_split,
    run_rushing_puff,
    run_message_window,
    run_debris,
    run_attached_flash,
    run_cocoon_swing_link,
    run_cocoon_climb_link,
    run_parallax_split_always,
    run_road_rider_guns,
    run_rising_puff,
    run_sandstorm,
    run_palette_zone,
    run_violen_chain_link,
    run_ride_chaser_spawner,
    run_hunter_room_opener,
    run_debris_2,
    run_tipping_beam_piece,
    run_capsule_spark,
    run_drone_flash,
    run_radar_target,
    run_loose_block_maker,
    run_hunter_icon,
    run_half_speed_layer_3,
    run_zero_scene_effect,
    run_boss_teleporter_setup,
    run_dr_cain,
    run_new_weapon_spark,
    run_opening_portrait,
    run_flyby_44,
    effect_type_45_nothing,
};

static void (*const UPDATE_SMALL_OBJECTS_HANDLERS[])(Game *) = {
    run_camera_zone,
    run_side_window,
    run_wall_opener,
    run_carrier_spawner,
    run_action_line,
    run_carrier_spawner_set,
    run_assembly_tray_maker,
    run_assembly_tray_trigger,
    small_object_type_08_nothing,
    run_effect_burst,
    run_old_boss_gate,
    run_checkpoint_line,
    run_sponge_stage_back,
    run_back_layer_switch,
    run_back_layer_switch_x,
    run_back_layer_switch_y,
    small_object_type_10_nothing,
    run_snail_stage_table,
    run_gator_stage_palette,
    run_stage_end_line,
    run_wire_sponge_spawner,
    run_section_line,
    run_section_line_2,
    run_section_line_3,
    run_section_line_4,
    run_section_line_5,
    run_section_line_6,
    run_map_part_writer,
    run_section_line_7,
    run_section_line_8,
    small_object_type_1e_nothing,
    small_object_type_1e_nothing,
    small_object_type_1e_nothing,
    small_object_type_1e_nothing,
    small_object_type_1e_nothing,
};

static void (*const RUN_SHOT_TYPE_HANDLERS[])(Game *) = {
    run_small_shot,
    run_charged_shot,
    run_radar_scan,
    run_big_charged_shot,
    run_uppercut_hit,
    run_swirling_shot,
    run_dash_shot,
    run_crystal_hunter_shot,
    run_bubble_splash_shot,
    run_silk_shot,
    run_spin_wheel_shot,
    run_sonic_slicer_shot,
    run_strike_chain_shot,
    run_magnet_mine,
    run_speed_burner,
    run_giga_crush_hit,
    run_slow_time,
    run_bubble_splash_shield,
    run_silk_shield,
    run_charged_spin_wheel_shot,
    run_charged_slicer,
    run_charged_chain,
    run_charged_magnet_mine,
    run_charged_speed_burner,
    run_silk_shot,
    run_ride_armour_punch_hit,
    run_ride_armour_punch_hit_2,
    run_silk_shot,
    run_silk_shot,
    run_spiral_shot,
    run_silk_shot,
    run_silk_shield,
    run_silk_shield,
    run_silk_shield,
    run_silk_shield,
    run_speed_burner,
    run_ride_chaser_shot,
    run_ride_chaser_ram_hit,
};

static void (*const RUN_SHOT_EFFECT_TYPE_HANDLERS[])(Game *) = {
    run_giga_crush_particle,
    run_charge_sparkle,
    run_sonic_slicer_trail,
    run_strike_chain_link,
    run_silk_shot_leaf,
    run_shot_1d_trail,
    run_speed_burner_effect,
    run_spin_wheel_sparks,
    run_debris_3,
    run_uppercut_spark,
    run_particle_2,
};

static void (*const RUN_ENEMY_SHOT_TYPE_HANDLERS[])(Game *) = {
    run_cannon_ball,
    run_cannon_ball,
    run_homing_missile,
    run_lobbed_shell,
    run_garakuta_scrap,
    run_timed_ball_shot,
    run_mech_scrap_shot,
    run_straight_blast,
    run_seeker_missile,
    run_crab_bubble,
    run_shaft_drifter,
    run_snail_crystal,
    run_enemy_slow_time,
    run_snail_shell,
    run_aimed_shot,
    run_lava_drop,
    run_wire_sponge_shot,
    run_fan_shot,
    run_drifting_bomb,
    run_sea_canthller_missile,
    run_centipede_tail_shot,
    run_raider_killer_shot,
    run_centipede_blade,
    run_ostrich_slicer,
    run_agile_wave,
    run_fishern_push,
    run_stag_flame,
    run_alarm_turret_shot,
    run_crawling_gunner_shot,
    run_refleczer_shot,
    run_bouncing_bomb,
    run_wheel_gator_shot,
    run_shield_soldier_saw,
    run_ride_loid_shot,
    run_moth_junk,
    run_moth_dust,
    run_drone_shot,
    run_serges_mine,
    run_serges_spin_shot,
    run_serges_dropped_object,
    run_violen_bullet,
    run_scorpion_shot,
    run_agile_shot,
    run_serges_tank_shot,
    run_enemy_orb,
    run_beam_hit_area,
    run_zero_shot,
    run_sigma_image,
    run_sigma_shot,
    enemy_shot_type_31_nothing,
    enemy_shot_type_31_nothing,
};

static void (*const RUN_ENEMY_TYPE_HANDLERS[])(Game *) = {
    enemy_type_00_nothing,
    run_reaching_chain,
    run_animated_tiles,
    enemy_type_03_nothing,
    run_installer,
    run_mecha_arm,
    run_installer_arm,
    run_mecha_arm_claw,
    run_chop_register,
    run_scriver,
    run_claw_flyer,
    run_scrambler,
    run_cannon_driver,
    enemy_type_0d_nothing,
    run_cf0,
    run_cf0_limb_end,
    run_bobbing_dasher,
    run_hanged_reploid,
    run_hopping_mech_pilot,
    run_carried_flyer,
    run_hopping_mech,
    run_hopping_mech_part,
    run_garakuta_robot,
    run_croak_hopper,
    run_croak_baby,
    run_fishern,
    run_sole_solar,
    run_bar_waying,
    run_rising_lift,
    run_crystal_snail,
    run_bubble_crab,
    run_wall_glider,
    run_weather_crystal,
    run_sky_farmer,
    run_ramming_jet,
    run_wire_sponge,
    run_sky_farmer_seed,
    run_bubble_crab_drone,
    enemy_type_26_nothing,
    run_clinging_plant,
    run_weather_plant,
    run_sea_canthller,
    run_sea_canthller_part,
    run_lightning,
    run_jet_platform,
    run_wall_walker,
    run_rising_lava,
    run_ride_loid,
    run_gas_vent,
    run_lava_column,
    run_jelly_seeker,
    run_raider_killer,
    run_magna_centipede,
    run_overdrive_ostrich,
    run_agile,
    run_alarm_turret,
    run_flame_stag,
    run_sliding_block,
    run_barrier_orb,
    run_cocoon,
    run_wheel_gator,
    run_scanner,
    run_rising_floor,
    run_crawling_gunner,
    run_breakable_crystal,
    run_alarm_block,
    run_blast_wall,
    run_boss_scanner,
    run_refleczer,
    run_gator_pool,
    run_breakable_wall_46,
    run_road_rider,
    run_tipping_beam,
    run_shield_soldier,
    run_soldier_shield,
    run_flying_moth,
    run_circling_drone,
    run_light_capsule,
    run_armour_piece,
    run_vehicle_wall,
    run_batton_bone,
    run_sliding_crystal,
    run_falling_girder,
    run_drone_launcher,
    run_loose_block,
    run_searchlight,
    run_serges,
    run_dart_launcher,
    run_dart,
    run_agile_machine,
    run_violen,
    run_scorpion_robot,
    run_light_hologram,
    run_scrap_ball,
    run_sigma_face,
    enemy_type_5f_nothing,
    enemy_type_5f_nothing,
    run_hunter_tank,
    run_rocket_platform,
    run_serges_on_tank,
    run_breakable_block,
    run_crash_roader,
    run_breakable_section,
    run_sigma,
    run_zero,
    run_boss_intro_corner,
    run_flame_jet,
    run_ending_blast,
    run_title_logo_object,
    run_title_card_model,
};

#define SLOT_FUNCTIONS 0x22u
#define VEHICLE_PAGE 0x0CC8u
#define RUNS_WHEN_FROZEN 0x80u

#define COUNT(table) (sizeof(table) / sizeof((table)[0]))

typedef void (*Handler)(Game *);

typedef struct {
    uint16_t first;
    uint16_t end;
    uint16_t size;
} List;

static const List SPECIAL_OBJECTS = {0x0AE8u, 0x0B48u, 0x20u};
static const List SHOT_EFFECTS = {0x0B48u, 0x0CC8u, 0x20u};
static const List SHOTS = {0x10D8u, 0x1318u, 0x40u};
static const List ENEMY_SHOTS = {0x1318u, 0x1518u, 0x40u};
static const List ENEMIES = {0x0D18u, 0x10D8u, 0x40u};
static const List ITEMS = {0x1518u, 0x1818u, 0x30u};
static const List EFFECTS = {0x1818u, 0x1D18u, 0x20u};
static const List SMALL_OBJECTS = {0x1D18u, 0x1E18u, 0x10u};

static void dispatch(Game *g, const Handler *table, size_t count) {
    uint8_t index = (uint8_t)(obj8(g, OBJ_TYPE) * 2u);
    g->c = (obj8(g, OBJ_TYPE) & 0x80u) != 0u;
    g->x = index;
    set_a8(g, index);
    if (index / 2u < count) {
        table[index / 2u](g);
    }
}

#define DISPATCH(g, table) dispatch(g, table, COUNT(table))

static void wake(Game *g) {
    set_obj8(g, OBJ_VISIBLE, obj8(g, OBJ_VISIBLE) & (uint8_t)~RUNS_WHEN_FROZEN);
}

static bool next_slot(Game *g, List list) {
    g->a = (uint16_t)(g->dp + list.size);
    if (g->a < list.end) {
        g->dp = g->a;
        return true;
    }
    return false;
}

static void begin(Game *g, List list) {
    g->dp = list.first;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(run_item_type) {
    wake(g);
    DISPATCH(g, RUN_ITEM_TYPE_HANDLERS);
}

ROUTINE(run_shot_type) {
    wake(g);
    DISPATCH(g, RUN_SHOT_TYPE_HANDLERS);
}

ROUTINE(run_shot_effect_type) {
    wake(g);
    DISPATCH(g, RUN_SHOT_EFFECT_TYPE_HANDLERS);
}

ROUTINE(run_enemy_shot_type) {
    wake(g);
    DISPATCH(g, RUN_ENEMY_SHOT_TYPE_HANDLERS);
}

ROUTINE(run_enemy_type) {
    wake(g);
    DISPATCH(g, RUN_ENEMY_TYPE_HANDLERS);
}

static void keep_position(Game *g) {
    set_obj16(g, SLOT_FUNCTIONS, obj16(g, OBJ_X));
    set_obj16(g, SLOT_FUNCTIONS + 2u, obj16(g, OBJ_Y));
}

ROUTINE(run_item) {
    keep_position(g);
    run_item_type(g);
}

ROUTINE(run_shot) {
    keep_position(g);
    run_shot_type(g);
}

ROUTINE(run_enemy_shot) {
    keep_position(g);
    run_enemy_shot_type(g);
}

ROUTINE(run_enemy) {
    keep_position(g);
    run_enemy_type(g);
}

static void walk_freezable(Game *g, List list, uint32_t freeze, bool frozen, Handler run, Handler run_type, Handler draw) {
    begin(g, list);
    do {
        uint8_t active = obj8(g, OBJ_ACTIVE);
        set_a8(g, active);
        if (active != 0u) {
            if (!frozen) {
                run(g);
            } else if (active & 0x80u) {
                run_type(g);
            } else if (obj8(g, OBJ_VISIBLE) & 0x80u) {
                draw(g);
            }
        }
        frozen = ram8(g, freeze) != 0u;
        set_a8(g, ram8(g, freeze));
    } while (next_slot(g, list));
}

ROUTINE(update_items) {
    walk_freezable(g, ITEMS, WRAM_FREEZE_ITEMS, false, run_item, run_item_type, draw_near_screen);
}

ROUTINE(draw_frozen_items) {
    walk_freezable(g, ITEMS, WRAM_FREEZE_ITEMS, true, run_item, run_item_type, draw_near_screen);
}

ROUTINE(update_shots) {
    walk_freezable(g, SHOTS, WRAM_FREEZE_SHOTS, false, run_shot, run_shot_type, draw_on_screen);
}

ROUTINE(draw_frozen_shots) {
    walk_freezable(g, SHOTS, WRAM_FREEZE_SHOTS, true, run_shot, run_shot_type, draw_on_screen);
}

ROUTINE(update_enemy_shots) {
    walk_freezable(g, ENEMY_SHOTS, WRAM_FREEZE_ENEMY_SHOTS, false, run_enemy_shot, run_enemy_shot_type, draw_on_screen);
}

ROUTINE(draw_frozen_enemy_shots) {
    walk_freezable(g, ENEMY_SHOTS, WRAM_FREEZE_ENEMY_SHOTS, true, run_enemy_shot, run_enemy_shot_type, draw_on_screen);
}

ROUTINE(update_enemies) {
    walk_freezable(g, ENEMIES, WRAM_FREEZE_ENEMIES, false, run_enemy, run_enemy_type, draw_near_screen);
}

ROUTINE(draw_frozen_enemies) {
    walk_freezable(g, ENEMIES, WRAM_FREEZE_ENEMIES, true, run_enemy, run_enemy_type, draw_near_screen);
}

ROUTINE(update_enemies_long) {
    uint16_t page = g->dp;
    update_enemies(g);
    g->dp = page;
}

ROUTINE(update_special_objects) {
    begin(g, SPECIAL_OBJECTS);
    do {
        set_a8(g, obj8(g, OBJ_ACTIVE));
        if (obj8(g, OBJ_ACTIVE) != 0u) {
            DISPATCH(g, UPDATE_SPECIAL_OBJECTS_HANDLERS);
        }
    } while (next_slot(g, SPECIAL_OBJECTS));
}

ROUTINE(update_effects) {
    begin(g, EFFECTS);
    do {
        set_a8(g, obj8(g, OBJ_ACTIVE));
        if (obj8(g, OBJ_ACTIVE) != 0u) {
            wake(g);
            DISPATCH(g, UPDATE_EFFECTS_HANDLERS);
        }
    } while (next_slot(g, EFFECTS));
}

ROUTINE(draw_frozen_effects) {
    begin(g, EFFECTS);
    do {
        uint8_t active = obj8(g, OBJ_ACTIVE);
        set_a8(g, active);
        if (active & 0x80u) {
            wake(g);
            DISPATCH(g, UPDATE_EFFECTS_HANDLERS);
        } else if (active != 0u && (obj8(g, OBJ_VISIBLE) & 0x80u)) {
            draw_on_screen(g);
        }
    } while (next_slot(g, EFFECTS));
}

ROUTINE(update_small_objects) {
    begin(g, SMALL_OBJECTS);
    do {
        set_a8(g, obj8(g, OBJ_ACTIVE));
        if (obj8(g, OBJ_ACTIVE) != 0u) {
            DISPATCH(g, UPDATE_SMALL_OBJECTS_HANDLERS);
        }
    } while (next_slot(g, SMALL_OBJECTS));
}

ROUTINE(draw_frozen_small_objects) {
    begin(g, SMALL_OBJECTS);
    do {
        set_a8(g, obj8(g, OBJ_ACTIVE));
        if (obj8(g, OBJ_ACTIVE) & 0x80u) {
            DISPATCH(g, UPDATE_SMALL_OBJECTS_HANDLERS);
        }
    } while (next_slot(g, SMALL_OBJECTS));
}

ROUTINE(update_shot_effects) {
    begin(g, SHOT_EFFECTS);
    do {
        set_a8(g, obj8(g, OBJ_ACTIVE));
        if (obj8(g, OBJ_ACTIVE) != 0u) {
            run_shot_effect_type(g);
        }
    } while (next_slot(g, SHOT_EFFECTS));
}

ROUTINE(draw_frozen_shot_effects) {
    begin(g, SHOT_EFFECTS);
    do {
        uint8_t active = obj8(g, OBJ_ACTIVE);
        set_a8(g, active);
        if (active & 0x80u) {
            run_shot_effect_type(g);
        } else if (active != 0u && (obj8(g, OBJ_VISIBLE) & 0x80u)) {
            draw_on_screen(g);
        }
    } while (next_slot(g, SHOT_EFFECTS));
}

static void run_vehicle_list(Game *g, bool draw) {
    g->x &= 0xFFu;
    set_a8(g, ram8(g, WRAM_VEHICLE_ACTIVE));
    if (ram8(g, WRAM_VEHICLE_ACTIVE) == 0u) {
        return;
    }
    g->dp = VEHICLE_PAGE;
    if (!draw) {
        DISPATCH(g, UPDATE_VEHICLE_HANDLERS);
    } else if (obj8(g, OBJ_VISIBLE) & 0x80u) {
        draw_on_screen(g);
    }
}

ROUTINE(update_vehicle) {
    run_vehicle_list(g, false);
}

ROUTINE(draw_frozen_vehicle) {
    run_vehicle_list(g, true);
}

ROUTINE(vehicle_type_00) {
    update_ride_armour(g);
}

ROUTINE(vehicle_type_01) {
    update_ride_chaser(g);
}

ROUTINE(move_back_layer_with_object) {
    uint16_t object = ram16(g, WRAM_BACK_LAYER_OBJECT);
    if (object != 0u) {
        set_ram16(g, WRAM_BACK_LAYER_X, (uint16_t)(ram16(g, (uint16_t)(object + 0x12u)) + ram16(g, WRAM_CAMERA_X) - ram16(g, (uint16_t)(object + OBJ_X))));
        g->a = (uint16_t)(ram16(g, (uint16_t)(object + 0x14u)) + ram16(g, WRAM_CAMERA_Y) - ram16(g, (uint16_t)(object + OBJ_Y)));
        set_ram16(g, WRAM_BACK_LAYER_Y, g->a);
        set_ram16(g, WRAM_BACK_LAYER_OBJECT, 0u);
    }
    g->x = object & 0xFFu;
    g->y &= 0xFFu;
}

static bool frozen(Game *g, uint32_t freeze) {
    g->x = ram8(g, freeze);
    return g->x != 0u;
}

static void shots_and_effects(Game *g) {
    if (frozen(g, WRAM_FREEZE_SHOTS)) {
        draw_frozen_shots(g);
    } else {
        update_shots(g);
    }
    if (frozen(g, WRAM_FREEZE_SHOTS)) {
        draw_frozen_shot_effects(g);
    } else {
        update_shot_effects(g);
    }
}

static void run_frame(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (!frozen(g, WRAM_FREEZE_CAMERA)) {
        set_ram16(g, WRAM_PLAYER_LAST_X, ram16(g, WRAM_PLAYER_X));
        set_ram16(g, WRAM_PLAYER_LAST_Y, ram16(g, WRAM_PLAYER_Y));
    }
    add_ram8(g, WRAM_FRAME_COUNTER, 1);
    set_ram8(g, WRAM_RIDE_ARMOUR_PUNCHING, 0u);
    if (frozen(g, WRAM_FREEZE_ENEMIES)) {
        draw_frozen_vehicle(g);
    } else {
        update_vehicle(g);
    }
    if (!frozen(g, WRAM_FREEZE_PLAYER)) {
        update_player(g);
    }
    set_ram8(g, WRAM_PLAYER_CONTACT, 0u);
    bool after = ram8(g, WRAM_SHOTS_AFTER_ENEMIES) != 0u;
    if (!after) {
        shots_and_effects(g);
    }
    if (frozen(g, WRAM_FREEZE_ENEMY_SHOTS)) {
        draw_frozen_enemy_shots(g);
    } else {
        update_enemy_shots(g);
    }
    if (frozen(g, WRAM_FREEZE_ITEMS)) {
        draw_frozen_items(g);
    } else {
        update_items(g);
    }
    if (frozen(g, WRAM_FREEZE_ENEMIES)) {
        draw_frozen_enemies(g);
    } else {
        update_enemies(g);
    }
    if (ram8(g, WRAM_SHOTS_AFTER_ENEMIES) != 0u) {
        shots_and_effects(g);
    }
    set_a8(g, 0x80u);
    set_ram8(g, WRAM_PLAYER_COLLISION_PASS, 0x80u);
    if (!frozen(g, WRAM_FREEZE_CAMERA)) {
        player_collide(g);
    }
    set_ram8(g, WRAM_PLAYER_COLLISION_PASS, 0u);
    if (!frozen(g, WRAM_FREEZE_CAMERA)) {
        update_camera(g);
        move_back_layer_with_object(g);
        update_back_layer(g);
    }
    if (frozen(g, WRAM_FREEZE_EFFECTS)) {
        draw_frozen_effects(g);
    } else {
        update_effects(g);
    }
    if (frozen(g, WRAM_FREEZE_SMALL_OBJECTS)) {
        draw_frozen_small_objects(g);
    } else {
        update_small_objects(g);
    }
    update_special_objects(g);
}

ROUTINE(update_objects) {
    uint16_t page = g->dp;
    bool carry = g->c;
    bool zero = g->z;
    bool negative = g->n;
    bool overflow = g->v;
    run_frame(g);
    g->dp = page;
    g->c = carry;
    g->z = zero;
    g->n = negative;
    g->v = overflow;
}

ROUTINE(update_objects_long) {
    update_objects(g);
}
