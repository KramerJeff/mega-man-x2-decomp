#include "common.h"

#define PLAYER_PAGE 0x09D8u
#define PLAYER_GROUP 0x10u
#define PLAYER_UNUSED_FRAME 0x19u
#define FRAME_UPLOAD_REQUEST 0x0CD8u
#define PAD_Y_HELD 0x4000u
#define TILE_SPIKES 0x3Eu
#define TILE_DEADLY 0x3Fu
#define TILE_NO_SLIDE 0x36u
#define TILE_LADDER_TOP 0x13u
#define SPEED_RUN_DASH 0x0375u
#define SPEED_RUN_PLAIN 0x0178u
#define SPEED_TERMINAL 0xFA80u
#define SOUND_JUMP 8u
#define SOUND_LAND 9u
#define SOUND_DASH 0x0Au
#define SOUND_SLIDE 0x12u
#define BODY_ARMOUR_BIT 0x04u

static void next_step(Game *g) {
    set_obj8(g, PLAYER_STEP, 2u);
}

static void set_hitbox_and_tiles(Game *g, uint32_t hitbox) {
    set_obj16(g, PLAYER_HITBOX, (uint16_t)hitbox);
    set_obj16(g, PLAYER_TILE_SET, (uint16_t)PLAYER_TILES);
}

static void to_stand_facing_on(Game *g) {
    set_obj8(g, PLAYER_NEXT_FACING, 0u);
    player_to_stand(g);
}

static bool ceiling_is_clear(Game *g) {
    check_ceiling(g);
    return !g->c;
}

static bool jumps(Game *g) {
    return pressed(g, PAD_JUMP) && ceiling_is_clear(g);
}

static bool grabs_ladder(Game *g) {
    if (!held(g, PAD_UP)) {
        return false;
    }
    check_ladder(g);
    if (!g->z) {
        return false;
    }
    set_obj8(g, PLAYER_TIMER, 0x2Au);
    player_to_ladder(g);
    return true;
}

static uint8_t probe(Game *g, uint8_t across, uint8_t down) {
    set_obj8(g, PLAYER_PROBE_X, across);
    set_obj8(g, PLAYER_PROBE_Y, down);
    player_probe(g);
    return (uint8_t)g->a;
}

static void hurt_by_spikes(Game *g) {
    set_obj8(g, PLAYER_DAMAGE, 2u);
    damage_player_knockback(g);
}

static void kick_off_contact(Game *g) {
    g->y = obj8(g, PLAYER_CONTACT) & 0x40u;
    set_obj8(g, PLAYER_WALL_KICK_KIND, 1u);
    player_to_wall_kick(g);
}

static bool kick_off_wall(Game *g) {
    uint8_t tile;
    check_walls(g);
    if (!g->c) {
        return false;
    }
    tile = (uint8_t)g->a;
    if ((tile == TILE_SPIKES || tile == TILE_DEADLY) && obj8(g, PLAYER_HURT_OFF) == 0u) {
        if (tile == TILE_SPIKES) {
            hurt_by_spikes(g);
        } else {
            player_to_death(g);
        }
    } else {
        player_to_wall_kick(g);
    }
    return true;
}

static void fire_on_the_move(Game *g, uint8_t pose) {
    if (wants_shot(g)) {
        shoot_on_move(g, pose);
    }
}

static void fire_in_place(Game *g, uint8_t pose) {
    if (wants_shot(g)) {
        shoot_in_place(g, pose);
    }
}

