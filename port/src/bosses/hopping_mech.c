#include "hopping_mech_common.h"

#define PATTERN 0x35u
#define PATTERN_PLACE 0x36u
#define CORE_ATTR 0x35u
#define HOP_TIMER OBJ_TILE_BASE
#define HOP_STEP OBJ_HEALTH
#define SWAY OBJ_DAMAGE
#define MIRROR 0x40u
#define PART_SLOT_0 WRAM_BOSS_VARS + 81u
#define PART_SLOT_CORE WRAM_BOSS_VARS + 83u
#define PART_SLOT_2 WRAM_BOSS_VARS + 85u
#define PART_SLOT_6 WRAM_BOSS_VARS + 87u
#define PART_SLOT_8 WRAM_BOSS_VARS + 89u
#define PART_SLOT_4 WRAM_BOSS_VARS + 91u
#define PART_SLOT_A WRAM_BOSS_VARS + 93u
#define BROKEN_STATE 4u

static void set_pose(Game *g, uint8_t pose) {
    set_a8(g, pose);
    mech_set_pose(g);
}

static void next_hop_step(Game *g) {
    add_obj8(g, HOP_STEP, 2);
}

static void face_player_side(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRROR));
    bool right = ((uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) & 0x8000u) == 0u;
    g->x = right ? MIRROR : 0u;
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | g->x));
}

static bool attr_mirrored(const Game *g) {
    return (obj8(g, OBJ_ATTR) & MIRROR) != 0u;
}

static void start_hop(Game *g, uint16_t x_speed, uint16_t y_speed) {
    set_obj16(g, OBJ_X_SPEED, x_speed);
    set_obj16(g, OBJ_Y_SPEED, y_speed);
    set_obj8(g, HOP_TIMER, 0x10u);
    next_hop_step(g);
}

static void break_part(Game *g, uint32_t slot) {
    g->x = ram16(g, slot);
    set_ram16(g, (uint16_t)(g->x + OBJ_STATE), BROKEN_STATE);
}

static void shed_done(Game *g, bool shed) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->c = shed;
}

static void spawn_part(Game *g, uint8_t type, uint8_t param, uint32_t slot) {
    add_ram8(g, g->x + OBJ_ACTIVE, 1);
    set_ram8(g, g->x + OBJ_TYPE, type);
    set_ram8(g, g->x + OBJ_PARAM, param);
    set_ram16(g, g->x + MECH_PARENT, g->dp);
    if (slot != 0u) {
        set_ram16(g, slot, g->x);
    }
}

static void try_spawn(Game *g, uint8_t type, uint8_t param, uint32_t slot) {
    find_enemy_slot(g);
    if (g->z) {
        spawn_part(g, type, param, slot);
    }
}

static void must_spawn(Game *g, uint8_t type, uint8_t param, uint32_t slot) {
    do {
        find_enemy_slot(g);
    } while (!g->z);
    spawn_part(g, type, param, slot);
}

static bool notice_player(Game *g) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_a8(g, 0u);
        return false;
    }
    uint16_t core = ram16(g, PART_SLOT_CORE);
    g->x = core;
    g->a = (uint16_t)((core & 0xFF00u) | 3u);
    set_ram8(g, (uint16_t)(core + OBJ_WEAKNESS), 3u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, 0x3Cu);
    set_a8(g, 0x3Cu);
    return true;
}

ROUTINE(update_hopping_mech) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u:
    case 2u: hopping_mech_body(g); break;
    case 4u: hopping_mech_core(g); break;
    case 6u: hopping_mech_front_cover(g); break;
    default: break;
    }
}

ROUTINE(hopping_mech_body) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: mech_body_start(g); break;
    case 2u: mech_body_run(g); break;
    case 4u: mech_body_destroyed(g); break;
    default: break;
    }
}

