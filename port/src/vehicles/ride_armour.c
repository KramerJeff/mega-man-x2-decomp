#include "helpers.h"

#define ARM_PAD_HELD 0x36u
#define ARM_PAD_PRESSED 0x3Au
#define ARM_HELD 0x37u
#define ARM_PRESSED 0x3Bu
#define ARM_FACING 0x33u
#define ARM_AIR_SPEED 0x34u
#define ARM_AIR_FRAMES 0x35u
#define ARM_TAP_STEP OBJ_PARAM
#define ARM_TAP_TIMER 0x0Cu
#define ARM_TAP_SIDE 0x0Du
#define ARM_FLAGS OBJ_GROUP
#define ARM_HEALTH OBJ_HEALTH
#define ARM_HURT_TIMER OBJ_DAMAGE
#define ARM_DASH_LEFT OBJ_CONTACT
#define ARM_DUST OBJ_TILE_SET
#define ARM_BLINK 0x32u
#define ARM_BLINK_PERIOD 0x47u
#define ARM_BLAST_STEP 0x3Eu
#define ARM_KNOCKBACK 0x40u
#define ARM_SAVED_X_SPEED 0x41u
#define ARM_SAVED_Y_SPEED 0x43u
#define ARM_SAVED_ACCEL 0x45u
#define ARM_FIRE_TIMER 0x48u
#define ARM_FIRE_STATE 0x49u
#define ARM_HOVER 0x4Au

#define FLAG_THROW_OFF 0x01u
#define FLAG_KNOCKED 0x02u
#define FLAG_BLOWN 0x04u
#define FLAG_BUTTON_DASH 0x08u
#define FLAG_DRILL_DASH 0x10u
#define FLAG_RIDDEN 0x40u
#define FLAG_BROKEN 0x80u

#define PLAYER_SLOT 0x09D8u
#define RIDER_EFFECTS 0x0AE8u

enum {
    ARM_EMPTY = 0x00,
    ARM_STAND = 0x02,
    ARM_WALK = 0x04,
    ARM_PUNCH = 0x06,
    ARM_JUMP = 0x08,
    ARM_LAND = 0x0A,
    ARM_AIR_PUNCH = 0x0C,
    ARM_DASH = 0x0E,
    ARM_DASH_END = 0x10,
    ARM_DASH_PUNCH = 0x12,
    ARM_BOARD = 0x14,
    ARM_EJECT = 0x16,
    ARM_FALL = 0x18,
    ARM_DRILL = 0x1A
};

static bool has_flag(const Game *g, uint8_t flag) {
    return (obj8(g, ARM_FLAGS) & flag) != 0u;
}

static void set_flag(Game *g, uint8_t flag) {
    set_obj8(g, ARM_FLAGS, obj8(g, ARM_FLAGS) | flag);
}

static void clear_flag(Game *g, uint8_t flag) {
    set_obj8(g, ARM_FLAGS, (uint8_t)(obj8(g, ARM_FLAGS) & ~flag));
}

static bool is_facing_right(const Game *g) {
    return (obj8(g, ARM_FACING) & 0x40u) != 0u;
}

static bool is_on_floor(const Game *g) {
    return (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) != 0u;
}

static bool is_animation_over(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static bool is_pressed(Game *g, uint8_t button) {
    set_a8(g, obj8(g, ARM_PRESSED));
    return ((uint8_t)g->a & button) != 0u;
}

static void change_to(Game *g, uint8_t state) {
    set_a8(g, state);
    ride_armour_set_state(g);
}

static void rider_anim(Game *g, uint8_t number) {
    set_a8(g, number);
    ride_armour_set_rider_anim(g);
}

static void show_pose(Game *g, uint8_t number) {
    rider_anim(g, number);
    set_anim(g);
}

static bool enter_state(Game *g) {
    if (obj8(g, OBJ_STEP) != 0u) {
        return false;
    }
    add_obj8(g, OBJ_STEP, 1);
    return true;
}

static bool wants_to_eject(Game *g) {
    ride_armour_check_eject(g);
    if (g->z) {
        return false;
    }
    change_to(g, ARM_EJECT);
    return true;
}

static bool has_left_floor(Game *g) {
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (is_on_floor(g)) {
        return false;
    }
    change_to(g, ARM_FALL);
    return true;
}

static bool is_knocked(Game *g) {
    set_a8(g, obj8(g, ARM_FLAGS));
    return has_flag(g, FLAG_KNOCKED);
}

static void limit_fall(Game *g) {
    g->a = 0xFA80u;
    if ((int16_t)(0xFA80u - obj16(g, OBJ_Y_SPEED)) >= 0) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA80u);
    }
}

static void start_punch(Game *g) {
    set_a8(g, 0x19u);
    ride_armour_spawn_shot(g);
    set_a8(g, (uint8_t)(g->a + 1u));
    set_ram8(g, WRAM_RIDE_ARMOUR_PUNCHING, (uint8_t)g->a);
}

static void play_step_of_arm(Game *g, uint8_t sound) {
    set_a8(g, sound);
    sound_queue_centred_long(g);
}

static void shake_on_landing(Game *g) {
    g->x = 2u;
    g->y = 1u;
    set_a8(g, 0x0Au);
    start_shake_y_with(g);
}

static void clamp_to_camera(Game *g) {
    if (has_flag(g, FLAG_RIDDEN)) {
        uint16_t edge = (uint16_t)(ram16(g, WRAM_CAMERA_MAX_X) + 0x0100u);
        set_ram16(g, 0u, edge);
        if ((int16_t)((uint16_t)(obj16(g, OBJ_X) + 0x10u) - edge) >= 0) {
            set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_MAX_X) + 0x00F0u));
        }
        if ((int16_t)((uint16_t)(obj16(g, OBJ_X) - 0x10u) - ram16(g, WRAM_CAMERA_MIN_X)) < 0) {
            set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_MIN_X) + 0x10u));
        }
    }
    uint16_t bottom = (uint16_t)(ram16(g, WRAM_CAMERA_MAX_Y) + 0x00E0u);
    set_ram16(g, 0u, bottom);
    if ((int16_t)((uint16_t)(obj16(g, OBJ_Y) - 0x20u) - bottom) >= 0) {
        set_obj16(g, OBJ_STATE, 0x0004u);
    }
}