static void fall_no_faster(Game *g, uint16_t fastest) {
    if (((uint16_t)(fastest - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, PLAYER_Y_SPEED, fastest);
    }
}

static void stop_y_speed(Game *g) {
    set_obj16(g, PLAYER_Y_SPEED, 0u);
}

ROUTINE(update_player) {
    uint16_t page = g->dp;
    uint16_t scene;
    g->dp = PLAYER_PAGE;
    slope_to_facing_frame(g);
    set_obj8(g, PLAYER_SLOPE, (uint8_t)g->a);
    set_obj8(g, PLAYER_SOLID_SIDES, (uint8_t)(obj8(g, PLAYER_TERRAIN_TOUCH) | obj8(g, PLAYER_CONTACT)));
    set_obj8(g, PLAYER_HURT_OFF, (uint8_t)(ram8(g, WRAM_BOSS_BEATEN) | obj8(g, PLAYER_INVULNERABLE)
        | obj8(g, PLAYER_CONTACT_IMMUNE)));
    set_water_gravity(g);
    check_water_tile(g);
    spawn_drips(g);
    set_obj16(g, PLAYER_PAD_PRESSED_COPY, obj16(g, PLAYER_PAD_PRESSED));
    scene = (uint16_t)(obj16(g, PLAYER_SCENE_PAD_HELD) | obj16(g, PLAYER_SCENE_PAD_PRESSED));
    if (scene & PAD_Y_HELD) {
        set_obj16(g, PLAYER_PAD_HELD, (uint16_t)(obj16(g, PLAYER_PAD_HELD) & ~PAD_Y_HELD));
        set_obj16(g, PLAYER_PAD_PRESSED, (uint16_t)(obj16(g, PLAYER_PAD_PRESSED) & ~PAD_Y_HELD));
        set_obj16(g, PLAYER_PAD_PRESSED_COPY, (uint16_t)(obj16(g, PLAYER_PAD_PRESSED_COPY) & ~PAD_Y_HELD));
    }
    set_obj16(g, PLAYER_PAD_HELD, (uint16_t)(obj16(g, PLAYER_PAD_HELD) | obj16(g, PLAYER_SCENE_PAD_HELD)));
    set_obj16(g, PLAYER_PAD_PRESSED, (uint16_t)(obj16(g, PLAYER_PAD_PRESSED) | obj16(g, PLAYER_SCENE_PAD_PRESSED)));
    switch_weapon(g);
    hold_fire_for_strike_chain(g);
    repeat_fire_bubble_splash(g);
    fire_silk_shot_ring(g);
    g->x = obj8(g, PLAYER_STATE);
    switch (g->x) {
    case 0u: player_start(g); break;
    case 2u: player_run(g); break;
    default: break;
    }
    check_water_line(g);
    if (obj8(g, PLAYER_SCENE_HOLD) == 0u) {
        slow_push(g);
        apply_push(g);
    }
    set_obj16(g, PLAYER_SCENE_PAD_HELD, 0u);
    set_obj16(g, PLAYER_SCENE_PAD_PRESSED, 0u);
    set_obj8(g, PLAYER_CONTACT, 0u);
    set_obj8(g, PLAYER_LAST_SLOPE, obj8(g, PLAYER_SLOPE));
    spawn_breath(g);
    if ((ram8(g, FRAME_UPLOAD_REQUEST) & 0x40u) != 0u
        || (obj8(g, PLAYER_FRAME) & 0x7Fu) != obj8(g, PLAYER_LOADED_FRAME)) {
        load_frame_tiles(g);
    }
    set_obj8(g, PLAYER_LOADED_FRAME, (uint8_t)(obj8(g, PLAYER_FRAME) & 0x7Fu));
    clear_bits(g, PLAYER_SHOT_FLAGS, 0x08u);
    set_obj8(g, PLAYER_UNUSED_FRAME, 0u);
    set_obj8(g, PLAYER_ATTR, (uint8_t)((obj8(g, PLAYER_ATTR) & 0x0Fu) | obj8(g, PLAYER_LOOK)
        | obj8(g, PLAYER_FACING)));
    g->dp = page;
}

static void enter_with_anim(Game *g, uint8_t state, uint8_t anim) {
    enter_state(g, state);
    set_anim_here(g, anim);
}

static bool begin_scripted_stage(Game *g) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    uint8_t checkpoint = ram8(g, WRAM_CHECKPOINT);
    if ((stage == 6u && checkpoint == 4u) || (stage == 5u && checkpoint == 6u)) {
        player_to_no_state(g);
        return false;
    }
    if (stage == 5u && checkpoint == 5u) {
        enter_with_anim(g, 0x60u, 0x52u);
    }
    if ((ram8(g, WRAM_STAGE) | ram8(g, WRAM_CHECKPOINT)) == 0u) {
        set_obj8(g, PLAYER_SUB_STATE, 0x5Au);
        set_ram8(g, WRAM_PAUSE_OFF, 0x5Au);
    }
    if (ram8(g, WRAM_STAGE) == 0u) {
        checkpoint = ram8(g, WRAM_CHECKPOINT);
        if (checkpoint == 4u || checkpoint == 5u) {
            player_to_no_state(g);
            return false;
        }
        if (checkpoint == 3u) {
            set_obj8(g, PLAYER_SUB_STATE, 0x62u);
        }
    }
    return true;
}