ROUTINE(mech_body_start) {
    init_object(g);
    set_obj8(g, OBJ_SPAWN_FLAG, (uint8_t)(obj8(g, OBJ_ATTR) & 0x0Eu));
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    go_sub_state(g, 0u);
    set_obj8(g, MECH_FLAGS, 0u);
    set_obj8(g, MECH_POSE, 2u);
    set_obj8(g, MECH_LAST_POSE, 2u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)MECH_BODY_START_HITBOX);
    set_obj8(g, OBJ_VISIBLE, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | (parent8(g, OBJ_ATTR) & MIRROR)));
    copy_parent_place(g);
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj16(g, OBJ_X, (uint16_t)(parent16(g, OBJ_X) + 0x2Eu));
        set_obj16(g, OBJ_Y, (uint16_t)(parent16(g, OBJ_Y) + 0x5Cu));
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRROR));
    }
    for (uint32_t i = 0u; i < 16u; i += 4u) {
        set_ram16(g, MECH_HISTORY_X + i, obj16(g, OBJ_X));
    }
    for (uint32_t i = 0u; i < 16u; i += 4u) {
        set_ram16(g, MECH_HISTORY_Y + i, obj16(g, OBJ_Y));
    }
    set_ram8(g, MECH_HISTORY_HEAD, 0u);
    try_spawn(g, 0x15u, 0x00u, PART_SLOT_0);
    try_spawn(g, 0x15u, 0x02u, PART_SLOT_2);
    try_spawn(g, 0x15u, 0x06u, PART_SLOT_6);
    must_spawn(g, 0x14u, 0x04u, PART_SLOT_CORE);
    try_spawn(g, 0x15u, 0x04u, PART_SLOT_4);
    try_spawn(g, 0x15u, 0x08u, PART_SLOT_8);
    must_spawn(g, 0x15u, 0x0Au, PART_SLOT_A);
    try_spawn(g, 0x14u, 0x06u, 0u);
    try_spawn(g, 0x15u, 0x0Cu, 0u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    go_sub_state(g, 0u);
    mech_body_run(g);
}

ROUTINE(mech_body_run) {
    bool wide = false;
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: wide = notice_player(g); break;
    case 2u: mech_body_pause(g); break;
    case 4u: mech_body_enter(g); break;
    case 6u: mech_body_fight(g); break;
    default: break;
    }
    uint8_t head = (uint8_t)((ram8(g, MECH_HISTORY_HEAD) + 4u) & 0x0Fu);
    set_ram8(g, MECH_HISTORY_HEAD, head);
    g->x = wide ? (uint16_t)((g->a & 0xFF00u) | head) : head;
    set_ram16(g, MECH_HISTORY_X + g->x, obj16(g, OBJ_X));
    set_ram16(g, MECH_HISTORY_Y + g->x, obj16(g, OBJ_Y));
}

ROUTINE(mech_body_wait_seen) {
    notice_player(g);
}

ROUTINE(mech_body_pause) {
    if (timer_ran_out(g, OBJ_TILE_BASE)) {
        set_a8(g, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(mech_body_enter) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: mech_enter_start(g); break;
    case 2u: mech_enter_shake(g); break;
    case 4u: mech_enter_move(g); break;
    case 6u: mech_enter_find_floor(g); break;
    default: break;
    }
    set_a8(g, (uint8_t)(ram8(g, WRAM_FRAME_COUNTER) & 0x04u));
    if ((uint8_t)g->a == 0u) {
        set_obj16(g, OBJ_X, (uint16_t)(obj16(g, SWAY) + obj16(g, OBJ_X)));
        g->a = (uint16_t)(0u - obj16(g, SWAY));
        set_obj16(g, SWAY, g->a);
    }
}

ROUTINE(mech_enter_start) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0080u);
    set_obj16(g, SWAY, 0x0002u);
    set_obj8(g, OBJ_TILE_BASE, 0x80u);
    g->a = 0x0080u;
    mech_enter_shake(g);
}

