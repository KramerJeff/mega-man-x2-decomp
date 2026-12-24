#include "helpers.h"

#define BIKE_FACING 0x33u
#define BIKE_POSE 0x34u
#define BIKE_SLOPE 0x35u
#define BIKE_LAST_SLOPE 0x36u
#define BIKE_PAD_HELD 0x37u
#define BIKE_HELD 0x38u
#define BIKE_PAD_PRESSED 0x39u
#define BIKE_PRESSED 0x3Au
#define BIKE_FIRE_POSE 0x3Cu
#define BIKE_BOOSTING 0x3Du
#define BIKE_FUSE 0x3Eu
#define BIKE_FUSE_PERIOD 0x3Fu
#define BIKE_FLAGS OBJ_GROUP
#define BIKE_HEALTH OBJ_HEALTH
#define BIKE_HURT_TIMER OBJ_DAMAGE
#define BIKE_TOUCH OBJ_ANIM_FLAGS
#define BIKE_EXPLODE_TIMER 0x35u

#define FLAG_JUMPED 0x02u
#define FLAG_UPHILL 0x04u
#define FLAG_RIDDEN 0x40u
#define FLAG_TURNING 0x80u

#define PLAYER_SLOT 0x09D8u
#define LEVEL_GROUND 4u
#define CX4_RAMP_DONE 0x7F80u
#define CX4_RAMP_SPEED 0x7F81u
#define CX4_RAMP_SLOPE 0x7F83u
#define CX4_RAMP_ZERO 0x7F85u

enum {
    BIKE_PARKED = 0x00,
    BIKE_SET_OFF = 0x02,
    BIKE_DRIVE = 0x04,
    BIKE_JUMP = 0x06,
    BIKE_FALL = 0x08,
    BIKE_TURN = 0x0A
};

static bool is_facing_right(const Game *g) {
    return (obj8(g, BIKE_FACING) & 0x40u) != 0u;
}

static bool has_rider(const Game *g) {
    return (obj8(g, BIKE_FLAGS) & FLAG_RIDDEN) != 0u;
}

static void set_flag(Game *g, uint8_t flag) {
    set_obj8(g, BIKE_FLAGS, obj8(g, BIKE_FLAGS) | flag);
}

static void clear_flag(Game *g, uint8_t flag) {
    set_obj8(g, BIKE_FLAGS, (uint8_t)(obj8(g, BIKE_FLAGS) & ~flag));
}

static void pose(Game *g, uint8_t number) {
    set_a8(g, number);
    set_anim_short(g);
}

static void rider_anim(Game *g, uint8_t number) {
    set_a8(g, number);
    ride_chaser_set_rider_anim(g);
}

static void change_to(Game *g, uint8_t state) {
    set_a8(g, state);
    object_set_sub_state(g);
}

static void change_pose(Game *g, uint8_t number) {
    set_obj8(g, BIKE_POSE, number);
    pose(g, number);
}

static uint16_t magnitude(uint16_t speed) {
    return (speed & 0x8000u) != 0u ? (uint16_t)(0u - speed) : speed;
}

static bool enter_state(Game *g) {
    if (obj8(g, OBJ_STEP) != 0u) {
        return false;
    }
    add_obj8(g, OBJ_STEP, 1);
    return true;
}

static void drive(Game *g) {
    slope_to_frame(g);
    g->x = (uint8_t)(g->a * 2u);
    g->y = obj8(g, BIKE_BOOSTING);
    clear_flag(g, FLAG_UPHILL);
    switch (g->x) {
    case 0u: ride_chaser_drive_rise_right_steep(g); break;
    case 2u: ride_chaser_drive_rise_left_steep(g); break;
    case 4u: ride_chaser_drive_rise_right_gentle(g); break;
    case 6u: ride_chaser_drive_rise_left_gentle(g); break;
    case 8u: ride_chaser_drive_flat(g); break;
    default: break;
    }
}