ROUTINE(player_start) {
    set_obj8(g, PLAYER_TILE_BASE, 0u);
    set_obj8(g, PLAYER_LOW_HEALTH_POSE, 0u);
    set_obj8(g, PLAYER_GROUP, 0xFFu);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_obj8(g, PLAYER_REPEAT_FIRE_TIMER, 4u);
    set_obj8(g, PLAYER_X_SUB, 0u);
    set_obj8(g, PLAYER_Y_SUB, 0u);
    set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x49u);
    set_obj8(g, PLAYER_STATE, 2u);
    set_obj8(g, PLAYER_SUB_STATE, 0x22u);
    set_anim_here(g, 0x6Fu);
    if (ram8(g, WRAM_STAGE) == 7u && ram8(g, WRAM_CHECKPOINT) == 4u) {
        set_ram16(g, WRAM_CAMERA_WINDOW_RIGHT, 0x0120u);
        enter_state(g, 0x64u);
    }
    if (ram8(g, WRAM_FINAL_STAGE) == 5u) {
        enter_with_anim(g, 0x44u, 0x52u);
    }
    if (!begin_scripted_stage(g)) {
        return;
    }
    set_obj8(g, PLAYER_ATTR, 2u);
    g->x = ram8(g, WRAM_STAGE);
    set_obj8(g, PLAYER_LOOK, rom8(g, HEART_TANK_START_LOOK + g->x));
    set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
    set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
    set_obj8(g, PLAYER_LAST_SLOPE, 0xFFu);
    set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 0u);
    set_a8(g, (uint8_t)(ram8(g, WRAM_STAGE) << 2));
    g->x = g->a & 0xFFu;
    place_player_at_checkpoint(g);
    set_obj16(g, PLAYER_PUSH_X_SPEED, 0u);
    set_obj16(g, PLAYER_LAST_X, obj16(g, PLAYER_X));
    set_obj16(g, PLAYER_LAST_Y, obj16(g, PLAYER_Y));
    set_obj16(g, PLAYER_HITBOX, (uint16_t)PLAYER_HITBOX_LOW);
    set_obj16(g, PLAYER_MAX_FALL_SPEED, SPEED_TERMINAL);
    set_obj16(g, PLAYER_SLOPE_PUSH, 0u);
    set_obj16(g, PLAYER_TILE_SET, (uint16_t)PLAYER_TILES);
    set_obj8(g, PLAYER_VISIBLE, (uint8_t)(obj8(g, PLAYER_VISIBLE) + 1u));
    set_obj8(g, PLAYER_INVULNERABLE, 0u);
    set_obj8(g, PLAYER_CONTACT_IMMUNE, 0u);
    set_obj8(g, PLAYER_HURT_OFF, 0u);
    set_obj8(g, PLAYER_COMBO_STEP, 0u);
    set_obj8(g, PLAYER_COMBO_TIMER, 0u);
    set_obj8(g, PLAYER_WEAPON_WAIT, 0u);
    set_obj8(g, PLAYER_SHOT_LIMIT, 3u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 8u);
    start_armour_sprites(g);
}

static void blink_after_hurt(Game *g) {
    uint8_t timer = obj8(g, PLAYER_BLINK_TIMER);
    if (timer == 0u) {
        return;
    }
    set_obj8(g, PLAYER_VISIBLE, (uint8_t)(timer & 1u));
    if (obj8(g, PLAYER_SUB_STATE) != 0x18u && count_down(g, PLAYER_BLINK_TIMER) == 0u) {
        set_obj8(g, PLAYER_VISIBLE, 1u);
        set_obj8(g, PLAYER_INVULNERABLE, 0u);
    }
}

static void take_forced_state(Game *g) {
    uint8_t forced = obj8(g, PLAYER_FORCED_STATE);
    if ((forced & 0x80u) == 0u) {
        return;
    }
    check_forced_state(g);
    if (g->z) {
        return;
    }
    enter_state(g, (uint8_t)(obj8(g, PLAYER_FORCED_STATE) & 0x7Fu));
    if (obj8(g, PLAYER_SCENE_FLAGS) & 0x80u) {
        clear_bits(g, PLAYER_SCENE_FLAGS, 0x80u);
        set_obj8(g, PLAYER_STEP, obj8(g, PLAYER_FORCED_STEP));
    }
    set_obj8(g, PLAYER_FORCED_STATE, 0u);
}

static void run_state(Game *g) {
    switch (g->x) {
    case 0x00u: player_stand(g); break;
    case 0x02u: player_walk_start(g); break;
    case 0x04u: player_walk(g); break;
    case 0x06u: player_jump(g); break;
    case 0x08u: player_fall(g); break;
    case 0x0Au: player_land(g); break;
    case 0x0Cu: player_die(g); break;
    case 0x0Eu: player_hurt(g); break;
    case 0x10u: player_wall_kick(g); break;
    case 0x12u: player_wall_slide(g); break;
    case 0x14u: player_dash(g); break;
    case 0x16u: player_held_still(g); break;
    case 0x18u: player_no_state(g); break;
    case 0x1Au: player_leave_stage(g); break;
    case 0x1Cu: player_grabbed(g); break;
    case 0x1Eu: player_scene_wait(g); break;
    case 0x20u: player_dash_end(g); break;
    case 0x22u: player_arrive(g); break;
    case 0x24u: player_ladder_grab(g); break;
    case 0x26u: player_ladder_climb_off(g); break;
    case 0x28u: player_ladder_climb_down(g); break;
    case 0x2Au: player_ladder(g); break;
    case 0x2Cu: player_scene_anim(g); break;
    case 0x2Eu: player_no_state_2e(g); break;
    case 0x30u: player_no_state_30(g); break;
    case 0x32u: player_no_state_32(g); break;
    case 0x34u: player_teleport_out(g); break;
    case 0x36u: player_no_state_36(g); break;
    case 0x38u: player_weapon_pose(g); break;
    case 0x3Au: player_scene_walk(g); break;
    case 0x3Cu: player_no_state_3c(g); break;
    case 0x3Eu: player_no_state_3e(g); break;
    case 0x40u: player_new_power(g); break;
    case 0x42u: player_uppercut(g); break;
    case 0x44u: player_ending_walk(g); break;
    case 0x46u: player_scene_wait(g); break;
    case 0x48u: player_water_jump(g); break;
    case 0x4Au: player_first_shot(g); break;
    case 0x4Cu: player_second_shot(g); break;
    case 0x4Eu: player_air_first_shot(g); break;
    case 0x50u: player_air_second_shot(g); break;
    case 0x52u: player_no_state_52(g); break;
    case 0x54u: player_air_dash(g); break;
    case 0x56u: player_air_dash_end(g); break;
    case 0x58u: player_giga_crush(g); break;
    case 0x5Au: player_bike_arrive(g); break;
    case 0x5Cu: player_flame_dash(g); break;
    case 0x5Eu: player_flame_air_dash(g); break;
    case 0x60u: player_blink(g); break;
    case 0x62u: player_bike_opening(g); break;
    case 0x64u: player_bike_ending(g); break;
    default: break;
    }
}