ROUTINE(mech_enter_shake) {
    if (timer_ran_out(g, OBJ_TILE_BASE)) {
        set_a8(g, 4u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(mech_enter_move) {
    move_object(g);
    g->a = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y) + 1u);
    if (g->a < 0x00E2u) {
        set_a8(g, 6u);
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(mech_enter_find_floor) {
    move_object(g);
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0xFEu);
    probe_terrain_long(g);
    if ((uint8_t)g->a != 0u) {
        return;
    }
    set_obj8(g, OBJ_PROBE_X, 0x05u);
    set_obj8(g, OBJ_PROBE_Y, 0x29u);
    probe_terrain_long(g);
    if ((uint8_t)g->a == 0u) {
        set_a8(g, 6u);
        go_sub_state(g, 6u);
    }
}

ROUTINE(mech_body_fight) {
    g->x = ram8(g, WRAM_SCENE_VARS);
    set_obj8(g, OBJ_Y_ACCEL, rom8(g, MECH_BODY_FIGHT_Y_ACCEL + g->x));
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: mech_fight_start(g); break;
    case 0x2u: mech_choose_pattern(g); break;
    case 0x4u: mech_short_hop(g); break;
    case 0x6u: mech_stomp(g); break;
    case 0x8u: mech_hop_to_player(g); break;
    case 0xAu: mech_hop_back(g); break;
    case 0xCu: mech_shoot(g); break;
    case 0xEu: mech_rest(g); break;
    default: break;
    }
    if (obj8(g, MECH_FLAGS) == 3u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    set_obj8(g, MECH_FLAGS, (uint8_t)(obj8(g, MECH_FLAGS) & ~0x02u));
    set_ram16(g, parent_at(g, OBJ_X), obj16(g, OBJ_X));
    g->a = obj16(g, OBJ_Y);
    set_ram16(g, parent_at(g, OBJ_Y), g->a);
    g->x = (uint8_t)obj16(g, MECH_PARENT);
    g->y &= 0xFFu;
}

ROUTINE(mech_fight_start) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_ANIM_FLAGS, 0u);
    mech_choose_pattern(g);
}

ROUTINE(mech_choose_pattern) {
    face_player_side(g);
    uint16_t away = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    if ((away & 0x8000u) != 0u) {
        away = (uint16_t)(0u - away);
    }
    uint8_t row = 0x10u;
    if (((uint16_t)(away - 0x30u) & 0x8000u) != 0u) {
        row = 0x00u;
    } else if (((uint16_t)(away - 0x68u) & 0x8000u) != 0u) {
        row = 0x08u;
    }
    set_ram8(g, 0x0000u, row);
    uint8_t chance = (uint8_t)(random8(g) & 0x07u);
    uint8_t pattern = rom8(g, MECH_CHOOSE_PATTERN_DATA + (uint8_t)(chance + row));
    g->x = pattern;
    set_obj8(g, PATTERN, pattern);
    set_obj8(g, OBJ_STEP, rom8(g, MECH_CHOOSE_PATTERN_STEP + pattern));
    set_obj8(g, PATTERN_PLACE, 0u);
    set_obj8(g, HOP_STEP, 0u);
}

ROUTINE(mech_short_hop) {
    g->x = obj8(g, HOP_STEP);
    switch (g->x) {
    case 0x0u: mech_short_hop_start(g); break;
    case 0x2u: mech_hop_crouch(g); break;
    case 0x4u: mech_hop_rise(g); break;
    case 0x6u: mech_hop_fall(g); break;
    case 0x8u: mech_hop_land_wait(g); break;
    case 0xAu: mech_next_pattern_step(g); break;
    default: break;
    }
}

ROUTINE(mech_short_hop_start) {
    set_pose(g, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    start_hop(g, attr_mirrored(g) ? 0x008Cu : 0xFF74u, 0x0520u);
}

ROUTINE(mech_stomp) {
    g->x = obj8(g, HOP_STEP);
    switch (g->x) {
    case 0x0u: mech_stomp_start(g); break;
    case 0x2u: mech_hop_crouch(g); break;
    case 0x4u: mech_hop_rise(g); break;
    case 0x6u: mech_stomp_aim(g); break;
    case 0x8u: mech_hop_fall(g); break;
    case 0xAu: mech_shed_random_part(g); break;
    case 0xCu: mech_hop_land_wait(g); break;
    case 0xEu: mech_next_pattern_step(g); break;
    default: break;
    }
}

ROUTINE(mech_stomp_start) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    start_hop(g, attr_mirrored(g) ? 0x0110u : 0xFEF0u, 0x0794u);
}

ROUTINE(mech_hop_to_player) {
    g->x = obj8(g, HOP_STEP);
    switch (g->x) {
    case 0x0u: mech_hop_to_player_start(g); break;
    case 0x2u: mech_hop_crouch(g); break;
    case 0x4u: mech_hop_rise(g); break;
    case 0x6u: mech_hop_fall(g); break;
    case 0x8u: mech_hop_land_wait(g); break;
    case 0xAu: mech_next_pattern_step(g); break;
    default: break;
    }
}

ROUTINE(mech_hop_to_player_start) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    uint16_t away = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    away = (uint16_t)((away & 0x8000u) != 0u ? away + 0x36u : away - 0x36u);
    start_hop(g, (uint16_t)(away << 3), 0x0400u);
}