ROUTINE(update_ride_armour) {
    set_obj16(g, ARM_PAD_HELD, ram16(g, WRAM_PLAYER_PAD_HELD));
    set_obj16(g, ARM_PAD_PRESSED, ram16(g, WRAM_PLAYER_PAD_PRESSED));
    set_obj16(g, OBJ_LAST_X, obj16(g, OBJ_X));
    set_obj16(g, OBJ_LAST_Y, obj16(g, OBJ_Y));
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ride_armour_start(g); break;
    case 2u: ride_armour_run(g); break;
    case 4u: ride_armour_remove(g); break;
    default: break;
    }
    set_obj8(g, ARM_HEALTH, obj8(g, ARM_HEALTH) & 0x7Fu);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, ARM_FACING)));
}

ROUTINE(ride_armour_start) {
    static const uint8_t cleared[] = {
        OBJ_FLOOR_SNAP_OFF, ARM_FLAGS, ARM_FIRE_STATE, ARM_FIRE_TIMER, ARM_TAP_STEP, ARM_TAP_TIMER, ARM_TAP_SIDE,
        OBJ_CONTACT, ARM_BLINK_PERIOD, ARM_BLINK, ARM_HURT_TIMER, ARM_BLAST_STEP, OBJ_FRAME_FLAGS, OBJ_X_ACCEL
    };
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x1Eu);
    set_obj8(g, OBJ_INVULNERABLE, 0x1Eu);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 37u));
    set_obj8(g, ARM_HEALTH, 0x20u);
    set_obj8(g, OBJ_LAYER, 4u);
    for (uint32_t i = 0u; i < sizeof cleared; i++) {
        set_obj8(g, cleared[i], 0u);
    }
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_ARMOUR_START_DATA);
}

static void react_to_hit(Game *g) {
    if (obj8(g, ARM_HEALTH) == 0x80u) {
        set_flag(g, FLAG_BROKEN);
        set_obj8(g, ARM_BLINK_PERIOD, 0x1Eu);
        set_obj8(g, ARM_BLINK, 0x1Eu);
        set_obj8(g, ARM_HURT_TIMER, 0u);
    }
    set_a8(g, 0x13u);
    spawn_ride_armour_effect(g);
    play_sound_centred(g, 0x0Du);
    set_flag(g, FLAG_KNOCKED);
    set_obj8(g, ARM_KNOCKBACK, 2u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
}

static void act(Game *g) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case ARM_EMPTY: ride_armour_empty(g); break;
    case ARM_STAND: ride_armour_stand(g); break;
    case ARM_WALK: ride_armour_walk(g); break;
    case ARM_PUNCH: ride_armour_punch(g); break;
    case ARM_JUMP: ride_armour_jump(g); break;
    case ARM_LAND: ride_armour_land(g); break;
    case ARM_AIR_PUNCH: ride_armour_air_punch(g); break;
    case ARM_DASH: ride_armour_dash(g); break;
    case ARM_DASH_END: ride_armour_dash_end(g); break;
    case ARM_DASH_PUNCH: ride_armour_dash_punch(g); break;
    case ARM_BOARD: ride_armour_board(g); break;
    case ARM_EJECT: ride_armour_eject(g); break;
    case ARM_FALL: ride_armour_fall(g); break;
    case ARM_DRILL: ride_armour_drill(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_run) {
    ride_armour_check_far_away(g);
    if (g->c) {
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 37u) | obj8(g, ARM_FACING));
    if ((obj8(g, ARM_HEALTH) & 0x80u) != 0u) {
        react_to_hit(g);
    }
    if (obj8(g, ARM_HURT_TIMER) != 0u) {
        add_obj8(g, ARM_HURT_TIMER, -1);
        if (obj8(g, ARM_HURT_TIMER) == 0u && has_flag(g, FLAG_RIDDEN)) {
            set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
            set_obj8(g, OBJ_INVULNERABLE, 0u);
        }
    }
    if ((obj8(g, ARM_FLAGS) & (FLAG_RIDDEN | FLAG_THROW_OFF)) == (FLAG_RIDDEN | FLAG_THROW_OFF)) {
        clear_flag(g, FLAG_THROW_OFF);
        change_to(g, ARM_EJECT);
    }
    ride_armour_check_dash_tap(g);
    ride_armour_check_dash_button(g);
    ride_armour_read_fire_hold(g);
    if (obj8(g, ARM_BLAST_STEP) == 0u) {
        act(g);
        ride_armour_knockback(g);
        collide_terrain(g);
        if (has_flag(g, FLAG_RIDDEN)) {
            ride_armour_carry_rider(g);
        }
        ride_armour_blink_rider(g);
        ride_armour_count_to_blast(g);
        if (!has_flag(g, FLAG_BLOWN) && (obj8(g, ARM_HURT_TIMER) & 1u) == 0u) {
            draw_near_screen(g);
        }
    }
    ride_armour_blast(g);
    clamp_to_camera(g);
}

static void try_to_board(Game *g) {
    set_a8(g, obj8(g, ARM_FLAGS));
    if ((obj8(g, ARM_FLAGS) & (FLAG_BROKEN | FLAG_KNOCKED)) != 0u) {
        return;
    }
    set_a8(g, ram8(g, WRAM_BOSS_BEATEN));
    if ((uint8_t)g->a != 0u) {
        return;
    }
    g->x = PLAYER_SLOT;
    check_overlap(g);
    if (!g->c) {
        return;
    }
    set_a8(g, ram8(g, WRAM_STAGE_END));
    if ((uint8_t)g->a != 0u) {
        return;
    }
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    if ((uint8_t)g->a == 0u) {
        return;
    }
    set_a8(g, ram8(g, WRAM_PLAYER_CONTACT_IMMUNE));
    if ((uint8_t)g->a != 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, ARM_BOARD);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_ARMOUR_EMPTY_DATA);
    set_ram16(g, WRAM_PLAYER_SLOPE_PUSH, 0u);
    rider_anim(g, 9u);
    ride_armour_mount_player(g);
}

ROUTINE_RETURNS(ride_armour_empty, OUT_A8) {
    if (enter_state(g)) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_ARMOUR_START_DATA);
        start_anim(g, 9u);
        return;
    }
    if (!has_left_floor(g)) {
        try_to_board(g);
    }
}