static void brake_while_turning(Game *g) {
    set_obj8(g, OBJ_X_ACCEL, 8u);
    if (is_facing_right(g)) {
        move_brake_both(g);
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
            set_obj16(g, OBJ_X_SPEED, 0u);
        }
    } else {
        move_brake_y_speed_x(g);
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
            set_obj16(g, OBJ_X_SPEED, 0u);
        }
    }
    set_obj8(g, OBJ_X_ACCEL, 0x20u);
}

ROUTINE(update_ride_chaser) {
    set_obj16(g, BIKE_PAD_HELD, ram16(g, WRAM_PLAYER_PAD_HELD));
    set_obj16(g, BIKE_PAD_PRESSED, ram16(g, WRAM_PLAYER_PAD_PRESSED));
    if (!has_rider(g)) {
        set_obj16(g, BIKE_PAD_HELD, 0u);
        set_obj16(g, BIKE_PAD_PRESSED, 0u);
    }
    set_obj16(g, OBJ_LAST_X, obj16(g, OBJ_X));
    set_obj16(g, OBJ_LAST_Y, obj16(g, OBJ_Y));
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ride_chaser_start(g); break;
    case 2u: ride_chaser_run(g); break;
    case 4u: ride_chaser_destroyed(g); break;
    default: break;
    }
}

ROUTINE(ride_chaser_start) {
    static const uint8_t cleared[] = {
        OBJ_FLOOR_SNAP_OFF, OBJ_CONTACT, BIKE_FLAGS, BIKE_HURT_TIMER, 0x3Bu, BIKE_FIRE_POSE, BIKE_BOOSTING, BIKE_FUSE, BIKE_FUSE_PERIOD
    };
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x22u);
    set_obj8(g, OBJ_INVULNERABLE, 0x22u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 35u));
    set_obj8(g, OBJ_LAYER, 4u);
    for (uint32_t i = 0u; i < sizeof cleared; i++) {
        set_obj8(g, cleared[i], 0u);
    }
    set_obj8(g, BIKE_HEALTH, 0x0Au);
    set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_CHASER_START_HITBOX);
    collide_terrain(g);
    slope_to_frame(g);
    set_obj8(g, BIKE_SLOPE, (uint8_t)g->a);
    set_obj8(g, BIKE_LAST_SLOPE, (uint8_t)g->a);
    set_obj8(g, BIKE_POSE, 0x10u);
    pose(g, 0x1Du);
}

static void react_to_hit(Game *g) {
    if (obj8(g, BIKE_HEALTH) == 0x80u) {
        set_obj8(g, BIKE_FUSE_PERIOD, 0x1Eu);
        set_obj8(g, BIKE_FUSE, 0x1Eu);
        set_obj8(g, BIKE_HURT_TIMER, 0u);
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    play_sound_centred(g, 0x0Du);
    spawn_ride_chaser_smoke(g);
}

ROUTINE(ride_chaser_run) {
    ride_chaser_check_off_screen(g);
    if (g->c) {
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 35u));
    if ((obj8(g, BIKE_HEALTH) & 0x80u) != 0u) {
        react_to_hit(g);
    }
    ride_chaser_tilt_to_slope(g);
    ride_chaser_check_dismount(g);
    set_obj8(g, BIKE_TOUCH, obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case BIKE_PARKED: ride_chaser_parked(g); break;
    case BIKE_SET_OFF: ride_chaser_set_off(g); break;
    case BIKE_DRIVE: ride_chaser_drive(g); break;
    case BIKE_JUMP: ride_chaser_jump(g); break;
    case BIKE_FALL: ride_chaser_fall(g); break;
    case BIKE_TURN: ride_chaser_turn_round(g); break;
    default: break;
    }
    set_obj8(g, OBJ_CONTACT, 0u);
    collide_terrain(g);
    set_obj8(g, BIKE_LAST_SLOPE, obj8(g, BIKE_SLOPE));
    slope_to_frame(g);
    set_obj8(g, BIKE_SLOPE, (uint8_t)g->a);
    ride_chaser_carry_rider(g);
    set_obj8(g, BIKE_HEALTH, obj8(g, BIKE_HEALTH) & 0x7Fu);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, BIKE_FACING)));
    ride_chaser_check_crash(g);
    ride_chaser_keep_in_camera(g);
    ride_chaser_run_hurt_timer(g);
    ride_chaser_run_fuse(g);
    ride_chaser_blink_rider(g);
    if ((obj8(g, BIKE_HURT_TIMER) & 1u) == 0u) {
        draw_on_screen(g);
    } else {
        spawn_ride_chaser_smoke(g);
    }
}