ROUTINE(player_run) {
    uint8_t ending = ram8(g, WRAM_STAGE_END);
    if (ending != 0u && ending < 0x80u && obj8(g, PLAYER_SUB_STATE) != 0x1Au && obj8(g, PLAYER_HEALTH) != 0u) {
        player_to_leave_stage(g);
        return;
    }
    blink_after_hurt(g);
    if (obj8(g, PLAYER_WALL_DASH_TIMER) != 0u) {
        count_down(g, PLAYER_WALL_DASH_TIMER);
    }
    check_combo_input(g);
    update_charge(g);
    check_combo_flag(g);
    check_dash_tap(g);
    check_dash_button(g);
    check_low_health(g);
    take_forced_state(g);
    g->x = obj8(g, PLAYER_SUB_STATE);
    run_state(g);
}

ROUTINE(player_stand) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_stand_start(g); break;
    case 2u: player_stand_wait(g); break;
    default: break;
    }
}

ROUTINE(player_stand_start) {
    next_step(g);
    clear_bits(g, PLAYER_SHOT_FLAGS, 0x01u);
    clear_bits(g, PLAYER_SCENE_FLAGS, 0x10u);
    set_hitbox_and_tiles(g, PLAYER_HITBOX_LOW);
    set_state_speed(g);
    player_set_run_speed(g);
    set_armour_sprites(g);
    set_anim_here(g, (uint8_t)(obj8(g, PLAYER_SHOOT_POSE_OFFSET) + obj8(g, PLAYER_LOW_HEALTH_POSE)));
    player_stand_wait(g);
}

static bool starts_walking(Game *g) {
    read_facing(g);
    if (g->z) {
        return false;
    }
    check_wall_ahead(g);
    if (g->c) {
        return false;
    }
    enter_state(g, 2u);
    if (obj8(g, PLAYER_NEXT_FACING) == 0u) {
        return false;
    }
    enter_state(g, 4u);
    return true;
}

ROUTINE(player_stand_wait) {
    if (!on_floor(g)) {
        player_to_fall(g);
        return;
    }
    fire_in_place(g, obj8(g, PLAYER_LOW_HEALTH_POSE));
    if (jumps(g)) {
        player_to_jump(g);
        return;
    }
    if (obj8(g, PLAYER_NEXT_FACING) != 0u) {
        count_down(g, PLAYER_NEXT_FACING);
    }
    if (starts_walking(g)) {
        return;
    }
    if (held(g, PAD_DOWN) && probe(g, 0u, 0x18u) == TILE_LADDER_TOP) {
        player_to_ladder_down(g);
        return;
    }
    if (grabs_ladder(g)) {
        return;
    }
    end_pose_anim(g, (uint8_t)(0x49u + obj8(g, PLAYER_LOW_HEALTH_POSE)));
}

ROUTINE(player_walk_start) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_walk_start_begin(g); break;
    case 2u: player_walk_start_wait(g); break;
    default: break;
    }
}

ROUTINE(player_walk_start_begin) {
    next_step(g);
    set_state_speed(g);
    set_obj8(g, PLAYER_TIMER, 5u);
    posed_anim(g, 0x1Du);
    player_walk_start_wait(g);
}

ROUTINE(player_walk_start_wait) {
    fire_in_place(g, 0x1Du);
    if (jumps(g)) {
        player_to_jump(g);
        return;
    }
    if (pushes_into_wall(g)) {
        player_to_stand(g);
        return;
    }
    if (!on_floor(g)) {
        player_to_fall(g);
        return;
    }
    read_facing(g);
    if (g->z) {
        player_to_stand(g);
        return;
    }
    if (count_down(g, PLAYER_TIMER) == 0u) {
        enter_state(g, 4u);
        return;
    }
    player_move_x(g);
    end_pose_anim(g, 0x66u);
}

ROUTINE(player_walk) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_walk_begin(g); break;
    case 2u: player_walk_step(g); break;
    default: break;
    }
}

ROUTINE(player_walk_begin) {
    next_step(g);
    player_set_run_speed(g);
    set_state_speed(g);
    posed_anim(g, 0x09u);
    player_walk_step(g);
}