static bool starts_drill(Game *g) {
    set_a8(g, obj8(g, ARM_FIRE_STATE));
    if ((uint8_t)g->a != 4u) {
        return false;
    }
    change_to(g, ARM_DRILL);
    return true;
}

static void ready_air_speed(Game *g) {
    set_obj8(g, ARM_AIR_SPEED, 0x78u);
    set_obj8(g, ARM_AIR_FRAMES, 1u);
}

static bool starts_jump_or_punch(Game *g) {
    if (is_pressed(g, 0x80u)) {
        change_to(g, ARM_JUMP);
        return true;
    }
    if (((uint8_t)g->a & 0x40u) != 0u) {
        change_to(g, ARM_PUNCH);
        return true;
    }
    return false;
}

ROUTINE_RETURNS(ride_armour_stand, OUT_A8) {
    if (enter_state(g)) {
        ready_air_speed(g);
        show_pose(g, 0u);
    }
    if (starts_drill(g) || wants_to_eject(g) || has_left_floor(g) || is_knocked(g)) {
        return;
    }
    ride_armour_read_facing(g);
    if (!g->z) {
        change_to(g, ARM_WALK);
        return;
    }
    starts_jump_or_punch(g);
}

static void walk_along(Game *g) {
    ride_armour_set_walk_speed(g);
    move_object_x(g);
}

ROUTINE_RETURNS(ride_armour_walk, OUT_A8) {
    if (enter_state(g)) {
        ready_air_speed(g);
        show_pose(g, 1u);
    }
    if (starts_drill(g) || wants_to_eject(g) || has_left_floor(g)) {
        return;
    }
    if (!is_knocked(g)) {
        ride_armour_read_facing(g);
        if (g->z) {
            change_to(g, ARM_STAND);
            return;
        }
        if (starts_jump_or_punch(g)) {
            return;
        }
        walk_along(g);
    }
    step_anim(g);
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS) & 0x03u);
    if ((uint8_t)g->a != 0u) {
        play_step_of_arm(g, (uint8_t)(g->a + 0x31u));
    }
}

ROUTINE_RETURNS(ride_armour_punch, OUT_A8) {
    if (enter_state(g)) {
        start_punch(g);
        show_pose(g, 2u);
    }
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    if (is_animation_over(g)) {
        change_to(g, ARM_STAND);
        return;
    }
    step_anim(g);
}

ROUTINE_RETURNS(ride_armour_jump, OUT_A8) {
    if (enter_state(g)) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x0553u);
        set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
        set_a8(g, 0x12u);
        spawn_ride_armour_effect(g);
        add_obj8(g, OBJ_FLOOR_SNAP_OFF, 1);
        play_step_of_arm(g, 0x31u);
        show_pose(g, 3u);
    }
    if (is_pressed(g, 0x40u)) {
        change_to(g, ARM_AIR_PUNCH);
        return;
    }
    if (wants_to_eject(g) || is_knocked(g)) {
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    ride_armour_steer_air(g);
    bool rising = (obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u) == 0u && (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u;
    if (rising && (obj8(g, ARM_HELD) & 0x80u) != 0u) {
        move_brake_both(g);
    } else {
        change_to(g, ARM_FALL);
    }
}

ROUTINE_RETURNS(ride_armour_land, OUT_A8) {
    if (enter_state(g)) {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        ready_air_speed(g);
        shake_on_landing(g);
        spawn_ride_armour_step_spark(g);
        spawn_ride_armour_landing_dust(g);
        play_step_of_arm(g, 0x32u);
        show_pose(g, 4u);
        set_a8(g, 4u);
        set_obj8(g, OBJ_TERRAIN_TOUCH, obj8(g, OBJ_TERRAIN_TOUCH) | 0x04u);
    }
    if (wants_to_eject(g)) {
        return;
    }
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    if (is_animation_over(g)) {
        change_to(g, ARM_STAND);
        return;
    }
    if (!is_knocked(g)) {
        if (has_left_floor(g)) {
            return;
        }
        if (is_pressed(g, 0x40u)) {
            change_to(g, ARM_PUNCH);
            return;
        }
        ride_armour_read_facing(g);
        if (!g->z) {
            walk_along(g);
        }
    }
    step_anim(g);
}

ROUTINE_RETURNS(ride_armour_air_punch, OUT_A8) {
    if (enter_state(g)) {
        start_punch(g);
        show_pose(g, 5u);
    }
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (is_on_floor(g)) {
        change_to(g, ARM_LAND);
        return;
    }
    if (!is_knocked(g)) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        ride_armour_steer_air_punch(g);
        bool rising = (obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u) == 0u;
        if (rising && (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
            rising = (obj8(g, ARM_HELD) & 0x80u) != 0u;
        }
        if (!rising) {
            set_obj16(g, OBJ_Y_SPEED, 0u);
        }
        set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
        if (is_animation_over(g)) {
            set_a8(g, obj8(g, OBJ_Y_SPEED + 1u));
            g->x = ((uint8_t)g->a & 0x80u) == 0u ? 0x08u : 0x18u;
            set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->x);
            return;
        }
        limit_fall(g);
        move_brake_both(g);
    }
    step_anim(g);
}

static void dash_speed(Game *g, uint8_t which) {
    g->y = which;
    ride_armour_start_dash_speed(g);
}

ROUTINE_RETURNS(ride_armour_dash, OUT_A8) {
    if (enter_state(g)) {
        dash_speed(g, 0u);
        show_pose(g, 6u);
    }
    spawn_ride_armour_slide_dust(g);
    if (wants_to_eject(g)) {
        return;
    }
    if (!is_knocked(g)) {
        if (is_pressed(g, 0x80u)) {
            change_to(g, ARM_JUMP);
            return;
        }
        if (((uint8_t)g->a & 0x40u) != 0u) {
            change_to(g, ARM_DASH_PUNCH);
            return;
        }
        if (has_left_floor(g)) {
            return;
        }
        bool stopped = ((uint8_t)g->a & 0x03u) != 0u;
        if (!stopped) {
            ride_armour_check_dash_held(g);
            stopped = g->z;
        }
        if (!stopped) {
            move_object_x(g);
            add_obj8(g, ARM_DASH_LEFT, -1);
            stopped = (obj8(g, ARM_DASH_LEFT) & 0x80u) != 0u;
        }
        if (stopped) {
            change_to(g, ARM_DASH_END);
            return;
        }
    }
    step_anim(g);
}