ROUTINE(ride_chaser_parked) {
    if (enter_state(g)) {
        set_obj8(g, BIKE_POSE, 0x10u);
        pose(g, 0x1Du);
        return;
    }
    g->x = PLAYER_SLOT;
    check_overlap(g);
    if (!g->c || ram8(g, WRAM_STAGE_END) != 0u || (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    if (ram8(g, WRAM_PLAYER_CONTACT_IMMUNE) != 0u || ram8(g, WRAM_BOSS_BEATEN) != 0u) {
        return;
    }
    play_sound_centred(g, 0x75u);
    change_to(g, BIKE_SET_OFF);
    ride_chaser_mount(g);
    rider_anim(g, 0x7Eu);
}

ROUTINE(ride_chaser_set_off) {
    if (enter_state(g)) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_Y_ACCEL, 0x2000u);
        return;
    }
    if ((uint16_t)(obj16(g, OBJ_X_SPEED) + 0x0200u) >= 0x0400u) {
        change_to(g, BIKE_DRIVE);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
    }
    drive(g);
}

ROUTINE(ride_chaser_drive) {
    spawn_ride_chaser_exhaust(g);
    if ((obj8(g, BIKE_TOUCH) & 0x04u) == 0u) {
        change_to(g, BIKE_FALL);
        return;
    }
    ride_chaser_check_fire(g);
    ride_chaser_steer(g);
    ride_chaser_check_boost(g);
    ride_chaser_check_ramp(g);
    ride_chaser_check_jump(g);
    ride_chaser_end_fire_pose(g);
    drive(g);
}

static void begin_air_state(Game *g) {
    if (enter_state(g)) {
        set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    }
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    ride_chaser_check_fire(g);
}

ROUTINE(ride_chaser_jump) {
    begin_air_state(g);
    bool falling = (obj8(g, BIKE_TOUCH) & 0x08u) != 0u;
    if (!falling) {
        move_brake_both(g);
        falling = (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) != 0u;
    }
    if (falling) {
        clear_flag(g, FLAG_JUMPED);
        change_to(g, BIKE_FALL);
    }
    step_anim(g);
    ride_chaser_steer(g);
}

ROUTINE(ride_chaser_fall) {
    begin_air_state(g);
    if ((obj8(g, BIKE_TOUCH) & 0x04u) != 0u) {
        change_to(g, BIKE_DRIVE);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        set_obj16(g, OBJ_Y_ACCEL, 0x2000u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
    move_brake_both(g);
    if ((int16_t)(0xFA80u - obj16(g, OBJ_Y_SPEED)) >= 0) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA80u);
    }
    step_anim(g);
    ride_chaser_steer(g);
}

static void finish_turn(Game *g) {
    clear_flag(g, FLAG_TURNING);
    set_obj8(g, BIKE_FACING, obj8(g, BIKE_FACING) ^ 0x40u);
    set_obj8(g, BIKE_POSE, 0x10u);
    pose(g, 0x1Du);
    slope_to_frame(g);
    if ((uint8_t)g->a != LEVEL_GROUND) {
        change_pose(g, 0x16u);
        rider_anim(g, 0x7Bu);
    }
    change_to(g, BIKE_DRIVE);
}

ROUTINE(ride_chaser_turn_round) {
    if (enter_state(g)) {
        set_flag(g, FLAG_TURNING);
        set_obj8(g, BIKE_FIRE_POSE, 0u);
        play_sound_centred(g, 0x75u);
        set_obj8(g, BIKE_POSE, 0x10u);
        pose(g, 0x1Cu);
        rider_anim(g, 0x80u);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        finish_turn(g);
    }
    step_anim(g);
    brake_while_turning(g);
}