ROUTINE(mech_hop_back) {
    g->x = obj8(g, HOP_STEP);
    switch (g->x) {
    case 0x0u: mech_hop_back_start(g); break;
    case 0x2u: mech_hop_crouch(g); break;
    case 0x4u: mech_hop_rise(g); break;
    case 0x6u: mech_hop_fall(g); break;
    case 0x8u: mech_hop_land_wait(g); break;
    case 0xAu: mech_next_pattern_step(g); break;
    default: break;
    }
}

ROUTINE(mech_hop_back_start) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    start_hop(g, attr_mirrored(g) ? 0xFEC0u : 0x0140u, 0x0520u);
}

ROUTINE(mech_hop_crouch) {
    set_pose(g, 4u);
    if (timer_ran_out(g, HOP_TIMER)) {
        play_sound_here(g, 0x31u);
        next_hop_step(g);
    }
}

ROUTINE(mech_hop_rise) {
    set_pose(g, 6u);
    move_fall(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
    } else {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) != 0u) {
            set_obj16(g, OBJ_X_SPEED, 0u);
        }
        if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
            return;
        }
    }
    set_obj8(g, HOP_TIMER, 0x10u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    next_hop_step(g);
}

ROUTINE(mech_stomp_aim) {
    face_player_side(g);
    if (!timer_ran_out(g, HOP_TIMER)) {
        return;
    }
    uint16_t speed = obj8(g, OBJ_Y_ACCEL);
    set_obj16(g, OBJ_Y_SPEED, speed);
    set_obj16(g, OBJ_X_SPEED, attr_mirrored(g) ? speed : (uint16_t)(0u - speed));
    set_obj8(g, OBJ_X_ACCEL, obj8(g, OBJ_Y_ACCEL));
    next_hop_step(g);
}

ROUTINE(mech_hop_fall) {
    set_pose(g, 8u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    if (attr_mirrored(g)) {
        move_brake_y_speed_x(g);
    } else {
        move_brake_both(g);
    }
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) == 0u) {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) != 0u) {
            set_obj16(g, OBJ_X_SPEED, 0u);
        }
        return;
    }
    set_a8(g, 0x20u);
    g->x = 2u;
    g->y = 1u;
    start_shake_y_with(g);
    set_obj8(g, HOP_TIMER, 0x40u);
    next_hop_step(g);
    play_sound_here(g, 0x32u);
}

ROUTINE(mech_hop_land_wait) {
    set_pose(g, 0x0Au);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    if (timer_ran_out(g, HOP_TIMER)) {
        next_hop_step(g);
    }
}

ROUTINE(mech_shed_random_part) {
    uint8_t chance = (uint8_t)(random8(g) & 0x0Fu);
    set_ram8(g, 0x0000u, chance);
    bool front = chance == 2u;
    bool first = chance == 3u;
    if (chance <= 1u) {
        mech_shed_middle_parts(g);
        front = !g->c;
    }
    if (front) {
        mech_shed_front_parts(g);
        first = !g->c;
    }
    if (first) {
        mech_shed_part_0(g);
    }
    next_hop_step(g);
}

ROUTINE(mech_shed_part_0) {
    bool alive = ram16(g, ram16(g, PART_SLOT_0)) != 0u;
    g->x = ram16(g, PART_SLOT_0);
    if (alive) {
        break_part(g, PART_SLOT_0);
    }
    shed_done(g, alive);
}

ROUTINE(mech_shed_middle_parts) {
    uint16_t lower = ram16(g, PART_SLOT_6);
    g->x = lower;
    bool shed = (ram16(g, (uint16_t)(lower + OBJ_TYPE)) & 0x00FFu) != 0x0015u;
    if (!shed && ram16(g, lower) == 0u) {
        g->x = ram16(g, PART_SLOT_2);
        shed = ram16(g, g->x) != 0u;
    }
    if (shed) {
        break_part(g, PART_SLOT_2);
        break_part(g, PART_SLOT_4);
    }
    shed_done(g, shed);
}

ROUTINE(mech_shed_front_parts) {
    g->x = ram16(g, PART_SLOT_6);
    bool shed = ram16(g, g->x) != 0u;
    if (shed) {
        break_part(g, PART_SLOT_6);
        break_part(g, PART_SLOT_8);
    }
    shed_done(g, shed);
}