ROUTINE_RETURNS(ride_armour_dash_end, OUT_A8) {
    if (enter_state(g)) {
        ready_air_speed(g);
        show_pose(g, 7u);
    }
    if (wants_to_eject(g)) {
        return;
    }
    if (!is_knocked(g)) {
        set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
        if (is_animation_over(g)) {
            change_to(g, ARM_STAND);
            return;
        }
        if (starts_jump_or_punch(g)) {
            return;
        }
        set_a8(g, obj8(g, ARM_HELD));
        if ((obj8(g, ARM_HELD) & 0x03u) != 0u) {
            change_to(g, ARM_WALK);
            return;
        }
    }
    step_anim(g);
}

ROUTINE_RETURNS(ride_armour_dash_punch, OUT_A8) {
    if (enter_state(g)) {
        start_punch(g);
        show_pose(g, 8u);
    }
    add_obj8(g, ARM_DASH_LEFT, -1);
    if (has_left_floor(g)) {
        return;
    }
    if (!is_knocked(g)) {
        set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
        bool over = (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) != 0u;
        if (!over) {
            set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
            over = is_animation_over(g);
        }
        if (over) {
            set_a8(g, obj8(g, ARM_DASH_LEFT));
            g->x = ((uint8_t)g->a & 0x80u) == 0u ? ARM_DASH : ARM_DASH_END;
            set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->x);
            return;
        }
        ride_armour_check_dash_held(g);
        if (!g->z) {
            move_object_x(g);
        }
    }
    step_anim(g);
}

ROUTINE_RETURNS(ride_armour_board, OUT_A8) {
    if (enter_state(g)) {
        show_pose(g, 9u);
    }
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    if (is_animation_over(g)) {
        set_a8(g, obj8(g, ARM_HURT_TIMER));
        if ((uint8_t)g->a == 0u) {
            set_obj8(g, OBJ_INVULNERABLE, 0u);
        }
        set_a8(g, ARM_STAND);
        set_obj8(g, OBJ_SUB_STATE, ARM_STAND);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    uint8_t frame = obj8(g, OBJ_FRAME_FLAGS);
    set_a8(g, (uint8_t)(frame >> 1));
    if ((frame & 1u) != 0u) {
        spawn_ride_armour_step_spark(g);
    }
    step_anim(g);
}

static bool begin_eject(Game *g) {
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj16(g, ARM_SAVED_X_SPEED, 0u);
    set_obj16(g, ARM_SAVED_Y_SPEED, 0u);
    set_obj16(g, ARM_SAVED_ACCEL, 0x0040u);
    if (!has_flag(g, FLAG_KNOCKED)) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x01DCu);
        set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    }
    if (has_flag(g, FLAG_RIDDEN)) {
        if (!has_flag(g, FLAG_KNOCKED)) {
            set_obj16(g, OBJ_Y_SPEED, 0u);
            set_obj16(g, OBJ_Y_ACCEL, 0u);
        }
        ride_armour_dismount_player(g);
    }
    if (has_left_floor(g)) {
        return false;
    }
    start_anim(g, 0x0Au);
    return true;
}

ROUTINE_RETURNS(ride_armour_eject, OUT_A8) {
    if (enter_state(g) && !begin_eject(g)) {
        return;
    }
    if (is_on_floor(g)) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
    if (is_animation_over(g)) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    if (!is_knocked(g)) {
        move_brake_both(g);
    }
    step_anim(g);
}

static void hover(Game *g) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    ride_armour_steer_air(g);
    if ((obj8(g, ARM_HELD) & 0x80u) == 0u || obj8(g, ARM_HOVER) == 0u) {
        return;
    }
    if ((obj8(g, ARM_HOVER) & 0x03u) == 0u) {
        set_a8(g, 0x12u);
        spawn_ride_armour_effect(g);
    }
    add_obj8(g, ARM_HOVER, -1);
    set_obj16(g, OBJ_Y_SPEED, 0x0100u);
}

ROUTINE_RETURNS(ride_armour_fall, OUT_A8) {
    if (enter_state(g)) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
        set_obj8(g, ARM_HOVER, 0x28u);
        add_obj8(g, OBJ_FLOOR_SNAP_OFF, 1);
        if (has_flag(g, FLAG_RIDDEN)) {
            rider_anim(g, 3u);
        }
        start_anim(g, 3u);
    }
    if (has_flag(g, FLAG_RIDDEN) && wants_to_eject(g)) {
        return;
    }
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (is_on_floor(g)) {
        if (has_flag(g, FLAG_RIDDEN)) {
            change_to(g, ARM_LAND);
        } else {
            set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
            shake_on_landing(g);
            change_to(g, ARM_EJECT);
        }
        return;
    }
    if (is_knocked(g)) {
        return;
    }
    if (has_flag(g, FLAG_RIDDEN)) {
        if (is_pressed(g, 0x40u)) {
            change_to(g, ARM_AIR_PUNCH);
            return;
        }
        hover(g);
    }
    limit_fall(g);
    move_brake_both(g);
}

ROUTINE_RETURNS(ride_armour_drill, OUT_A8) {
    switch (obj8(g, OBJ_STEP)) {
    case 0x00u: ride_armour_drill_start(g); break;
    case 0x02u: ride_armour_drill_hold(g); break;
    case 0x04u: ride_armour_drill_lunge(g); break;
    case 0x06u: ride_armour_drill_end(g); break;
    case 0x08u: ride_armour_drill_dash(g); break;
    case 0x0Au: ride_armour_drill_lunge(g); break;
    default: break;
    }
}

ROUTINE_RETURNS(ride_armour_drill_start, OUT_A8) {
    set_obj8(g, OBJ_STEP, 2u);
    start_punch(g);
    show_pose(g, 0x0Bu);
    ride_armour_drill_hold(g);
}

static void drill_move(Game *g, uint8_t step, uint8_t speed, uint8_t pose) {
    set_obj8(g, OBJ_STEP, step);
    if (step == 0x04u) {
        set_a8(g, 0x12u);
        spawn_ride_armour_effect(g);
    }
    dash_speed(g, speed);
    if (step == 0x08u) {
        set_a8(g, FLAG_DRILL_DASH);
        clear_flag(g, FLAG_DRILL_DASH);
    }
    show_pose(g, pose);
}

