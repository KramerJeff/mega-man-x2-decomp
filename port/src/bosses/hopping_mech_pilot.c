#include "hopping_mech_common.h"

#define BUSY 0x33u
#define BASE_ATTR 0x35u
#define TIMER 0x36u
#define AIR_STEP 0x39u
#define ATTACK_ROW 0x3Au
#define ATTACK_PLACE 0x3Bu
#define MACHINE 0x3Cu
#define DRIVE_POSE 0x3Eu
#define MIRROR 0x40u
#define SAVED_CAMERA_MAX_X WRAM_BOSS_VARS + 97u
#define SAVED_CAMERA_MIN_Y WRAM_BOSS_VARS + 99u
#define SAVED_CAMERA_MAX_Y WRAM_BOSS_VARS + 101u
#define SAVED_HEALTH WRAM_BOSS_VARS + 103u
#define WALL_PALETTE 0x05D040u

static void next_step(Game *g) {
    add_obj8(g, OBJ_STEP, 2);
}

static void next_air_step(Game *g) {
    add_obj8(g, AIR_STEP, 2);
}

static bool mirrored(const Game *g) {
    return (obj8(g, OBJ_ATTR) & MIRROR) != 0u;
}

static void set_attr_bits(Game *g, uint8_t bits) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | bits));
}

static void clear_attr_bits(Game *g, uint8_t bits) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~bits));
}

static void turn_round(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) ^ MIRROR));
}

static void face_left_of_player(Game *g) {
    set_attr_bits(g, MIRROR);
    if (ram16(g, WRAM_PLAYER_X) < obj16(g, OBJ_X)) {
        clear_attr_bits(g, MIRROR);
    }
}

static void stop_x(Game *g) {
    set_obj16(g, OBJ_X_SPEED, 0u);
}

static void stop_y(Game *g) {
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

static void claim_machine(Game *g, uint8_t param) {
    do {
        find_enemy_slot(g);
    } while (!g->z);
    uint16_t machine = g->x;
    add_ram8(g, machine + OBJ_ACTIVE, 1);
    set_ram8(g, machine + OBJ_TYPE, 0x14u);
    set_ram8(g, machine + OBJ_PARAM, param);
    set_obj16(g, MACHINE, machine);
    set_ram16(g, machine + MECH_PARENT, g->dp);
}

static void start_jump(Game *g, uint16_t y_speed) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj16(g, OBJ_X_SPEED, mirrored(g) ? 0x0140u : 0xFEC0u);
    set_obj16(g, OBJ_Y_SPEED, y_speed);
    start_anim(g, 0x0Du);
    set_obj8(g, OBJ_Y_ACCEL, 0x30u);
    next_step(g);
}

static void drive_pose(Game *g, uint8_t animation) {
    start_anim(g, animation);
    set_obj8(g, DRIVE_POSE, 0u);
}

static void check_ahead(Game *g, uint16_t distance) {
    g->a = distance;
    check_ahead_off_screen(g);
}