ROUTINE(player_walk_step) {
    fire_on_the_move(g, 0x09u);
    if (jumps(g)) {
        player_to_jump(g);
        player_jump(g);
        return;
    }
    if (pushes_into_wall(g)) {
        to_stand_facing_on(g);
        return;
    }
    if (!on_floor(g)) {
        player_to_fall(g);
        return;
    }
    read_facing(g);
    if (g->z) {
        set_obj8(g, PLAYER_NEXT_FACING, 0x0Au);
        player_to_stand(g);
        return;
    }
    set_slope_speed(g);
    player_move_x(g);
    if ((obj8(g, PLAYER_SHOT_FLAGS) & 0x08u) != 0u && (ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
        return;
    }
    end_shot_anim(g, 0x52u);
}

ROUTINE(player_jump) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_jump_begin(g); break;
    case 2u: player_jump_rise(g); break;
    case 4u: player_jump_pause(g); break;
    default: break;
    }
}

ROUTINE(player_jump_begin) {
    next_step(g);
    set_air_speed(g);
    play_sound_centred(g, SOUND_JUMP);
    posed_anim(g, 0x01u);
    player_jump_rise(g);
}

static void start_falling(Game *g) {
    player_to_fall(g);
    player_fall(g);
}

ROUTINE(player_jump_rise) {
    fire_on_the_move(g, 0x01u);
    if (obj8(g, PLAYER_SOLID_SIDES) & SIDE_CEILING) {
        player_to_fall(g);
        return;
    }
    set_obj16(g, PLAYER_X_SPEED, 0u);
    set_obj8(g, PLAYER_X_ACCEL, 0u);
    set_air_speed(g);
    if ((obj8(g, PLAYER_Y_SPEED + 1u) & 0x80u) != 0u || !held(g, PAD_JUMP)) {
        start_falling(g);
        return;
    }
    if (grabs_ladder(g)) {
        return;
    }
    player_move_brake(g);
    apply_push_speed(g);
    end_shot_anim(g, 0x4Au);
}

ROUTINE(player_jump_pause) {
    if (count_down(g, PLAYER_PAUSE_TIMER) == 0u) {
        next_step(g);
    }
}

ROUTINE(player_fall) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_fall_begin(g); break;
    case 2u: player_fall_step(g); break;
    default: break;
    }
}

ROUTINE(player_fall_begin) {
    next_step(g);
    if ((obj8(g, PLAYER_MOVE_FLAGS) & 0x04u) == 0u) {
        set_state_speed(g);
        posed_anim(g, 0x04u);
    } else {
        clear_bits(g, PLAYER_MOVE_FLAGS, 0x04u);
        set_anim_here(g, 0x4Fu);
    }
    player_fall_step(g);
}

static bool jumps_in_air(Game *g) {
    if (!pressed(g, PAD_JUMP)) {
        return false;
    }
    if (obj8(g, PLAYER_CONTACT) & 0x80u) {
        kick_off_contact(g);
        return true;
    }
    if (!ceiling_is_clear(g)) {
        return false;
    }
    if (kick_off_wall(g)) {
        return true;
    }
    if (obj8(g, PLAYER_JUMP_FROM_AIR) != 0u) {
        player_to_jump(g);
        return true;
    }
    check_water_surface(g);
    if (g->z) {
        player_to_water_jump(g);
        return true;
    }
    return false;
}

ROUTINE(player_fall_step) {
    fire_on_the_move(g, 0x04u);
    if (on_floor(g)) {
        player_to_land(g);
        player_land(g);
        return;
    }
    if (jumps_in_air(g)) {
        return;
    }
    if (pushes_into_wall(g) && obj8(g, PLAYER_CONTACT_KIND) != TILE_NO_SLIDE) {
        player_to_wall_slide(g);
    }
    set_obj8(g, PLAYER_X_ACCEL, 0u);
    set_obj16(g, PLAYER_X_SPEED, 0u);
    set_air_speed(g);
    fall_no_faster(g, obj16(g, PLAYER_MAX_FALL_SPEED));
    player_move_brake(g);
    apply_push_speed(g);
    if (grabs_ladder(g)) {
        return;
    }
    end_shot_anim(g, 0x4Du);
}

ROUTINE(player_land) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_land_begin(g); break;
    case 2u: player_land_wait(g); break;
    default: break;
    }
}

ROUTINE(player_land_begin) {
    next_step(g);
    player_set_run_speed(g);
    set_obj8(g, PLAYER_TIMER, 4u);
    play_sound_centred(g, SOUND_LAND);
    posed_anim(g, 0x07u);
    player_land_wait(g);
}

ROUTINE(player_land_wait) {
    fire_on_the_move(g, 0x07u);
    if (count_down(g, PLAYER_TIMER) == 0u) {
        to_stand_facing_on(g);
        return;
    }
    if (pressed(g, PAD_JUMP)) {
        player_to_jump(g);
        return;
    }
    if (held(g, PAD_RIGHT | PAD_LEFT)) {
        player_to_walk(g);
        player_walk(g);
        return;
    }
    end_shot_anim(g, 0x50u);
}