ROUTINE_RETURNS(ride_armour_drill_hold, OUT_A8) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        play_step_of_arm(g, 0x35u);
    }
    if (wants_to_eject(g)) {
        return;
    }
    if (!is_knocked(g)) {
        ride_armour_read_facing(g);
        set_a8(g, obj8(g, ARM_FLAGS));
        if (has_flag(g, FLAG_DRILL_DASH)) {
            drill_move(g, 0x08u, 0u, 0x0Cu);
            return;
        }
        set_a8(g, obj8(g, ARM_FIRE_STATE));
        if ((uint8_t)g->a == 0u) {
            drill_move(g, 0x04u, 2u, 0x0Fu);
        }
    }
    step_anim(g);
}

ROUTINE_RETURNS(ride_armour_drill_lunge, OUT_A8) {
    spawn_ride_armour_slide_dust(g);
    if (wants_to_eject(g)) {
        return;
    }
    if (!is_knocked(g)) {
        if (has_left_floor(g)) {
            return;
        }
        move_object_x(g);
        ride_armour_check_forward_held(g);
        bool over = !g->z;
        if (!over) {
            add_obj8(g, ARM_DASH_LEFT, -1);
            over = obj8(g, ARM_DASH_LEFT) == 0u;
        }
        if (over) {
            set_obj8(g, OBJ_STEP, 6u);
            show_pose(g, 0x0Eu);
        }
    }
    step_anim(g);
}

ROUTINE_RETURNS(ride_armour_drill_end, OUT_A8) {
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    if (is_animation_over(g)) {
        change_to(g, ARM_STAND);
        return;
    }
    step_anim(g);
}

ROUTINE_RETURNS(ride_armour_drill_dash, OUT_A8) {
    spawn_ride_armour_slide_dust(g);
    if (wants_to_eject(g)) {
        return;
    }
    if (!is_knocked(g)) {
        if (has_left_floor(g)) {
            return;
        }
        move_object_x(g);
        ride_armour_check_dash_held(g);
        bool over = g->z;
        if (!over) {
            add_obj8(g, ARM_DASH_LEFT, -1);
            over = obj8(g, ARM_DASH_LEFT) == 0u;
        }
        if (over) {
            set_obj8(g, OBJ_STEP, 2u);
            show_pose(g, 0x0Bu);
        }
    }
    set_a8(g, obj8(g, ARM_FIRE_STATE));
    if ((uint8_t)g->a == 0u) {
        set_obj8(g, OBJ_STEP, 0x0Au);
        set_a8(g, 0x12u);
        spawn_ride_armour_effect(g);
        dash_speed(g, 2u);
        show_pose(g, 0x10u);
    }
    step_anim(g);
}

ROUTINE(ride_armour_remove) {
    remove_object(g);
}

static void set_rider_effects(Game *g, uint8_t group) {
    set_a8(g, group);
    for (uint32_t i = 0u; i < 3u; i++) {
        set_ram8(g, RIDER_EFFECTS + i * 0x20u + OBJ_GROUP, group);
    }
    for (uint32_t i = 0u; i < 3u; i++) {
        set_ram8(g, RIDER_EFFECTS + i * 0x20u + OBJ_STATE, 0u);
    }
}

ROUTINE_RETURNS(ride_armour_mount_player, OUT_A8) {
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
    g->x = (ram8(g, WRAM_ARMOUR) & 0x01u) != 0u ? 0x6Bu : 0x6Au;
    set_ram8(g, WRAM_PLAYER_SPRITE_SET, (uint8_t)g->x);
    set_rider_effects(g, 0x6Cu);
    g->a = (uint16_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x0100u);
    g->y = g->a;
    load_palette_set(g);
    set_ram16(g, WRAM_PLAYER_TILE_SET, (uint16_t)RIDE_ARMOUR_MOUNT_PLAYER_PLAYER_TILE_SET);
    g->a = (uint16_t)RIDE_ARMOUR_MOUNT_PLAYER_PLAYER_HITBOX;
    set_ram16(g, WRAM_PLAYER_HITBOX, g->a);
    set_a8(g, FLAG_RIDDEN);
    set_flag(g, FLAG_RIDDEN);
    ride_armour_carry_rider(g);
}

ROUTINE(ride_armour_dismount_player) {
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x86u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
    set_ram8(g, WRAM_PLAYER_TERRAIN_OFF, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_OFF, 0u);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
    set_rider_effects(g, 0x5Du);
    g->x = obj16(g, ARM_AIR_SPEED);
    set_ram16(g, WRAM_PLAYER_RUN_SPEED, g->x == 0x0178u ? 0x0178u : 0x0375u);
    set_ram16(g, WRAM_PLAYER_X_SPEED, 0u);
    set_ram16(g, WRAM_PLAYER_Y_SPEED, 0x0553u);
    set_ram16(g, WRAM_PLAYER_HITBOX, (uint16_t)PLAYER_HITBOX_LOW);
    set_ram16(g, WRAM_PLAYER_TILE_SET, (uint16_t)PLAYER_TILES);
    g->x = (ram8(g, WRAM_ARMOUR) & 0x01u) != 0u ? 0x18u : 0x00u;
    set_ram8(g, WRAM_PLAYER_SPRITE_SET, (uint8_t)g->x);
    set_ram8(g, WRAM_PLAYER_X_ACCEL, 0u);
    set_a8(g, 0x40u);
    set_ram8(g, WRAM_PLAYER_Y_ACCEL, 0x40u);
    clear_flag(g, FLAG_RIDDEN);
}

ROUTINE_RETURNS(ride_armour_check_eject, OUT_ZERO) {
    set_a8(g, obj8(g, ARM_HELD));
    g->z = (obj8(g, ARM_HELD) & 0x08u) == 0u;
    if (!g->z) {
        g->z = !is_pressed(g, 0x80u);
    }
}

ROUTINE_RETURNS(ride_armour_set_rider_anim, OUT_A8) {
    g->x = obj8(g, ARM_BLAST_STEP);
    if (g->x == 0u) {
        set_ram8(g, WRAM_PLAYER_SCENE_ANIM, (uint8_t)g->a);
        set_ram8(g, WRAM_PLAYER_STEP, 0u);
    }
}