ROUTINE(update_hopping_mech_pilot) {
    set_attr_bits(g, obj8(g, BASE_ATTR));
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: hopping_mech_pilot_enter(g); break;
    case 2u: hopping_mech_pilot_run(g); break;
    case 4u: hopping_mech_pilot_destroyed(g); break;
    default: break;
    }
    if (obj8(g, OBJ_STATE) != 4u && obj8(g, BUSY) == 0u) {
        take_shot_hits(g);
        if (!g->z) {
            clear_attr_bits(g, 0x0Eu);
            if ((obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
            }
        }
        hurt_player_on_touch(g);
    }
    if (obj8(g, OBJ_CONTACT) != 0u && (ram8(g, WRAM_FRAME_COUNTER) & 0x01u) != 0u) {
        return;
    }
    if (obj8(g, OBJ_STATE) != 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(hopping_mech_pilot_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: hopping_mech_pilot_spawn_machine(g); break;
    case 2u: hopping_mech_pilot_wait_for_player(g); break;
    case 4u: hopping_mech_pilot_start(g); break;
    default: break;
    }
}

ROUTINE(hopping_mech_pilot_spawn_machine) {
    if ((obj8(g, OBJ_PARAM) & 0x0Fu) == 0u) {
        claim_machine(g, 0u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_SUB_STATE, 2u);
    hopping_mech_pilot_wait_for_player(g);
}

ROUTINE(hopping_mech_pilot_wait_for_player) {
    uint16_t past = (uint16_t)(obj16(g, OBJ_X) - 0x80u - ram16(g, WRAM_PLAYER_X));
    if ((past & 0x8000u) == 0u) {
        return;
    }
    set_ram16(g, SAVED_CAMERA_MAX_X, ram16(g, WRAM_CAMERA_TARGET_MAX_X));
    set_ram16(g, SAVED_CAMERA_MIN_Y, ram16(g, WRAM_CAMERA_TARGET_MIN_Y));
    set_ram16(g, SAVED_CAMERA_MAX_Y, ram16(g, WRAM_CAMERA_TARGET_MAX_Y));
    uint16_t left = (uint16_t)(obj16(g, OBJ_X) - 0xA0u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, left);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, left);
    uint16_t top = (uint16_t)(obj16(g, OBJ_Y) - 0x60u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, top);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, top);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    player_enter_door(g);
    add_ram8(g, WRAM_PLAYER_INVULNERABLE, 1);
}

ROUTINE(hopping_mech_pilot_start) {
    if ((uint16_t)(obj16(g, OBJ_X) - 0xA0u) != ram16(g, WRAM_CAMERA_X)) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) + 2u));
    set_obj8(g, BASE_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & 0x0Eu));
    set_obj8(g, OBJ_HEALTH, 0x24u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x30u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_CONTACT, 0u);
    set_obj16(g, TIMER, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HOPPING_MECH_PILOT_START_HITBOX);
    start_anim(g, 0x18u);
    set_attr_bits(g, (uint8_t)(obj8(g, OBJ_PARAM) & MIRROR));
    if ((obj8(g, OBJ_PARAM) & 0x0Fu) == 0u) {
        go_sub_state(g, 0x0Cu);
        set_obj8(g, AIR_STEP, 0u);
        set_obj8(g, ATTACK_PLACE, 0u);
        set_obj8(g, ATTACK_ROW, 4u);
    } else {
        set_obj16(g, OBJ_X, (uint16_t)(obj16(g, OBJ_X) + 0x20u));
        set_obj16(g, OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x90u));
        stop_x(g);
        stop_y(g);
        player_leave_door(g);
        set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, AIR_STEP, 0u);
        set_obj8(g, ATTACK_PLACE, 0u);
        add_obj8(g, TIMER, 1);
        set_obj8(g, ATTACK_ROW, 7u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    hopping_mech_pilot_run(g);
}

ROUTINE(hopping_mech_pilot_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: hopping_mech_pilot_choose_attack(g); break;
    case 0x2u: hopping_mech_pilot_low_hop(g); break;
    case 0x4u: hopping_mech_pilot_high_hop(g); break;
    case 0x6u: hopping_mech_pilot_dive(g); break;
    case 0x8u: hopping_mech_pilot_call_machine(g); break;
    case 0xAu: hopping_mech_pilot_rest(g); break;
    case 0xCu: hopping_mech_pilot_entrance(g); break;
    case 0xEu: hopping_mech_pilot_leave_machine(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(hopping_mech_pilot_choose_attack) {
    face_left_of_player(g);
    set_obj8(g, ATTACK_PLACE, 0u);
    random(g);
    g->x = (uint8_t)((g->a >> 8) & 0x0Fu);
    uint8_t row = rom8(g, HOPPING_MECH_PILOT_CHOOSE_ATTACK_DATA + g->x);
    set_obj8(g, ATTACK_ROW, row);
    g->x = row;
    set_obj8(g, OBJ_SUB_STATE, rom8(g, HOPPING_MECH_PILOT_CHOOSE_ATTACK_SUB_STATE + row));
}

ROUTINE(hopping_mech_pilot_low_hop) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: hopping_mech_pilot_low_hop_begin(g); break;
    case 2u: hopping_mech_pilot_rise(g); break;
    case 4u: hopping_mech_pilot_fall(g); break;
    case 6u: hopping_mech_pilot_land(g); break;
    default: break;
    }
}