ROUTINE(player_hurt) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_hurt_begin(g); break;
    case 2u: player_hurt_step(g); break;
    default: break;
    }
}

ROUTINE(player_hurt_begin) {
    uint8_t anim = 0x6Cu;
    next_step(g);
    if (obj8(g, PLAYER_SHOT_FLAGS) & 1u) {
        set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
    }
    clear_shooting_flag(g);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 8u);
    set_obj8(g, PLAYER_INVULNERABLE, 8u);
    set_obj8(g, PLAYER_CONTACT_IMMUNE, 0u);
    clear_bits(g, PLAYER_MOVE_FLAGS, 0x80u);
    set_obj16(g, PLAYER_PUSH_X_SPEED, 0u);
    set_obj16(g, PLAYER_HITBOX, (uint16_t)PLAYER_HITBOX_LOW);
    set_obj8(g, PLAYER_SCENE_HOLD, 0u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_obj8(g, PLAYER_SHOOT_POSE_TIMER, 0u);
    set_state_speed(g);
    if (ram8(g, WRAM_ARMOUR) & BODY_ARMOUR_BIT) {
        set_obj16(g, PLAYER_Y_SPEED, (uint16_t)(obj16(g, PLAYER_Y_SPEED) >> 1));
        anim = 0x75u;
    }
    g->x = anim;
    set_anim_here(g, anim);
}

static void end_hurt(Game *g) {
    set_obj8(g, PLAYER_BLINK_TIMER, 0x3Cu);
    if (on_floor(g)) {
        play_sound_centred(g, SOUND_LAND);
        player_to_stand(g);
        return;
    }
    player_to_fall(g);
    next_step(g);
    set_anim_here(g, 0x4Du);
}

ROUTINE(player_hurt_step) {
    fall_no_faster(g, SPEED_TERMINAL);
    if (frame_done(g)) {
        end_hurt(g);
        return;
    }
    player_step_anim(g);
    if (pushes_into_wall(g)) {
        read_facing(g);
        player_to_wall_slide(g);
        set_obj8(g, PLAYER_BLINK_TIMER, 0x3Cu);
        set_obj8(g, PLAYER_FRAME_FLAGS, 0u);
    }
    if (on_floor(g)) {
        set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
        stop_y_speed(g);
    }
    player_move_brake(g);
    set_obj8(g, PLAYER_ATTR, 2u);
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 1u) != 0u && (ram8(g, WRAM_ARMOUR) & BODY_ARMOUR_BIT) == 0u) {
        set_a8(g, 0u);
        spawn_after_image(g);
    }
}

ROUTINE(player_wall_kick) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_wall_kick_begin(g); break;
    case 2u: player_wall_kick_push(g); break;
    case 4u: player_wall_kick_rise(g); break;
    case 6u: player_wall_kick_pause(g); break;
    default: break;
    }
}

ROUTINE(player_wall_kick_begin) {
    next_step(g);
    set_obj8(g, PLAYER_TIMER, 4u);
    play_sound_centred(g, SOUND_JUMP);
    set_obj8(g, PLAYER_FACING, obj8(g, PLAYER_NEXT_FACING));
    if (obj8(g, PLAYER_PAD_HELD) & 0x80u) {
        set_obj8(g, PLAYER_WALL_DASH_TIMER, 0x10u);
    }
    set_obj16(g, PLAYER_PUSH_X_SPEED, 0u);
    set_obj8(g, PLAYER_ATTR, (uint8_t)((obj8(g, PLAYER_ATTR) & 0x3Fu) | obj8(g, PLAYER_FACING)));
    spawn_wall_kick_spark(g);
    posed_anim(g, 0x1Bu);
    player_wall_kick_push(g);
}

static void leave_wall(Game *g) {
    uint16_t speed = SPEED_RUN_PLAIN;
    set_obj8(g, PLAYER_STEP, 4u);
    set_obj8(g, PLAYER_TIMER, 8u);
    player_turn_round(g);
    set_state_speed(g);
    g->x = obj8(g, PLAYER_WALL_DASH_TIMER);
    if (g->x != 0u) {
        g->x = obj8(g, PLAYER_WALL_DASH_OFF);
        if (g->x == 0u) {
            g->x = 0x10u;
            set_obj8(g, PLAYER_DASHING, 0x10u);
            speed = SPEED_RUN_DASH;
        }
    }
    set_obj16(g, PLAYER_RUN_SPEED, speed);
    set_obj16(g, PLAYER_X_SPEED, toward_facing(g, speed));
    player_turn_round(g);
}

ROUTINE(player_wall_kick_push) {
    if (count_down(g, PLAYER_TIMER) & 0x80u) {
        leave_wall(g);
        return;
    }
    fire_in_place(g, 0x1Bu);
    end_pose_anim(g, 0x64u);
}