ROUTINE_RETURNS(ride_armour_set_state, OUT_A) {
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->a);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(ride_armour_set_walk_speed) {
    g->a = is_facing_right(g) ? 0x0178u : 0xFE88u;
    set_obj16(g, OBJ_X_SPEED, g->a);
}

static void steer(Game *g, bool right) {
    uint16_t speed = obj16(g, ARM_AIR_SPEED);
    g->a = right ? speed : (uint16_t)(0u - speed);
    set_obj16(g, OBJ_X_SPEED, g->a);
}

ROUTINE(ride_armour_steer_air) {
    ride_armour_read_facing(g);
    if (!g->z) {
        steer(g, is_facing_right(g));
    }
}

ROUTINE(ride_armour_steer_air_punch) {
    uint8_t side = obj8(g, ARM_HELD) & 0x03u;
    set_a8(g, side);
    if (side != 0u) {
        g->x = side;
        steer(g, side == 1u);
    }
}

ROUTINE_RETURNS(ride_armour_read_facing, OUT_A8 | OUT_ZERO) {
    uint8_t held = obj8(g, ARM_HELD);
    set_a8(g, held);
    g->z = false;
    if ((held & 0x02u) != 0u) {
        set_obj8(g, ARM_FACING, 0u);
    } else if ((held & 0x01u) != 0u) {
        set_a8(g, 0x40u);
        set_obj8(g, ARM_FACING, 0x40u);
    } else {
        g->z = true;
    }
}

ROUTINE_RETURNS(ride_armour_carry_rider, OUT_A) {
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    g->a = obj16(g, OBJ_Y);
    set_ram16(g, WRAM_PLAYER_Y, g->a);
    set_a8(g, obj8(g, ARM_FACING));
    set_ram8(g, WRAM_PLAYER_FACING, (uint8_t)g->a);
}

static bool ignores_dash(Game *g) {
    set_a8(g, obj8(g, ARM_BLAST_STEP));
    return obj8(g, ARM_BLAST_STEP) != 0u || is_knocked(g);
}

static void dash_from_drill(Game *g, bool by_button) {
    set_a8(g, obj8(g, OBJ_STEP));
    if ((uint8_t)g->a != 2u) {
        return;
    }
    if (by_button) {
        set_flag(g, FLAG_BUTTON_DASH);
    } else {
        clear_flag(g, FLAG_BUTTON_DASH);
    }
    set_a8(g, FLAG_DRILL_DASH);
    set_flag(g, FLAG_DRILL_DASH);
}

ROUTINE_RETURNS(ride_armour_check_dash_tap, OUT_A) {
    if (ignores_dash(g)) {
        return;
    }
    g->x = obj8(g, ARM_TAP_STEP);
    if (g->x == 0u) {
        uint8_t side = obj8(g, ARM_PRESSED) & 0x03u;
        set_a8(g, side);
        if (side != 0u) {
            set_obj8(g, ARM_TAP_SIDE, side);
            add_obj8(g, ARM_TAP_STEP, 1);
            set_a8(g, 0x0Cu);
            set_obj8(g, ARM_TAP_TIMER, 0x0Cu);
        }
        return;
    }
    set_a8(g, obj8(g, ARM_TAP_SIDE));
    if (((uint8_t)g->a & obj8(g, ARM_PRESSED)) != 0u) {
        ride_armour_check_can_dash(g);
        if (g->z) {
            if (!g->v) {
                set_a8(g, FLAG_BUTTON_DASH);
                clear_flag(g, FLAG_BUTTON_DASH);
                change_to(g, ARM_DASH);
                return;
            }
            dash_from_drill(g, false);
        }
    }
    add_obj8(g, ARM_TAP_TIMER, -1);
    if (obj8(g, ARM_TAP_TIMER) == 0u) {
        set_obj8(g, ARM_TAP_STEP, 0u);
    }
}

ROUTINE_RETURNS(ride_armour_check_can_dash, OUT_A | OUT_OVERFLOW | OUT_ZERO) {
    uint8_t state = obj8(g, OBJ_SUB_STATE);
    set_a8(g, state);
    g->z = state == ARM_STAND || state == ARM_WALK || state == ARM_LAND || state == ARM_DRILL;
    g->v = state == ARM_DRILL;
}

ROUTINE_RETURNS(ride_armour_check_dash_button, OUT_A) {
    if (ignores_dash(g)) {
        return;
    }
    set_a8(g, obj8(g, ARM_PAD_PRESSED));
    if ((obj8(g, ARM_PAD_PRESSED) & 0x80u) == 0u) {
        return;
    }
    ride_armour_check_can_dash(g);
    if (!g->z) {
        return;
    }
    if (!g->v) {
        set_a8(g, FLAG_BUTTON_DASH);
        set_flag(g, FLAG_BUTTON_DASH);
        change_to(g, ARM_DASH);
        return;
    }
    dash_from_drill(g, true);
}

ROUTINE_RETURNS(ride_armour_blink_rider, OUT_A) {
    if (!has_flag(g, FLAG_RIDDEN)) {
        return;
    }
    uint8_t timer = obj8(g, ARM_HURT_TIMER);
    set_a8(g, timer);
    if (timer != 0u) {
        g->x = 1u;
        set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
        set_a8(g, (uint8_t)(timer >> 1));
        if ((timer & 1u) != 0u) {
            set_ram8(g, WRAM_PLAYER_VISIBLE, 0u);
        }
    }
}