ROUTINE(hopping_mech_pilot_low_hop_begin) {
    start_jump(g, 0x0400u);
}

ROUTINE(hopping_mech_pilot_high_hop) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: hopping_mech_pilot_high_hop_begin(g); break;
    case 2u: hopping_mech_pilot_rise(g); break;
    case 4u: hopping_mech_pilot_fall(g); break;
    case 6u: hopping_mech_pilot_land(g); break;
    default: break;
    }
}

ROUTINE(hopping_mech_pilot_high_hop_begin) {
    start_jump(g, 0x0500u);
}

ROUTINE(hopping_mech_pilot_dive) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: hopping_mech_pilot_dive_jump(g); break;
    case 2u: hopping_mech_pilot_rise(g); break;
    case 4u: hopping_mech_pilot_dive_from_air(g); break;
    default: break;
    }
}

ROUTINE(hopping_mech_pilot_dive_jump) {
    start_jump(g, 0x0500u);
}

ROUTINE(hopping_mech_pilot_dive_from_air) {
    g->x = obj8(g, AIR_STEP);
    switch (g->x) {
    case 0u: hopping_mech_pilot_hang_begin(g); break;
    case 2u: hopping_mech_pilot_hang_aim(g); break;
    case 4u: hopping_mech_pilot_dive_fall(g); break;
    default: break;
    }
}

ROUTINE(hopping_mech_pilot_hang_begin) {
    start_anim(g, 0x0Au);
    next_air_step(g);
    set_obj8(g, TIMER, 0x50u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HOPPING_MECH_PILOT_HANG_BEGIN_HITBOX);
    hopping_mech_pilot_hang_aim(g);
}

ROUTINE(hopping_mech_pilot_hang_aim) {
    if (!timer_ran_out(g, TIMER)) {
        return;
    }
    check_ahead(g, 0x0060u);
    if (g->c) {
        turn_round(g);
    }
    uint8_t chance = (uint8_t)(random8(g) & 0x03u);
    set_obj8(g, OBJ_X_SPEED, chance);
    uint8_t record = (uint8_t)(chance * 5u);
    g->x = record;
    uint16_t x_speed = rom16(g, HOPPING_MECH_PILOT_HANG_AIM_X_SPEED + record);
    set_obj16(g, OBJ_X_SPEED, mirrored(g) ? x_speed : (uint16_t)(0u - x_speed));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, HOPPING_MECH_PILOT_HANG_AIM_Y_SPEED + record));
    g->c = false;
    check_ahead(g, rom8(g, HOPPING_MECH_PILOT_HANG_AIM_DATA + record));
    if (g->c) {
        set_obj8(g, TIMER, 0x0Au);
        return;
    }
    start_anim(g, 0x0Bu);
    next_air_step(g);
}

ROUTINE(hopping_mech_pilot_dive_fall) {
    move_object(g);
    if ((uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x00C0u) < obj16(g, OBJ_Y)) {
        hopping_mech_pilot_next_attack(g);
    }
}

ROUTINE(hopping_mech_pilot_call_machine) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: hopping_mech_pilot_drop_out(g); break;
    case 2u: hopping_mech_pilot_fall_away(g); break;
    case 4u: hopping_mech_pilot_wait_machine(g); break;
    case 6u: hopping_mech_pilot_ride(g); break;
    default: break;
    }
}