ROUTINE(ride_chaser_destroyed) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: ride_chaser_destroyed_begin(g); break;
    case 2u: ride_chaser_destroyed_explode(g); break;
    case 4u: ride_chaser_destroyed_remove(g); break;
    default: break;
    }
}

ROUTINE(ride_chaser_destroyed_begin) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_VISIBLE, 0u);
    spawn_ride_chaser_debris(g);
    if (has_rider(g)) {
        ride_chaser_dismount(g);
    }
    play_sound_here(g, 0x29u);
    set_a8(g, 0x1Eu);
    set_obj8(g, BIKE_EXPLODE_TIMER, 0x1Eu);
    start_shake_x(g);
}

ROUTINE(ride_chaser_destroyed_explode) {
    add_obj8(g, BIKE_EXPLODE_TIMER, -1);
    if (obj8(g, BIKE_EXPLODE_TIMER) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    set_ram16(g, 0u, 0xFFF0u);
    set_ram16(g, 2u, 0xFFF0u);
    set_ram16(g, 4u, 0x000Fu);
    set_ram16(g, 6u, 0x000Fu);
    set_ram16(g, 8u, 0x0003u);
    g->a = 0x0003u;
    spawn_random_explosions(g);
}

ROUTINE(ride_chaser_destroyed_remove) {
    remove_object(g);
}

static uint8_t shifted_pose(const Game *g, uint8_t shift) {
    return (uint8_t)((obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) + obj8(g, BIKE_POSE) + shift);
}

ROUTINE(ride_chaser_check_fire) {
    if ((obj8(g, BIKE_FLAGS) & FLAG_TURNING) != 0u || (obj8(g, BIKE_PRESSED) & 0x40u) == 0u) {
        return;
    }
    if (obj8(g, BIKE_FIRE_POSE) == 0u) {
        pose(g, shifted_pose(g, 3u));
        set_a8(g, (uint8_t)(obj8(g, BIKE_POSE) + 3u));
        set_obj8(g, BIKE_POSE, (uint8_t)g->a);
    }
    spawn_ride_chaser_shot(g);
    set_obj8(g, BIKE_FIRE_POSE, 0x10u);
}

ROUTINE(ride_chaser_end_fire_pose) {
    if (obj8(g, BIKE_FIRE_POSE) != 0u) {
        add_obj8(g, BIKE_FIRE_POSE, -1);
        if (obj8(g, BIKE_FIRE_POSE) == 0u) {
            pose(g, shifted_pose(g, 0xFDu));
            set_a8(g, (uint8_t)(obj8(g, BIKE_POSE) + 0xFDu));
            set_obj8(g, BIKE_POSE, (uint8_t)g->a);
        }
    }
    step_anim(g);
}

ROUTINE_RETURNS(ride_chaser_tilt_to_slope, OUT_A) {
    uint8_t blocked = obj8(g, BIKE_FLAGS);
    set_a8(g, blocked);
    if ((blocked & (FLAG_TURNING | FLAG_JUMPED)) != 0u) {
        return;
    }
    uint8_t slope = obj8(g, BIKE_SLOPE);
    set_a8(g, slope);
    if (slope == obj8(g, BIKE_LAST_SLOPE)) {
        return;
    }
    bool level = slope == LEVEL_GROUND;
    change_pose(g, (uint8_t)(obj8(g, BIKE_POSE) + (level ? 0xFAu : 0x06u)));
    rider_anim(g, level ? 0x7Fu : 0x7Bu);
}

static void boost(Game *g) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        play_sound_here(g, 0x77u);
    }
    spawn_ride_chaser_boost_exhaust(g);
    set_obj8(g, BIKE_BOOSTING, 2u);
    if ((uint16_t)(obj16(g, OBJ_X_SPEED) + 0x0600u) < 0x0C00u) {
        add_obj16(g, OBJ_X_SPEED, is_facing_right(g) ? 0x0080 : 0xFF80);
    }
}

ROUTINE(ride_chaser_check_boost) {
    set_obj8(g, BIKE_BOOSTING, 0u);
    if ((obj8(g, BIKE_PAD_HELD) & 0x80u) != 0u) {
        boost(g);
    } else if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        play_sound_here(g, 0x76u);
    }
}