ROUTINE_RETURNS(ride_armour_count_to_blast, OUT_A) {
    set_a8(g, obj8(g, ARM_FLAGS));
    if (!has_flag(g, FLAG_BROKEN)) {
        return;
    }
    add_obj8(g, ARM_BLINK, -1);
    if (obj8(g, ARM_BLINK) != 0u) {
        return;
    }
    set_a8(g, 0x0Eu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    set_a8(g, obj8(g, ARM_BLINK_PERIOD));
    set_obj8(g, ARM_BLINK, (uint8_t)g->a);
    add_obj8(g, ARM_BLINK_PERIOD, -1);
    if (obj8(g, ARM_BLINK_PERIOD) == 0u) {
        set_a8(g, 2u);
        set_obj8(g, ARM_BLAST_STEP, 2u);
    }
}

ROUTINE_RETURNS(ride_armour_blast, OUT_A) {
    switch (obj8(g, ARM_BLAST_STEP)) {
    case 0u: ride_armour_blast_none(g); break;
    case 2u: ride_armour_blast_start(g); break;
    case 4u: ride_armour_blast_burn(g); break;
    default: break;
    }
}

ROUTINE_RETURNS(ride_armour_blast_start, OUT_A) {
    set_obj8(g, ARM_BLAST_STEP, 4u);
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 37u) | obj8(g, ARM_FACING));
    set_obj8(g, ARM_HURT_TIMER, 0xFFu);
    uint8_t width = 0x0Du;
    if (has_flag(g, FLAG_RIDDEN)) {
        ride_armour_dismount_player(g);
        width = 0u;
    }
    set_obj8(g, OBJ_PARAM, width);
    set_a8(g, FLAG_BLOWN);
    set_flag(g, FLAG_BLOWN);
    set_obj8(g, OBJ_VISIBLE, 0u);
    set_a8(g, 0x1Eu);
    set_obj8(g, ARM_DASH_LEFT, 0x1Eu);
    spawn_ride_armour_debris(g);
    spawn_ride_armour_scraps(g);
}

ROUTINE_RETURNS(ride_armour_blast_none, OUT_A) {
    (void)g;
}

ROUTINE_RETURNS(ride_armour_blast_burn, OUT_A) {
    add_obj8(g, ARM_DASH_LEFT, -1);
    if (obj8(g, ARM_DASH_LEFT) == 0u) {
        spawn_explosion(g);
        set_a8(g, 4u);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    uint16_t across = obj8(g, OBJ_PARAM);
    if (is_facing_right(g)) {
        across = (uint16_t)(0u - across);
    }
    set_ram16(g, 0u, (uint16_t)(across - 0x0Du));
    set_ram16(g, 2u, 0u);
    set_ram16(g, 4u, 0x001Fu);
    set_ram16(g, 6u, 0x001Fu);
    set_ram8(g, 8u, 0x07u);
    g->a = 0x0007u;
    check_far_off_screen(g);
    if (!g->c) {
        spawn_random_explosions(g);
    }
}

ROUTINE(ride_armour_knockback) {
    switch (obj8(g, ARM_KNOCKBACK)) {
    case 0u: ride_armour_knockback_none(g); break;
    case 2u: ride_armour_knockback_start(g); break;
    case 4u: ride_armour_knockback_slide(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_knockback_start) {
    set_obj8(g, ARM_KNOCKBACK, 4u);
    set_obj16(g, ARM_SAVED_X_SPEED, obj16(g, OBJ_X_SPEED));
    set_obj16(g, ARM_SAVED_Y_SPEED, obj16(g, OBJ_Y_SPEED));
    set_obj16(g, ARM_SAVED_ACCEL, obj16(g, OBJ_Y_ACCEL));
    set_obj16(g, OBJ_X_SPEED, obj16(g, ARM_BLAST_STEP) & 0xFF00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x4040u);
    set_obj8(g, OBJ_TILE_SET, 0u);
}

ROUTINE(ride_armour_knockback_none) {
    (void)g;
}

ROUTINE(ride_armour_knockback_slide) {
    if (is_facing_right(g)) {
        move_brake_y_speed_x(g);
    } else {
        move_brake_both(g);
    }
    uint16_t speed = obj16(g, OBJ_X_SPEED);
    if ((speed & 0x8000u) != 0u) {
        speed = (uint16_t)(0u - speed);
    }
    if (speed < 0x0040u) {
        clear_flag(g, FLAG_KNOCKED);
        set_obj8(g, ARM_KNOCKBACK, 0u);
        set_obj16(g, OBJ_X_SPEED, obj16(g, ARM_SAVED_X_SPEED));
        set_obj16(g, OBJ_Y_ACCEL, obj16(g, ARM_SAVED_ACCEL));
    }
    if (is_on_floor(g)) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
        spawn_ride_armour_slide_dust(g);
    }
}

ROUTINE_RETURNS(ride_armour_spawn_shot, OUT_A8) {
    set_ram8(g, 0u, (uint8_t)g->a);
    find_shot_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_a8(g, ram8(g, 0u));
        set_ram8(g, g->x + OBJ_TYPE, (uint8_t)g->a);
    }
    g->x &= 0xFFu;
}

ROUTINE_RETURNS(ride_armour_check_far_away, OUT_A | OUT_CARRY) {
    g->a = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X) + 0x80u);
    g->c = g->a >= 0x0200u;
    if (!g->c) {
        g->a = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y) + 0x80u);
        g->c = g->a >= 0x01E0u;
    }
}

ROUTINE_RETURNS(ride_armour_check_dash_held, OUT_A8 | OUT_ZERO) {
    bool latched = has_flag(g, FLAG_BUTTON_DASH);
    uint8_t side = is_facing_right(g) == latched ? 0x02u : 0x01u;
    if (!latched) {
        set_a8(g, side);
        g->z = (obj8(g, ARM_HELD) & side) == 0u;
        return;
    }
    if ((obj8(g, ARM_HELD) & side) != 0u) {
        set_a8(g, 0u);
        g->z = true;
        return;
    }
    set_a8(g, obj8(g, ARM_PAD_HELD));
    g->z = (obj8(g, ARM_PAD_HELD) & 0x80u) == 0u;
}

ROUTINE_RETURNS(ride_armour_check_forward_held, OUT_A8 | OUT_ZERO) {
    uint8_t side = is_facing_right(g) ? 0x02u : 0x01u;
    set_a8(g, side);
    g->z = (obj8(g, ARM_HELD) & side) == 0u;
}