ROUTINE(player_wall_kick_rise) {
    fire_on_the_move(g, 0x1Bu);
    if (obj8(g, PLAYER_SOLID_SIDES) & SIDE_CEILING) {
        player_to_fall(g);
        return;
    }
    if (pressed(g, PAD_JUMP)) {
        if (obj8(g, PLAYER_CONTACT) & 0x80u) {
            kick_off_contact(g);
            return;
        }
        if (ceiling_is_clear(g) && kick_off_wall(g)) {
            return;
        }
    }
    if (count_down(g, PLAYER_TIMER) == 0u) {
        if (held(g, PAD_JUMP)) {
            set_obj8(g, PLAYER_SUB_STATE, 0x06u);
            next_step(g);
            posed_anim(g, 0x03u);
        } else {
            player_to_fall(g);
        }
        return;
    }
    player_move_brake(g);
    end_shot_anim(g, 0x64u);
}

ROUTINE(player_wall_kick_pause) {
    if (count_down(g, PLAYER_PAUSE_TIMER) == 0u) {
        set_obj8(g, PLAYER_STEP, 4u);
    }
}

ROUTINE(player_turn_round) {
    set_obj8(g, PLAYER_FACING, (uint8_t)(obj8(g, PLAYER_FACING) ^ FACING_RIGHT));
}

ROUTINE(player_wall_slide) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_wall_slide_begin(g); break;
    case 2u: player_wall_slide_step(g); break;
    default: break;
    }
}

ROUTINE(player_wall_slide_begin) {
    next_step(g);
    play_sound_centred(g, SOUND_SLIDE);
    set_state_speed(g);
    set_obj8(g, PLAYER_WALL_SLIDE_DELAY, 8u);
    set_obj8(g, PLAYER_TIMER, obj8(g, PLAYER_FACING));
    player_set_run_speed(g);
    set_obj16(g, PLAYER_SAVED_Y_SPEED, obj16(g, PLAYER_Y_SPEED));
    set_obj16(g, PLAYER_PUSH_X_SPEED, 0u);
    posed_anim(g, 0x18u);
    player_wall_slide_step(g);
}

static void jump_from_slide(Game *g) {
    set_obj8(g, PLAYER_NEXT_FACING, obj8(g, PLAYER_TIMER));
    check_walls(g);
    if (obj8(g, PLAYER_CONTACT) & 0x03u) {
        set_obj8(g, PLAYER_WALL_KICK_KIND, 1u);
    }
    g->y = (uint8_t)(obj8(g, PLAYER_TIMER) ^ FACING_RIGHT);
    player_to_wall_kick(g);
}

static bool hurts_feet(Game *g) {
    probe_spikes_ahead(g);
    if ((uint8_t)g->a == TILE_SPIKES) {
        hurt_by_spikes(g);
        return true;
    }
    if ((uint8_t)g->a == TILE_DEADLY) {
        player_to_death(g);
        return true;
    }
    return false;
}

ROUTINE(player_wall_slide_step) {
    uint8_t turn;
    fire_on_the_move(g, 0x18u);
    end_shot_anim(g, 0x61u);
    turn = (uint8_t)(obj8(g, PLAYER_FRAME_FLAGS) & 0x40u);
    set_ram8(g, 0u, turn);
    set_obj8(g, PLAYER_FACING, (uint8_t)(obj8(g, PLAYER_TIMER) ^ turn));
    set_obj8(g, PLAYER_ATTR, (uint8_t)((obj8(g, PLAYER_ATTR) & 0x3Fu) | obj8(g, PLAYER_FACING)));
    if (pressed(g, PAD_JUMP)) {
        jump_from_slide(g);
        return;
    }
    if (on_floor(g)) {
        player_to_stand(g);
        return;
    }
    if (!pushes_into_wall(g) || obj8(g, PLAYER_CONTACT_KIND) == TILE_NO_SLIDE) {
        player_to_fall(g);
        return;
    }
    if (obj8(g, PLAYER_HURT_OFF) == 0u && hurts_feet(g)) {
        return;
    }
    set_obj16(g, PLAYER_Y_SPEED, obj16(g, PLAYER_SAVED_Y_SPEED));
    if (obj8(g, PLAYER_WALL_SLIDE_DELAY) != 0u) {
        count_down(g, PLAYER_WALL_SLIDE_DELAY);
        stop_y_speed(g);
    }
    player_move(g);
    spawn_slide_dust(g);
}

static void start_dash(Game *g, uint8_t time) {
    set_obj8(g, PLAYER_STEP, (uint8_t)(obj8(g, PLAYER_STEP) + 1u));
    set_obj8(g, PLAYER_Y_SPEED + 1u, 0xFFu);
    set_obj8(g, PLAYER_DUST_COUNT, 0u);
    set_obj8(g, PLAYER_DASH_TIMER, time);
}

static void show_dash(Game *g) {
    set_armour_sprites(g);
    posed_anim(g, 0x13u);
    set_obj8(g, PLAYER_DASHING, 0x10u);
    set_obj16(g, PLAYER_RUN_SPEED, SPEED_RUN_DASH);
}

