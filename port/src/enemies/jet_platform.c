#include "helpers.h"

#define PLATFORM_TIMER 0x33u
#define PLATFORM_TIMER_HIGH 0x34u
#define PLATFORM_HOME_Y 0x35u
#define GUN_TYPE 0x2Du

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
}

static void exhaust(Game *g, uint8_t kind) {
    uint16_t flame;
    set_ram8(g, 0x0000u, kind);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x07u) != 0u) {
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        flame = g->x;
        set_ram8(g, flame + OBJ_ACTIVE, 0x80u);
        set_ram8(g, flame + OBJ_TYPE, 0x10u);
        set_ram8(g, flame + OBJ_SUB_STATE, 0x12u);
        set_ram8(g, flame + OBJ_PARAM, ram8(g, 0x0000u));
        set_ram8(g, flame + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, flame + OBJ_SPAWN_FLAG, g->dp);
        copy_position(g);
    }
}

static void load_timer(Game *g) {
    g->x = (uint8_t)((obj8(g, OBJ_PARAM) & 0x3Fu) << 1);
    set_obj8(g, PLATFORM_TIMER, rom8(g, JET_PLATFORM_CARRY_PLAYER_DATA + g->x));
    set_obj8(g, PLATFORM_TIMER_HIGH, rom8(g, JET_PLATFORM_CARRY_PLAYER_DATA_2 + g->x));
}

static void climb_or_wait(Game *g, uint8_t next, uint8_t kind) {
    jet_platform_count_down(g);
    if (g->z) {
        set_phase(g, next);
        return;
    }
    move_object_y(g);
    exhaust(g, kind);
}

static void slide(Game *g, uint16_t speed, uint8_t next) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj16(g, PLATFORM_TIMER, 0x0180u);
        set_obj16(g, OBJ_X_SPEED, speed);
    }
    jet_platform_count_down(g);
    if (g->z) {
        set_phase(g, next);
        set_obj8(g, OBJ_STEP, 0u);
    }
    move_object_x(g);
    exhaust(g, 0x15u);
}

ROUTINE(update_jet_platform) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: jet_platform_start(g); break;
    case 2u: jet_platform_run(g); break;
    default: break;
    }
}

ROUTINE(jet_platform_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 4u);
    set_obj8(g, PLATFORM_HOME_Y, obj8(g, OBJ_Y));
    set_obj8(g, PLATFORM_HOME_Y + 1u, obj8(g, OBJ_Y + 1u));
    jet_platform_set_hitbox(g);
    jet_platform_spawn_guns(g);
    if (obj8(g, OBJ_PARAM) & 0x20u) {
        set_phase(g, 0x0Cu);
    }
    start_anim(g, 0u);
}