ROUTINE(mech_shoot) {
    set_obj8(g, MECH_FLAGS, (uint8_t)(obj8(g, MECH_FLAGS) | 0x02u));
    g->x = obj8(g, HOP_STEP);
    switch (g->x) {
    case 0u: mech_shoot_fire(g); break;
    case 2u: mech_shoot_wait(g); break;
    case 4u: mech_next_pattern_step(g); break;
    default: break;
    }
}

ROUTINE(mech_shoot_fire) {
    set_obj8(g, MECH_FLAGS, (uint8_t)(obj8(g, MECH_FLAGS) | 0x02u));
    set_obj8(g, HOP_TIMER, 1u);
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t shot = g->x;
        add_ram8(g, shot + OBJ_ACTIVE, 1);
        set_ram8(g, shot + OBJ_TYPE, 0x06u);
        set_ram8(g, shot + OBJ_PARAM, (uint8_t)(obj8(g, OBJ_ATTR) & MIRROR));
        set_ram16(g, shot + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, shot + OBJ_Y, obj16(g, OBJ_Y));
        play_sound_here(g, 0x13u);
        set_obj8(g, HOP_TIMER, 0x3Cu);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    next_hop_step(g);
}

ROUTINE(mech_shoot_wait) {
    if (timer_ran_out(g, HOP_TIMER)) {
        next_hop_step(g);
    }
}

ROUTINE(mech_rest) {
    set_obj8(g, MECH_FLAGS, (uint8_t)(obj8(g, MECH_FLAGS) | 0x02u));
    g->x = obj8(g, HOP_STEP);
    switch (g->x) {
    case 0u: mech_rest_start(g); break;
    case 2u: mech_rest_wait(g); break;
    case 4u: mech_next_pattern_step(g); break;
    default: break;
    }
}

ROUTINE(mech_rest_start) {
    next_hop_step(g);
    set_obj8(g, HOP_TIMER, 0x28u);
    mech_rest_wait(g);
}

ROUTINE(mech_rest_wait) {
    set_pose(g, 2u);
    if (timer_ran_out(g, HOP_TIMER)) {
        next_hop_step(g);
    }
}

ROUTINE(mech_next_pattern_step) {
    add_obj8(g, PATTERN_PLACE, 1);
    g->x = (uint8_t)(obj8(g, PATTERN_PLACE) + obj8(g, PATTERN));
    set_obj8(g, OBJ_STEP, rom8(g, MECH_CHOOSE_PATTERN_STEP + g->x));
    set_obj8(g, HOP_STEP, 0u);
    set_obj8(g, MECH_FLAGS, (uint8_t)(obj8(g, MECH_FLAGS) | 0x02u));
}

ROUTINE(mech_body_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: mech_destroyed_shed_front(g); break;
    case 2u: mech_destroyed_shed_middle(g); break;
    case 4u: mech_destroyed_shed_last(g); break;
    case 6u: mech_destroyed_leave(g); break;
    default: break;
    }
}

ROUTINE(mech_destroyed_shed_front) {
    set_obj8(g, OBJ_VISIBLE, 0u);
    mech_shed_front_parts(g);
    set_obj8(g, HOP_TIMER, 0x3Cu);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    mech_destroyed_shed_middle(g);
}

ROUTINE(mech_destroyed_shed_middle) {
    if (timer_ran_out(g, HOP_TIMER)) {
        mech_shed_middle_parts(g);
        set_obj8(g, HOP_TIMER, 0x1Eu);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(mech_destroyed_shed_last) {
    if (timer_ran_out(g, HOP_TIMER)) {
        mech_shed_part_0(g);
        go_sub_state(g, 6u);
    }
}

ROUTINE(mech_destroyed_leave) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: mech_leave_start(g); break;
    case 2u: mech_leave_drop_pilot(g); break;
    case 4u: mech_leave_sink(g); break;
    default: break;
    }
}

ROUTINE(mech_leave_start) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xFF80u);
    set_obj8(g, HOP_TIMER, 0x28u);
    set_obj8(g, OBJ_STEP, 2u);
    mech_leave_drop_pilot(g);
}

ROUTINE(mech_leave_drop_pilot) {
    if (timer_ran_out(g, HOP_TIMER)) {
        set_ram8(g, parent_at(g, OBJ_SUB_STATE), 0x0Eu);
        set_ram8(g, parent_at(g, OBJ_STEP), 0u);
        set_ram8(g, parent_at(g, MECH_FLAGS), 0u);
        g->x = (uint8_t)obj16(g, MECH_PARENT);
        g->y &= 0xFFu;
        set_obj8(g, HOP_TIMER, 0x80u);
        set_obj8(g, OBJ_STEP, 4u);
    }
    move_object(g);
    step_anim(g);
}