static void throw_debris(Game *g, uint16_t count) {
    for (uint16_t left = (uint16_t)(count + 1u); left != 0u; left--) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, ram8(g, 1u));
        set_ram8(g, slot + OBJ_PARAM, ram8(g, 0u));
        add_ram8(g, 0u, 1);
        set_ram8(g, slot + OBJ_ATTR, obj8(g, ARM_FACING) | 0x30u);
        set_ram8(g, slot + OBJ_X_ACCEL, 0u);
        set_ram8(g, slot + OBJ_Y_ACCEL, 0x30u);
        set_ram16(g, slot + OBJ_SPAWN_FLAG, 0u);
        copy_position(g);
        random(g);
        set_ram16(g, slot + OBJ_X_SPEED, rom16(g, SPAWN_RIDE_ARMOUR_DEBRIS_DATA + (g->a & 6u)));
        random(g);
        set_ram16(g, slot + OBJ_Y_SPEED, rom16(g, SPAWN_RIDE_ARMOUR_DEBRIS_DATA_2 + (g->a & 6u)));
    }
    g->x &= 0xFFu;
}

ROUTINE(spawn_ride_armour_pieces) {
    set_ram8(g, 0u, 0u);
    set_ram8(g, 1u, 0x37u);
    throw_debris(g, 1u);
}

ROUTINE(spawn_ride_armour_debris) {
    play_sound_here(g, 0x29u);
    set_ram8(g, 0u, 0x38u);
    set_ram8(g, 1u, 0x2Bu);
    throw_debris(g, 8u);
}

ROUTINE_RETURNS(spawn_ride_armour_scraps, OUT_A) {
    for (int number = 7; number >= 0; number--) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x2Bu);
        set_ram8(g, slot + OBJ_PARAM, (uint8_t)((number & 1) + 0x3F));
        set_ram8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, slot + OBJ_X_ACCEL, 0u);
        set_ram8(g, slot + OBJ_Y_ACCEL, 0x30u);
        copy_position(g);
        random(g);
        set_ram16(g, slot + OBJ_X_SPEED, rom16(g, SPAWN_RIDE_ARMOUR_SCRAPS_DATA + (g->a & 6u)));
        random(g);
        g->a = rom16(g, SPAWN_RIDE_ARMOUR_SCRAPS_DATA_2 + (g->a & 6u));
        set_ram16(g, slot + OBJ_Y_SPEED, g->a);
    }
    g->x &= 0xFFu;
}

ROUTINE_RETURNS(spawn_ride_armour_effect, OUT_A) {
    set_ram8(g, 0u, (uint8_t)g->a);
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x2Cu);
        set_ram8(g, slot + OBJ_PARAM, ram8(g, 0u));
        set_ram8(g, slot + OBJ_LAYER, 4u);
        set_ram8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, ARM_FACING));
        g->a = g->dp;
        set_ram16(g, slot + OBJ_SPAWN_FLAG, g->dp);
    }
    g->x &= 0xFFu;
}

ROUTINE_RETURNS(spawn_ride_armour_step_spark, OUT_A8) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x10u);
        set_ram8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, ARM_FACING));
        set_a8(g, 0x13u);
        set_ram8(g, slot + OBJ_PARAM, 0x13u);
        copy_position(g);
    }
    g->x &= 0xFFu;
}

static void start_dust(Game *g, uint16_t slot) {
    add_ram8(g, slot + OBJ_ACTIVE, 1);
    set_ram8(g, slot + OBJ_TYPE, 0x09u);
    set_ram8(g, slot + OBJ_PARAM, 0u);
    set_ram16(g, slot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x1Cu));
}

ROUTINE(spawn_ride_armour_landing_dust) {
    for (int number = 1; number >= 0; number--) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t slot = g->x;
        start_dust(g, slot);
        random(g);
        uint16_t across = (uint16_t)((g->a & 7u) + 8u);
        if (number != 1) {
            across = (uint16_t)(0u - across);
        }
        set_ram16(g, slot + OBJ_X, (uint16_t)(across + obj16(g, OBJ_X)));
    }
    g->x &= 0xFFu;
}

ROUTINE(spawn_ride_armour_slide_dust) {
    if (obj8(g, ARM_DUST) >= 4u || (ram8(g, WRAM_FRAME_COUNTER) & 0x03u) != 0u) {
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        add_obj8(g, ARM_DUST, 1);
        start_dust(g, g->x);
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    }
    g->x &= 0xFFu;
}

ROUTINE_RETURNS(ride_armour_read_fire_hold, OUT_A) {
    if (is_knocked(g)) {
        return;
    }
    switch (obj8(g, ARM_FIRE_STATE)) {
    case 0u: ride_armour_fire_released(g); break;
    case 2u: ride_armour_fire_counting(g); break;
    case 4u: ride_armour_fire_held(g); break;
    default: break;
    }
}

static bool is_holding_fire(Game *g) {
    set_a8(g, obj8(g, ARM_HELD));
    return (obj8(g, ARM_HELD) & 0x40u) != 0u;
}

ROUTINE_RETURNS(ride_armour_fire_released, OUT_A) {
    if (is_holding_fire(g)) {
        set_obj8(g, ARM_FIRE_STATE, 2u);
        set_a8(g, 0x3Cu);
        set_obj8(g, ARM_FIRE_TIMER, 0x3Cu);
    }
}

ROUTINE_RETURNS(ride_armour_fire_counting, OUT_A) {
    if (!is_holding_fire(g)) {
        set_obj8(g, ARM_FIRE_STATE, 0u);
        return;
    }
    add_obj8(g, ARM_FIRE_TIMER, -1);
    if (obj8(g, ARM_FIRE_TIMER) == 0u) {
        set_a8(g, 4u);
        set_obj8(g, ARM_FIRE_STATE, 4u);
    }
}

ROUTINE_RETURNS(ride_armour_fire_held, OUT_A) {
    if (!is_holding_fire(g)) {
        set_obj8(g, ARM_FIRE_STATE, 0u);
    }
}

ROUTINE(ride_armour_start_dash_speed) {
    uint8_t which = (uint8_t)g->y;
    uint16_t speed = rom16(g, RIDE_ARMOUR_START_DASH_SPEED_DATA + which);
    set_obj16(g, ARM_AIR_SPEED, speed);
    set_obj16(g, OBJ_X_SPEED, is_facing_right(g) ? speed : (uint16_t)(0u - speed));
    set_obj8(g, OBJ_TILE_SET, 0u);
    g->y = (uint8_t)(which >> 1);
    set_obj8(g, ARM_DASH_LEFT, rom8(g, RIDE_ARMOUR_START_DASH_SPEED_DATA_2 + g->y));
    play_sound_centred(g, 0x30u);
}