ROUTINE(hopping_mech_pilot_drop_out) {
    hopping_mech_pilot_spawn_debris(g);
    hopping_mech_pilot_spawn_debris(g);
    hopping_mech_pilot_spawn_debris(g);
    stop_x(g);
    set_obj8(g, OBJ_STEP, 2u);
    hopping_mech_pilot_fall_away(g);
}

ROUTINE(hopping_mech_pilot_fall_away) {
    move_object(g);
    if ((uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x0100u) < obj16(g, OBJ_Y)) {
        g->x = (uint8_t)(random8(g) & 0x06u);
        set_obj16(g, TIMER, rom16(g, HOPPING_MECH_PILOT_FALL_AWAY_DATA + g->x));
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(hopping_mech_pilot_wait_machine) {
    add_obj16(g, TIMER, -1);
    if (obj16(g, TIMER) != 0u) {
        return;
    }
    claim_machine(g, 2u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_STEP, 6u);
    set_obj8(g, AIR_STEP, 0u);
}

ROUTINE(hopping_mech_pilot_ride) {
    g->x = obj8(g, AIR_STEP);
    switch (g->x) {
    case 0u: hopping_mech_pilot_climb_in(g); break;
    case 2u: hopping_mech_pilot_climb_in_wait(g); break;
    case 4u: hopping_mech_pilot_drive(g); break;
    default: break;
    }
    uint16_t machine = obj16(g, MACHINE);
    set_obj16(g, OBJ_X, ram16(g, (uint16_t)(machine + OBJ_X)));
    set_obj16(g, OBJ_Y, ram16(g, (uint16_t)(machine + OBJ_Y)));
    g->x = (uint8_t)machine;
    g->y &= 0xFFu;
}

ROUTINE(hopping_mech_pilot_climb_in) {
    set_obj8(g, AIR_STEP, 2u);
    g->x = obj16(g, MACHINE);
    add_ram8(g, (uint16_t)(g->x + OBJ_VISIBLE), 1);
    add_obj8(g, BUSY, 1);
    set_obj8(g, OBJ_LAYER, 6u);
    start_anim(g, 0x1Au);
    hopping_mech_pilot_climb_in_wait(g);
}

ROUTINE(hopping_mech_pilot_climb_in_wait) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, BUSY, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HOPPING_MECH_PILOT_CLIMB_IN_WAIT_HITBOX);
    set_ram8(g, SAVED_HEALTH, obj8(g, OBJ_HEALTH));
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, AIR_STEP, 4u);
    set_obj8(g, DRIVE_POSE, 0u);
    start_anim(g, 0x1Bu);
}

ROUTINE(hopping_mech_pilot_drive) {
    clear_attr_bits(g, MIRROR);
    uint16_t machine = obj16(g, MACHINE);
    set_attr_bits(g, (uint8_t)(ram8(g, (uint16_t)(machine + OBJ_ATTR)) & MIRROR));
    if ((ram8(g, (uint16_t)(machine + MECH_FLAGS)) & 0x01u) != 0u) {
        add_obj8(g, BUSY, 1);
    }
    g->x = obj8(g, DRIVE_POSE);
    g->y &= 0xFFu;
    switch (g->x) {
    case 0x0u: hopping_mech_pilot_read_machine_move(g); break;
    case 0x2u: hopping_mech_pilot_drive_pose_1b(g); break;
    case 0x4u: hopping_mech_pilot_drive_pose_1d(g); break;
    case 0x6u: hopping_mech_pilot_drive_pose_1e(g); break;
    case 0x8u: hopping_mech_pilot_drive_pose_keep(g); break;
    case 0xAu: hopping_mech_pilot_drive_pose_1f(g); break;
    default: break;
    }
}

ROUTINE(hopping_mech_pilot_read_machine_move) {
    uint16_t machine = obj16(g, MACHINE);
    uint8_t pose = ram8(g, (uint16_t)(machine + MECH_POSE));
    if (pose != ram8(g, (uint16_t)(machine + MECH_LAST_POSE))) {
        set_obj8(g, DRIVE_POSE, pose);
    }
    g->x = (uint8_t)machine;
    g->y &= 0xFFu;
}