ROUTINE(mech_leave_sink) {
    if (timer_ran_out(g, HOP_TIMER)) {
        remove_object(g);
    }
    move_object(g);
    step_anim(g);
}

ROUTINE(hopping_mech_core) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: mech_core_start(g); break;
    case 2u: mech_core_run(g); break;
    case 4u: mech_core_remove(g); break;
    default: break;
    }
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(mech_core_start) {
    init_object(g);
    set_obj8(g, OBJ_WEAKNESS, 0x05u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)MECH_CORE_START_TILE_SET);
    set_obj16(g, OBJ_HITBOX, (uint16_t)MECH_CORE_START_HITBOX);
    set_obj8(g, OBJ_HEALTH, 0x1Eu);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x01u));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_GROUP, 0x1Fu);
    set_obj8(g, OBJ_SPRITE_SET, 0x23u);
    start_anim(g, 4u);
    mech_core_run(g);
}

ROUTINE(mech_core_run) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, CORE_ATTR)));
    g->x = obj16(g, MECH_PARENT);
    if (ram16(g, g->x) == 0u) {
        set_obj16(g, OBJ_STATE, BROKEN_STATE);
    }
    copy_parent_place(g);
    set_obj8(g, OBJ_ATTR, parent8(g, OBJ_ATTR));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    take_shot_hits(g);
    if (!g->z) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        if ((obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
            spawn_explosion(g);
            play_sound_here(g, 0x24u);
            set_ram8(g, parent_at(g, MECH_FLAGS), (uint8_t)(parent8(g, MECH_FLAGS) | 0x01u));
        }
    }
    hurt_player_on_touch(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: mech_core_wait_pose(g); break;
    case 0x2u: mech_core_pose_stand(g); break;
    case 0x4u: mech_core_pose_crouch(g); break;
    case 0x6u: mech_core_pose_rise(g); break;
    case 0x8u: mech_core_pose_fall(g); break;
    case 0xAu: mech_core_pose_land(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(mech_core_wait_pose) {
    uint8_t pose = parent8(g, MECH_POSE);
    if (pose != parent8(g, MECH_LAST_POSE)) {
        set_obj8(g, OBJ_SUB_STATE, pose);
    }
    g->x = (uint8_t)obj16(g, MECH_PARENT);
    g->y &= 0xFFu;
}

static void take_pose(Game *g, uint8_t animation) {
    start_anim(g, animation);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(mech_core_pose_stand) {
    take_pose(g, 4u);
}

ROUTINE(mech_core_pose_crouch) {
    take_pose(g, 1u);
}

ROUTINE(mech_core_pose_rise) {
    take_pose(g, 2u);
}

ROUTINE(mech_core_pose_fall) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(mech_core_pose_land) {
    take_pose(g, 3u);
}

ROUTINE(mech_core_remove) {
    remove_object(g);
}

ROUTINE(hopping_mech_front_cover) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: mech_front_cover_start(g); break;
    case 2u: mech_front_cover_run(g); break;
    case 4u: mech_front_cover_remove(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(mech_front_cover_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 2u);
    start_anim(g, 5u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    mech_front_cover_run(g);
}

ROUTINE(mech_front_cover_run) {
    copy_parent_place(g);
    set_obj8(g, OBJ_ATTR, parent8(g, OBJ_ATTR));
    g->x = obj8(g, OBJ_SUB_STATE);
    g->y &= 0xFFu;
    switch (g->x) {
    case 0u: mech_front_cover_wait(g); break;
    case 2u: mech_front_cover_open(g); break;
    default: break;
    }
}

ROUTINE(mech_front_cover_wait) {
    g->x = obj16(g, MECH_PARENT);
    if (parent8(g, OBJ_VISIBLE) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    if (parent8(g, OBJ_ACTIVE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(mech_front_cover_open) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    step_anim(g);
}

ROUTINE(mech_front_cover_remove) {
    remove_object(g);
}

ROUTINE(mech_set_pose) {
    set_obj8(g, MECH_LAST_POSE, obj8(g, MECH_POSE));
    set_obj8(g, MECH_POSE, (uint8_t)g->a);
}