static bool dash_stops(Game *g) {
    uint8_t side = facing_right(g) ? PAD_RIGHT : PAD_LEFT;
    if (obj8(g, PLAYER_SOLID_SIDES) & side) {
        return true;
    }
    check_dash_held(g);
    return g->z;
}

static bool keep_dashing(Game *g) {
    player_move_x(g);
    return (count_down(g, PLAYER_DASH_TIMER) & 0x80u) == 0u;
}

static void trail_image(Game *g, uint8_t kind) {
    if (obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) {
        set_a8(g, kind);
        spawn_after_image(g);
    }
    end_shot_anim(g, 0x5Cu);
}

ROUTINE(player_dash) {
    g->x = obj8(g, PLAYER_STEP);
    if (g->x == 0u) {
        start_dash(g, 0x20u);
        set_state_speed(g);
        play_sound_centred(g, SOUND_DASH);
        show_dash(g);
        set_hitbox_and_tiles(g, PLAYER_DASH_HITBOX);
    }
    spawn_dash_dust(g);
    fire_on_the_move(g, 0x13u);
    if (jumps(g)) {
        set_standing_hitbox(g);
        player_to_jump(g);
        return;
    }
    if (!on_floor(g)) {
        set_standing_hitbox(g);
        player_to_fall(g);
        return;
    }
    if (dash_stops(g) || !keep_dashing(g)) {
        player_to_dash_end(g);
        return;
    }
    trail_image(g, 1u);
}

ROUTINE(player_air_dash) {
    g->x = obj8(g, PLAYER_STEP);
    if (g->x == 0u) {
        start_dash(g, 0x10u);
        play_sound_centred(g, SOUND_DASH);
        show_dash(g);
        set_obj16(g, PLAYER_X_SPEED, toward_facing(g, SPEED_RUN_DASH));
        set_hitbox_and_tiles(g, PLAYER_DASH_HITBOX);
    }
    if (obj8(g, PLAYER_SOLID_SIDES) & obj8(g, PLAYER_X_SUB)) {
        set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    }
    fire_on_the_move(g, 0x13u);
    if (dash_stops(g) || !keep_dashing(g)) {
        player_to_air_dash_end(g);
        return;
    }
    trail_image(g, 2u);
}

ROUTINE(player_dash_end) {
    g->x = obj8(g, PLAYER_STEP);
    if (g->x == 0u) {
        set_obj8(g, PLAYER_STEP, 1u);
        player_set_run_speed(g);
        set_obj16(g, PLAYER_HITBOX, (uint16_t)PLAYER_HITBOX_LOW);
        set_obj8(g, PLAYER_TIMER, 8u);
        posed_anim(g, 0x17u);
    }
    fire_in_place(g, 0x17u);
    if (count_down(g, PLAYER_TIMER) == 0u) {
        to_stand_facing_on(g);
        return;
    }
    if (pressed(g, PAD_JUMP)) {
        player_to_jump(g);
        return;
    }
    if (held(g, PAD_RIGHT | PAD_LEFT)) {
        player_to_walk(g);
        return;
    }
    end_pose_anim(g, 0x50u);
}

ROUTINE(player_air_dash_end) {
    g->x = obj8(g, PLAYER_STEP);
    if (g->x == 0u) {
        set_obj8(g, PLAYER_STEP, 1u);
        set_obj16(g, PLAYER_HITBOX, (uint16_t)PLAYER_HITBOX_LOW);
        set_obj16(g, PLAYER_X_SPEED, 0u);
        stop_y_speed(g);
        set_obj8(g, PLAYER_X_ACCEL, 0u);
        set_obj8(g, PLAYER_Y_ACCEL, 0x40u);
        set_obj8(g, PLAYER_TIMER, 8u);
        posed_anim(g, 0x17u);
    }
    fire_in_place(g, 0x17u);
    if (count_down(g, PLAYER_TIMER) == 0u || held(g, PAD_RIGHT | PAD_LEFT)) {
        set_obj8(g, PLAYER_NEXT_FACING, 0u);
        set_bits(g, PLAYER_MOVE_FLAGS, 0x04u);
        player_to_fall(g);
        return;
    }
    player_move_brake(g);
    end_pose_anim(g, 0x50u);
}

ROUTINE(player_giga_crush) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0x00u: giga_crush_begin(g); break;
    case 0x02u: giga_crush_shrink(g); break;
    case 0x04u: giga_crush_gather(g); break;
    case 0x06u: giga_crush_wait(g); break;
    case 0x08u: giga_crush_widen_line(g); break;
    case 0x0Au: giga_crush_hold(g); break;
    case 0x0Cu: giga_crush_grow(g); break;
    case 0x0Eu: giga_crush_start_wipe(g); break;
    case 0x10u: giga_crush_wipe(g); break;
    case 0x12u: giga_crush_after_wipe(g); break;
    case 0x14u: giga_crush_fade(g); break;
    case 0x16u: giga_crush_end(g); break;
    case 0x18u: giga_crush_float(g); break;
    case 0x1Au: giga_crush_darken(g); break;
    default: break;
    }
}