ROUTINE_RETURNS(ride_chaser_check_ramp, OUT_A8) {
    uint8_t slope = obj8(g, BIKE_SLOPE);
    set_a8(g, slope);
    if (slope == obj8(g, BIKE_LAST_SLOPE) || slope != LEVEL_GROUND) {
        return;
    }
    set_a8(g, obj8(g, BIKE_FLAGS));
    if ((obj8(g, BIKE_FLAGS) & FLAG_UPHILL) == 0u) {
        return;
    }
    g->x = (uint8_t)(obj8(g, BIKE_LAST_SLOPE) * 2u);
    reg_write16(g, CX4_RAMP_SLOPE, rom16(g, RIDE_CHASER_CHECK_RAMP_DATA + g->x));
    reg_write16(g, CX4_RAMP_SPEED, magnitude(obj16(g, OBJ_X_SPEED)));
    reg_write8(g, CX4_RAMP_DONE, 0u);
    reg_write8(g, CX4_RAMP_ZERO, 0u);
    set_a8(g, 2u);
    g->y = 5u;
    cx4_run(g);
    g->a = reg_read16(g, CX4_RAMP_DONE);
    set_obj16(g, OBJ_Y_SPEED, g->a);
    change_to(g, BIKE_JUMP);
}

ROUTINE_RETURNS(ride_chaser_check_dismount, OUT_A) {
    set_a8(g, obj8(g, BIKE_HELD));
    if ((obj8(g, BIKE_HELD) & 0x08u) == 0u) {
        return;
    }
    set_a8(g, obj8(g, BIKE_PRESSED));
    if ((obj8(g, BIKE_PRESSED) & 0x80u) != 0u) {
        ride_chaser_dismount(g);
    }
}

ROUTINE_RETURNS(ride_chaser_dismount, OUT_A) {
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    if ((uint8_t)g->a == 0u) {
        return;
    }
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x86u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
    set_ram8(g, WRAM_PLAYER_TERRAIN_OFF, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_OFF, 0u);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
    spawn_ride_chaser_dismount_shot(g);
    uint16_t speed = magnitude(obj16(g, OBJ_X_SPEED));
    set_ram16(g, WRAM_PLAYER_RUN_SPEED, speed >= 0x0178u ? speed : 0x0178u);
    set_ram16(g, WRAM_PLAYER_X_SPEED, 0u);
    set_ram16(g, WRAM_PLAYER_Y_SPEED, 0x0553u);
    g->a = (uint16_t)PLAYER_HITBOX_LOW;
    set_ram16(g, WRAM_PLAYER_HITBOX, g->a);
    set_ram8(g, WRAM_PLAYER_X_ACCEL, 0u);
    set_a8(g, FLAG_RIDDEN);
    set_ram8(g, WRAM_PLAYER_Y_ACCEL, 0x40u);
    clear_flag(g, FLAG_RIDDEN);
}

ROUTINE_RETURNS(object_set_sub_state, OUT_A) {
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->a);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE_RETURNS(ride_chaser_set_rider_anim, OUT_A) {
    if (has_rider(g)) {
        set_ram8(g, WRAM_PLAYER_SCENE_ANIM, (uint8_t)g->a);
        set_ram8(g, WRAM_PLAYER_STEP, 0u);
    }
}

ROUTINE(ride_chaser_mount) {
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0xACu);
    set_ram8(g, WRAM_PLAYER_SHOT_FLAGS, ram8(g, WRAM_PLAYER_SHOT_FLAGS) & 0xFEu);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0x80u);
    set_ram8(g, WRAM_PLAYER_TERRAIN_OFF, 0x80u);
    set_ram8(g, WRAM_PLAYER_CHARGE_OFF, 0x80u);
    set_ram8(g, WRAM_PLAYER_CHARGE_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL, 0u);
    set_ram8(g, WRAM_PLAYER_FIRST_SHOT_READY, 0u);
    set_ram8(g, WRAM_PLAYER_SECOND_SHOT_READY, 0u);
    set_ram8(g, WRAM_PLAYER_BLINK_TIMER, 0u);
    set_ram8(g, WRAM_PLAYER_TERRAIN_TOUCH, 0u);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
    play_sound_centred(g, 0x03u);
    g->a = (uint16_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x0100u);
    g->y = g->a;
    load_palette_set(g);
    g->a = (uint16_t)RIDE_CHASER_MOUNT_PLAYER_HITBOX;
    set_ram16(g, WRAM_PLAYER_HITBOX, g->a);
    set_a8(g, FLAG_RIDDEN);
    set_flag(g, FLAG_RIDDEN);
    ride_chaser_carry_rider(g);
}

