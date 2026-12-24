#include "common.h"

#define TANK_HOME_Y OBJ_DAMAGE

ROUTINE(update_tank_platform) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: tank_platform_enter(g); break;
    case 2u: tank_platform_run(g); break;
    case 4u: tank_platform_fall(g); break;
    default: break;
    }
}

ROUTINE(tank_platform_enter) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: tank_platform_enter_begin(g); break;
    case 2u: tank_platform_enter_move(g); break;
    default: break;
    }
}

ROUTINE(tank_platform_enter_begin) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 147u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 147u));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_GROUP, 0x93u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)TANK_PLATFORM_ENTER_BEGIN_HITBOX);
    set_obj16(g, TANK_HOME_Y, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_X_SPEED, 0xFF00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, rom8(g, TANK_PLATFORM_ENTER_BEGIN_Y_ACCEL + (obj8(g, OBJ_PARAM) >> 1)));
    set_obj8(g, OBJ_SPRITE_SET, 0x8Cu);
    start_anim(g, 0x0Au);
    tank_platform_enter_move(g);
}

static void push_and_touch(Game *g) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_player_out(g);
    touch_player(g);
}

static bool is_ridden(const Game *g) {
    return (obj8(g, OBJ_CONTACT) & 0x7Fu) != 0u;
}

static void animate(Game *g) {
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(tank_platform_enter_move) {
    push_and_touch(g);
    move_object(g);
    if (is_ridden(g)) {
        carry_player(g);
    }
    if (obj16(g, OBJ_X) == rom16(g, TANK_PLATFORM_ENTER_MOVE_DATA + obj8(g, OBJ_PARAM))) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj16(g, OBJ_X_SPEED, 0u);
    }
    animate(g);
}

ROUTINE(tank_platform_run) {
    if (obj8(g, OBJ_SUB_STATE) != 0u && ram8(g, WRAM_BOSS_VARS + 78u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
    push_and_touch(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: tank_platform_wait(g); break;
    case 2u: tank_platform_sink(g); break;
    case 4u: tank_platform_rise(g); break;
    case 6u: tank_platform_hold(g); break;
    default: break;
    }
    if (is_ridden(g)) {
        carry_player(g);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0A80u);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x0A80u);
    }
    if (is_below((uint16_t)(ram16(g, WRAM_BOSS_VARS + 64u) - 0x38u), obj16(g, OBJ_X))) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    }
    animate(g);
}

static uint16_t dip_speed(const Game *g) {
    return rom16(g, TANK_PLATFORM_WAIT_Y_SPEED + obj8(g, OBJ_PARAM));
}

ROUTINE(tank_platform_wait) {
    if (ram8(g, WRAM_BOSS_VARS + 68u) != 2u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj16(g, OBJ_Y_SPEED, dip_speed(g));
    if ((obj8(g, OBJ_PARAM) & 0x02u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(0u - obj16(g, OBJ_Y_SPEED)));
    }
}

ROUTINE(tank_platform_sink) {
    move_fall(g);
    if (is_below(obj16(g, TANK_HOME_Y), obj16(g, OBJ_Y))) {
        set_obj16(g, OBJ_Y, obj16(g, TANK_HOME_Y));
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(0u - dip_speed(g)));
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(tank_platform_rise) {
    move_rise(g);
    if (!is_below(obj16(g, TANK_HOME_Y), obj16(g, OBJ_Y))) {
        set_obj16(g, OBJ_Y, obj16(g, TANK_HOME_Y));
        set_obj16(g, OBJ_Y_SPEED, dip_speed(g));
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(tank_platform_hold) {
    (void)g;
}

ROUTINE(tank_platform_fall) {
    move_fall(g);
    if (!is_below(obj16(g, OBJ_Y), 0x01B6u)) {
        spawn_explosion(g);
        remove_object(g);
        return;
    }
    animate(g);
}