ROUTINE(hopping_mech_pilot_drive_pose_1b) {
    drive_pose(g, 0x1Bu);
}

ROUTINE(hopping_mech_pilot_drive_pose_1d) {
    drive_pose(g, 0x1Du);
}

ROUTINE(hopping_mech_pilot_drive_pose_1e) {
    drive_pose(g, 0x1Eu);
}

ROUTINE(hopping_mech_pilot_drive_pose_keep) {
    set_obj8(g, DRIVE_POSE, 0u);
}

ROUTINE(hopping_mech_pilot_drive_pose_1f) {
    drive_pose(g, 0x1Fu);
}

ROUTINE(hopping_mech_pilot_rest) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: hopping_mech_pilot_rest_begin(g); break;
    case 2u: hopping_mech_pilot_rest_wait(g); break;
    default: break;
    }
}

ROUTINE(hopping_mech_pilot_rest_begin) {
    start_anim(g, 0x18u);
    next_step(g);
    set_obj8(g, TIMER, 0x28u);
    hopping_mech_pilot_rest_wait(g);
}

ROUTINE(hopping_mech_pilot_rest_wait) {
    if (timer_ran_out(g, TIMER)) {
        hopping_mech_pilot_next_attack(g);
    }
}

ROUTINE(hopping_mech_pilot_fall) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    move_fall(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) != 0u) {
        check_x_speed_small(g);
        if (!g->z) {
            turn_round(g);
        }
        start_anim(g, 0x0Eu);
        next_step(g);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) != 0u) {
        stop_x(g);
    }
    step_anim(g);
    if (((uint16_t)(0xF800u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xF800u);
    }
}

ROUTINE(hopping_mech_pilot_land) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)HOPPING_MECH_PILOT_START_HITBOX);
    face_left_of_player(g);
    hopping_mech_pilot_next_attack(g);
    start_anim(g, 0x18u);
}

ROUTINE(hopping_mech_pilot_rise) {
    g->x = obj8(g, AIR_STEP);
    switch (g->x) {
    case 0u: hopping_mech_pilot_rise_turn(g); break;
    case 2u: hopping_mech_pilot_rise_crouch(g); break;
    case 4u: hopping_mech_pilot_rise_air(g); break;
    default: break;
    }
}

ROUTINE(hopping_mech_pilot_rise_turn) {
    set_obj8(g, AIR_STEP, 2u);
    check_ahead(g, 0x0040u);
    if (g->c) {
        turn_round(g);
        set_obj16(g, OBJ_X_SPEED, (uint16_t)(0u - obj16(g, OBJ_X_SPEED)));
    }
    hopping_mech_pilot_rise_crouch(g);
}

ROUTINE(hopping_mech_pilot_rise_crouch) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        g->c = mirrored(g);
        set_obj16(g, OBJ_HITBOX, (uint16_t)HOPPING_MECH_PILOT_RISE_CROUCH_HITBOX);
        set_obj8(g, AIR_STEP, 4u);
    }
}

ROUTINE(hopping_mech_pilot_rise_air) {
    move_fall(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u) == 0u) {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) != 0u) {
            stop_x(g);
        } else if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
            return;
        }
    }
    stop_y(g);
    next_step(g);
    set_obj8(g, AIR_STEP, 0u);
}

ROUTINE(hopping_mech_pilot_entrance) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: hopping_mech_pilot_entrance_begin(g); break;
    case 0x2u: hopping_mech_pilot_break_wall(g); break;
    case 0x4u: hopping_mech_pilot_entrance_rise(g); break;
    case 0x6u: hopping_mech_pilot_entrance_fall(g); break;
    case 0x8u: hopping_mech_pilot_entrance_end(g); break;
    case 0xAu: hopping_mech_pilot_ride(g); break;
    default: break;
    }
}