ROUTINE(ride_chaser_carry_rider) {
    if (has_rider(g)) {
        set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
        set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y));
        set_ram8(g, WRAM_PLAYER_FACING, (uint8_t)((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) ^ obj8(g, BIKE_FACING)));
    }
}

ROUTINE_RETURNS(ride_chaser_check_off_screen, OUT_A | OUT_CARRY) {
    g->a = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X) + 0x80u);
    g->c = g->a >= 0x0200u;
    if (!g->c) {
        g->a = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y) + 0x80u);
        g->c = g->a >= 0x01E0u;
    }
}

static void drive_down_right(Game *g, uint32_t top_speed, uint32_t climb_speed) {
    if (!is_facing_right(g)) {
        uint16_t top = rom16(g, top_speed + g->y);
        if ((int16_t)(top - obj16(g, OBJ_X_SPEED)) >= 0) {
            set_obj16(g, OBJ_X_SPEED, top);
            move_object_x(g);
        } else {
            move_brake_both(g);
        }
        return;
    }
    set_flag(g, FLAG_UPHILL);
    if ((int16_t)(obj16(g, OBJ_X_SPEED) - rom16(g, climb_speed + g->y)) >= 0) {
        move_brake_both(g);
    } else {
        move_brake_y_speed_x(g);
    }
}

static void drive_down_left(Game *g, uint32_t top_speed, uint32_t climb_speed) {
    if (is_facing_right(g)) {
        uint16_t top = rom16(g, top_speed + g->y);
        if ((int16_t)(top - obj16(g, OBJ_X_SPEED)) >= 0) {
            move_brake_y_speed_x(g);
        } else {
            set_obj16(g, OBJ_X_SPEED, top);
            move_object_x(g);
        }
        return;
    }
    set_flag(g, FLAG_UPHILL);
    if ((int16_t)(obj16(g, OBJ_X_SPEED) - rom16(g, climb_speed + g->y)) >= 0) {
        move_brake_both(g);
    } else {
        move_brake_y_speed_x(g);
    }
}

ROUTINE(ride_chaser_drive_rise_right_steep) {
    drive_down_right(g, RIDE_CHASER_DRIVE_RISE_RIGHT_STEEP_DATA, RIDE_CHASER_DRIVE_RISE_RIGHT_STEEP_DATA_2);
}

ROUTINE(ride_chaser_drive_rise_left_steep) {
    drive_down_left(g, RIDE_CHASER_DRIVE_RISE_LEFT_STEEP_DATA, RIDE_CHASER_DRIVE_RISE_LEFT_STEEP_DATA_2);
}

ROUTINE(ride_chaser_drive_rise_right_gentle) {
    drive_down_right(g, RIDE_CHASER_DRIVE_RISE_RIGHT_GENTLE_DATA, RIDE_CHASER_DRIVE_RISE_RIGHT_GENTLE_DATA_2);
}

ROUTINE(ride_chaser_drive_rise_left_gentle) {
    drive_down_left(g, RIDE_CHASER_DRIVE_RISE_LEFT_GENTLE_DATA, RIDE_CHASER_DRIVE_RISE_LEFT_GENTLE_DATA_2);
}