ROUTINE(jet_platform_run) {
    uint8_t param = obj8(g, OBJ_PARAM);
    if (!(param & 0x20u) && (param & 0x0Fu) != 4u) {
        jet_platform_check_far_off_screen(g);
        if (g->c) {
            remove_and_respawn(g);
            return;
        }
    }
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_player_out(g);
    touch_player(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0x00u: jet_platform_speed_up(g); break;
    case 0x02u: jet_platform_rise(g); break;
    case 0x04u: jet_platform_slow_rise(g); break;
    case 0x06u: jet_platform_start_fall(g); break;
    case 0x08u: jet_platform_fall(g); break;
    case 0x0Au: jet_platform_slow_fall(g); break;
    case 0x0Cu: jet_platform_move_right(g); break;
    case 0x0Eu: jet_platform_move_left(g); break;
    default: break;
    }
    jet_platform_carry_player(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(jet_platform_speed_up) {
    move_speed_y_brake_x(g);
    if ((uint16_t)(0x0100u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0100u);
        set_phase(g, 2u);
        load_timer(g);
        return;
    }
    exhaust(g, 0x16u);
}

ROUTINE(jet_platform_rise) {
    climb_or_wait(g, 4u, 0x16u);
}

ROUTINE(jet_platform_slow_rise) {
    move_brake_both(g);
    if (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) {
        set_phase(g, 6u);
    }
    exhaust(g, 0x15u);
}

ROUTINE(jet_platform_start_fall) {
    move_brake_both(g);
    if (!((uint16_t)(0xFF00u - obj16(g, OBJ_Y_SPEED)) & 0x8000u)) {
        set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
        set_phase(g, 8u);
        load_timer(g);
        return;
    }
    exhaust(g, 0x15u);
}

ROUTINE(jet_platform_fall) {
    climb_or_wait(g, 0x0Au, 0x15u);
}

ROUTINE(jet_platform_slow_fall) {
    move_speed_y_brake_x(g);
    if (!(obj8(g, OBJ_Y_SPEED + 1u) & 0x80u)) {
        set_phase(g, 0u);
        set_obj8(g, OBJ_Y, obj8(g, PLATFORM_HOME_Y));
        set_obj8(g, OBJ_Y + 1u, obj8(g, PLATFORM_HOME_Y + 1u));
    }
    exhaust(g, 0x15u);
}

ROUTINE(jet_platform_move_right) {
    slide(g, 0x0040u, 0x0Eu);
}

ROUTINE(jet_platform_move_left) {
    slide(g, 0xFFC0u, 0x0Cu);
}

ROUTINE(jet_platform_carry_player) {
    if (obj8(g, OBJ_CONTACT) & 0x01u) {
        carry_player(g);
    }
}

static void unused_exhaust(Game *g, uint8_t kind) {
    if (ram8(g, WRAM_FRAME_COUNTER) & 0x08u) {
        kind = 0x15u;
    }
    exhaust(g, kind);
}

ROUTINE(jet_platform_unused_exhaust_17) {
    unused_exhaust(g, 0x17u);
}

ROUTINE(jet_platform_unused_exhaust_18) {
    unused_exhaust(g, 0x18u);
}

ROUTINE(jet_platform_unused_hurt_player) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)JET_PLATFORM_UNUSED_HURT_PLAYER_DATA);
    hurt_player_on_touch(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)JET_PLATFORM_UNUSED_HURT_PLAYER_DATA_2);
    hurt_player_on_touch(g);
    jet_platform_set_hitbox(g);
}

ROUTINE(jet_platform_set_hitbox) {
    g->a = (uint16_t)JET_PLATFORM_SET_HITBOX_HITBOX;
    set_obj16(g, OBJ_HITBOX, g->a);
}

static void add_gun(Game *g, uint8_t param, uint16_t offset) {
    uint16_t gun;
    find_enemy_slot(g);
    if (g->z) {
        gun = g->x;
        add_ram8(g, gun + OBJ_ACTIVE, 1);
        set_ram8(g, gun + OBJ_TYPE, GUN_TYPE);
        set_ram8(g, gun + OBJ_PARAM, param);
        set_ram16(g, gun + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + offset));
        set_ram16(g, gun + OBJ_Y, obj16(g, OBJ_Y));
        set_ram16(g, gun + OBJ_SPAWN_FLAG, g->dp);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(jet_platform_spawn_guns) {
    if (obj8(g, OBJ_PARAM) & 0x80u) {
        add_gun(g, 0x80u, 0xFFF2u);
    }
    if (obj8(g, OBJ_PARAM) & 0x40u) {
        add_gun(g, 0xC0u, 0x000Eu);
    }
}

ROUTINE(jet_platform_count_down) {
    set_obj16(g, PLATFORM_TIMER, (uint16_t)(obj16(g, PLATFORM_TIMER) - 1u));
    g->z = obj16(g, PLATFORM_TIMER) == 0u;
}

ROUTINE(jet_platform_check_far_off_screen) {
    g->a = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X) + 0x40u);
    g->c = g->a >= 0x0180u;
    if (!g->c) {
        g->a = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y) + 0x0100u);
        g->c = g->a >= 0x02E0u;
    }
}