ROUTINE(hopping_mech_pilot_entrance_begin) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_attr_bits(g, MIRROR);
    set_obj16(g, OBJ_X, (uint16_t)(obj16(g, OBJ_X) - 0x20u));
    set_obj16(g, OBJ_X_SPEED, 0x0140u);
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    set_obj8(g, OBJ_Y_ACCEL, 0x30u);
    set_obj8(g, BUSY, 1u);
    start_anim(g, 0x13u);
    next_step(g);
    play_sound_here(g, 0x75u);
    hopping_mech_pilot_break_wall(g);
}

ROUTINE(hopping_mech_pilot_break_wall) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        play_sound_here(g, 0x75u);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        static const uint8_t pieces[7] = {0x34u, 0x35u, 0x35u, 0x35u, 0x36u, 0x36u, 0x36u};
        set_a8(g, 4u);
        change_blocks(g);
        set_ram8(g, 0x0000u, 0u);
        for (int i = 0; i < 7; i++) {
            g->y = pieces[i];
            spawn_debris_tinted(g);
        }
        play_sound_here(g, 0x2Cu);
        hopping_mech_pilot_stop_palette_zone(g);
        hopping_mech_pilot_load_palette(g);
        set_obj8(g, ATTACK_PLACE, 0u);
        set_obj8(g, AIR_STEP, 0u);
        set_obj8(g, ATTACK_ROW, 4u);
        start_anim(g, 0x0Du);
        next_step(g);
    }
    step_anim(g);
}

ROUTINE(hopping_mech_pilot_entrance_rise) {
    move_fall(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u) == 0u && (obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
        return;
    }
    stop_y(g);
    next_step(g);
}

ROUTINE(hopping_mech_pilot_entrance_fall) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    move_fall(g);
    probe_terrain_long(g);
    if ((uint8_t)g->a == 0x3Bu) {
        next_step(g);
        set_obj8(g, OBJ_CONTACT, 0x3Cu);
    }
}

ROUTINE(hopping_mech_pilot_entrance_end) {
    if (timer_ran_out(g, OBJ_CONTACT)) {
        next_step(g);
        set_obj8(g, AIR_STEP, 0u);
        player_leave_door(g);
        set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
    }
}

ROUTINE(hopping_mech_pilot_leave_machine) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)HOPPING_MECH_PILOT_START_HITBOX);
    set_obj8(g, OBJ_HEALTH, ram8(g, SAVED_HEALTH));
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    start_anim(g, 0x18u);
    set_obj8(g, OBJ_LAYER, 0u);
    go_sub_state(g, 4u);
    set_obj8(g, AIR_STEP, 0u);
    set_obj8(g, BUSY, 0u);
}

ROUTINE(check_ahead_off_screen) {
    uint16_t ahead = mirrored(g) ? g->a : (uint16_t)(0u - g->a);
    g->x = (uint16_t)(ahead + obj16(g, OBJ_X) + (g->c ? 1u : 0u));
    g->y = obj16(g, OBJ_Y);
    check_point_off_screen(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(check_point_off_screen) {
    g->a = (uint16_t)(g->x - ram16(g, WRAM_CAMERA_X));
    g->c = g->a >= 0x0100u;
    if (!g->c) {
        g->a = (uint16_t)(g->y - ram16(g, WRAM_CAMERA_Y));
        g->c = g->a >= 0x00E0u;
    }
}

ROUTINE(hopping_mech_pilot_next_attack) {
    add_obj8(g, ATTACK_PLACE, 1);
    g->x = (uint8_t)(obj8(g, ATTACK_PLACE) + obj8(g, ATTACK_ROW));
    set_obj8(g, OBJ_SUB_STATE, rom8(g, HOPPING_MECH_PILOT_CHOOSE_ATTACK_SUB_STATE + g->x));
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, AIR_STEP, 0u);
}

ROUTINE(hopping_mech_pilot_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: hopping_mech_pilot_destroyed_begin(g); break;
    case 2u: hopping_mech_pilot_explode(g); break;
    default: break;
    }
}