ROUTINE(ride_chaser_drive_flat) {
    if (!is_facing_right(g)) {
        move_brake_both(g);
        uint16_t top = rom16(g, RIDE_CHASER_DRIVE_FLAT_DATA + g->y);
        if ((int16_t)(top - obj16(g, OBJ_X_SPEED)) >= 0) {
            set_obj16(g, OBJ_X_SPEED, top);
        }
        return;
    }
    move_brake_y_speed_x(g);
    uint16_t top = rom16(g, RIDE_CHASER_DRIVE_FLAT_DATA_2 + g->y);
    if ((int16_t)(top - obj16(g, OBJ_X_SPEED)) < 0) {
        set_obj16(g, OBJ_X_SPEED, top);
    }
}

ROUTINE(ride_chaser_steer) {
    uint8_t back = is_facing_right(g) ? 0x02u : 0x01u;
    set_a8(g, back);
    if ((obj8(g, BIKE_HELD) & back) == 0u) {
        return;
    }
    if ((uint16_t)(obj16(g, OBJ_X_SPEED) + 0x0200u) < 0x0400u) {
        if (obj8(g, OBJ_FLOOR_SNAP_OFF) == 0u) {
            change_to(g, BIKE_TURN);
        }
        return;
    }
    add_obj16(g, OBJ_X_SPEED, is_facing_right(g) ? 0xFFA0 : 0x0060);
}

ROUTINE_RETURNS(set_anim_short, OUT_A) {
    set_anim(g);
}

ROUTINE(ride_chaser_keep_in_camera) {
    uint16_t edge = (uint16_t)(ram16(g, WRAM_CAMERA_MAX_X) + 0x0100u);
    set_ram16(g, 0u, edge);
    if ((int16_t)((uint16_t)(obj16(g, OBJ_X) + 0x10u) - edge) >= 0) {
        set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_MAX_X) + 0x00F0u));
    }
    if ((int16_t)((uint16_t)(obj16(g, OBJ_X) - 0x10u) - ram16(g, WRAM_CAMERA_MIN_X)) < 0) {
        set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_MIN_X) + 0x10u));
    }
}

ROUTINE(ride_chaser_check_jump) {
    if ((obj8(g, BIKE_PRESSED) & 0x80u) == 0u) {
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, 0x056Au);
    set_flag(g, FLAG_JUMPED);
    g->x = obj8(g, BIKE_FIRE_POSE);
    change_pose(g, g->x == 0u ? 0x10u : 0x13u);
    rider_anim(g, 0x7Fu);
    change_to(g, BIKE_JUMP);
}

ROUTINE(ride_chaser_check_crash) {
    if ((obj8(g, BIKE_TOUCH) & 0x03u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

static void start_wreck_piece(Game *g, uint16_t slot, uint8_t piece) {
    set_ram8(g, slot + OBJ_PARAM, piece | 0x80u);
    set_ram8(g, slot + OBJ_ATTR, 0x60u);
    set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
    g->a = obj16(g, OBJ_Y);
}

static bool take_wreck_slot(Game *g) {
    find_effect_slot(g);
    if (!g->z) {
        return false;
    }
    add_ram8(g, g->x + OBJ_ACTIVE, 1);
    set_ram8(g, g->x + OBJ_TYPE, 0x2Bu);
    return true;
}

ROUTINE_RETURNS(spawn_ride_chaser_debris, OUT_A8) {
    for (int number = 2; number >= 0; number--) {
        if (!take_wreck_slot(g)) {
            break;
        }
        start_wreck_piece(g, g->x, (uint8_t)(number + 0x22));
    }
    for (int number = 15; number >= 0; number--) {
        if (!take_wreck_slot(g)) {
            break;
        }
        uint16_t slot = g->x;
        uint8_t piece = (uint8_t)((random8(g) & 1u) + 0x20u);
        start_wreck_piece(g, slot, piece);
    }
    g->x &= 0xFFu;
}

static uint16_t shot_offset(const Game *g, uint32_t table) {
    return (uint16_t)(int16_t)(int8_t)rom8(g, table);
}

ROUTINE_RETURNS(spawn_ride_chaser_shot, OUT_A) {
    find_shot_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        play_sound_here(g, 0x7Au);
        set_ram8(g, slot + OBJ_TYPE, 0x24u);
        set_ram8(g, slot + OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, BIKE_FACING)));
        set_ram8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        g->y = (uint8_t)((obj8(g, OBJ_FRAME_FLAGS) & 0x30u) >> 3);
        set_ram16(g, slot + OBJ_SPAWN_FLAG, g->dp);
        uint16_t across = shot_offset(g, SPAWN_RIDE_CHASER_SHOT_DATA + g->y);
        if (is_facing_right(g)) {
            across = (uint16_t)(0u - across);
        }
        set_ram16(g, slot + OBJ_X, (uint16_t)(across + obj16(g, OBJ_X)));
        g->a = (uint16_t)(shot_offset(g, SPAWN_RIDE_CHASER_SHOT_DATA_2 + g->y) + obj16(g, OBJ_Y));
        set_ram16(g, slot + OBJ_Y, g->a);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_ride_chaser_dismount_shot) {
    find_shot_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x25u);
        set_ram16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
    }
    g->x &= 0xFFu;
}

ROUTINE(ride_chaser_run_hurt_timer) {
    if (obj8(g, BIKE_HURT_TIMER) == 0u) {
        return;
    }
    add_obj8(g, BIKE_HURT_TIMER, -1);
    if (obj8(g, BIKE_HURT_TIMER) == 0u && (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
    }
}

ROUTINE(ride_chaser_blink_rider) {
    uint8_t timer = obj8(g, BIKE_HURT_TIMER);
    if (has_rider(g) && timer != 0u) {
        set_ram8(g, WRAM_PLAYER_VISIBLE, (timer & 1u) != 0u ? 0u : 1u);
    }
}

static uint16_t scatter(Game *g) {
    random(g);
    return g->a & 0x001Fu;
}

ROUTINE_RETURNS(spawn_ride_chaser_smoke, OUT_A) {
    set_a8(g, obj8(g, BIKE_HURT_TIMER));
    if (obj8(g, BIKE_HURT_TIMER) >= 0x64u) {
        find_effect_slot(g);
        if (g->z) {
            uint16_t slot = g->x;
            add_ram8(g, slot + OBJ_ACTIVE, 1);
            set_ram8(g, slot + OBJ_TYPE, 0x31u);
            set_ram8(g, slot + OBJ_PARAM, 0u);
            set_ram8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
            set_ram16(g, 0u, scatter(g));
            set_ram16(g, 2u, scatter(g));
            set_ram16(g, slot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) - 0x10u + ram16(g, 0u)));
            g->a = (uint16_t)(obj16(g, OBJ_Y) - 0x10u + ram16(g, 2u));
            set_ram16(g, slot + OBJ_Y, g->a);
        }
    }
    g->x &= 0xFFu;
}

ROUTINE_RETURNS(ride_chaser_run_fuse, OUT_A8) {
    uint8_t fuse = obj8(g, BIKE_FUSE);
    set_a8(g, fuse);
    if (fuse == 0u) {
        return;
    }
    add_obj8(g, BIKE_FUSE, -1);
    if (obj8(g, BIKE_FUSE) != 0u) {
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    set_a8(g, obj8(g, BIKE_FUSE_PERIOD));
    set_obj8(g, BIKE_FUSE, (uint8_t)g->a);
    add_obj8(g, BIKE_FUSE_PERIOD, -1);
    if (obj8(g, BIKE_FUSE_PERIOD) == 0u) {
        set_a8(g, 4u);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

static void puff_exhaust(Game *g, uint8_t kind) {
    set_ram8(g, 0u, kind);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x07u) != 0u) {
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x10u);
        set_ram8(g, slot + OBJ_SUB_STATE, 0x14u);
        set_ram8(g, slot + OBJ_PARAM, ram8(g, 0u));
        set_ram8(g, slot + OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, BIKE_FACING)));
        set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
        set_ram16(g, slot + OBJ_SPAWN_FLAG, g->dp);
    }
    g->x &= 0xFFu;
}

ROUTINE(spawn_ride_chaser_exhaust) {
    puff_exhaust(g, 0x20u);
}

ROUTINE(spawn_ride_chaser_boost_exhaust) {
    puff_exhaust(g, 0x1Fu);
}