ROUTINE(hopping_mech_pilot_destroyed_begin) {
    set_obj8(g, OBJ_CONTACT, 0xB4u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    hopping_mech_pilot_explode(g);
}

ROUTINE(hopping_mech_pilot_explode) {
    set_ram16(g, 0x0000u, 0xFFFCu);
    set_ram16(g, 0x0002u, 0u);
    set_ram16(g, 0x0004u, 0x0010u);
    set_ram16(g, 0x0006u, 0x0010u);
    set_ram8(g, 0x0008u, 0x0Fu);
    spawn_random_explosions(g);
    if (!timer_ran_out(g, OBJ_CONTACT)) {
        return;
    }
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, SAVED_CAMERA_MAX_X));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, SAVED_CAMERA_MIN_Y));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, SAVED_CAMERA_MAX_Y));
    set_a8(g, 1u);
    drop_random_item(g);
    remove_object(g);
}

ROUTINE(hopping_mech_pilot_spawn_debris) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t debris = g->x;
        add_ram8(g, debris + OBJ_ACTIVE, 1);
        set_ram8(g, debris + OBJ_TYPE, 0x2Bu);
        uint32_t kind = (uint32_t)(random8(g) & 0x07u) * 8u;
        set_ram16(g, debris + OBJ_X_SPEED, rom16(g, HOPPING_MECH_PILOT_SPAWN_DEBRIS_DATA_2 + kind));
        set_ram16(g, debris + OBJ_Y_SPEED, rom16(g, HOPPING_MECH_PILOT_SPAWN_DEBRIS_DATA_3 + kind));
        set_ram16(g, debris + OBJ_X,
                  (uint16_t)(obj16(g, OBJ_X) + rom16(g, HOPPING_MECH_PILOT_SPAWN_DEBRIS_DATA_4 + kind)));
        set_ram16(g, debris + OBJ_Y, obj16(g, OBJ_Y));
        set_ram16(g, debris + OBJ_SPAWN_FLAG, 0u);
        set_ram8(g, debris + OBJ_ATTR, (uint8_t)(ram8(g, WRAM_SPRITE_SET_ATTR + 18u)
                                                 | rom8(g, HOPPING_MECH_PILOT_SPAWN_DEBRIS_DATA_5 + kind)));
        uint8_t look = (uint8_t)(random8(g) & 0x07u);
        set_ram8(g, debris + OBJ_PARAM, rom8(g, HOPPING_MECH_PILOT_SPAWN_DEBRIS_DATA + look));
        set_ram8(g, debris + OBJ_X_ACCEL, 0u);
        set_ram8(g, debris + OBJ_Y_ACCEL, 0x40u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(hopping_mech_pilot_stop_palette_zone) {
    for (uint16_t effect = 0x1818u; effect < 0x1D18u; effect = (uint16_t)(effect + 0x20u)) {
        if (ram16(g, effect + OBJ_ACTIVE) != 0u && ram8(g, effect + OBJ_TYPE) == 0x33u
            && ram8(g, effect + OBJ_PARAM) == 0x1Eu) {
            set_ram16(g, effect + OBJ_ACTIVE, 0u);
        }
    }
    g->x = 0x18u;
    g->y &= 0xFFu;
}

ROUTINE(hopping_mech_pilot_load_palette) {
    set_obj16(g, AIR_STEP, (uint16_t)WALL_PALETTE);
    set_obj8(g, ATTACK_PLACE, (uint8_t)(WALL_PALETTE >> 16));
    for (uint32_t at = 0u; at < 0x20u; at += 2u) {
        set_ram16(g, WRAM_PALETTE + 224u + at, mem16(g, WALL_PALETTE + at));
    }
    set_ram16(g, 0x0000u, 0u);
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    g->x = 0x20u;
    g->y = 0x20u;
}
