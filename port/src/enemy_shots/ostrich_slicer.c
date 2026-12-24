#include "common.h"
#include "cx4.h"

#define SLICER_ANGLE 0x37u
#define SLICER_SPEED 0x39u
#define SLICER_TOP_ANGLE 0x3Bu

static void start_slicer(Game *g, uint32_t hitbox) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 79u));
    set_obj8(g, OBJ_ATTR, (uint8_t)(((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + 79u)) + 2u));
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_GROUP, 0x4Fu);
    set_power(g, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)OSTRICH_FAR_RUNNER_START_TILE_SET);
    set_obj16(g, OBJ_HITBOX, (uint16_t)hitbox);
}

static void show_slicer(Game *g, uint8_t anim) {
    set_obj8(g, OBJ_SPRITE_SET, 0x4Bu);
    start_anim(g, anim);
}

static bool touched(Game *g) {
    hurt_player_on_touch(g);
    return !g->z && !g->n;
}

static void get_caught(Game *g) {
    set_obj8(g, OBJ_STATE, 6u);
    start_anim(g, 3u);
    fan_slicer_hit(g);
}

ROUTINE(update_ostrich_slicer) {
    g->x = obj8(g, OBJ_PARAM) & 0x0Fu;
    switch (g->x) {
    case 0u: homing_slicer(g); break;
    case 2u: fan_slicer(g); break;
    default: break;
    }
}

ROUTINE(homing_slicer) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: homing_slicer_start(g); break;
    case 2u: homing_slicer_open(g); break;
    case 4u: homing_slicer_fly(g); break;
    default: break;
    }
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(homing_slicer_start) {
    bool right;
    start_slicer(g, HOMING_SLICER_START_HITBOX);
    right = facing_right(g);
    set_obj16(g, SLICER_TOP_ANGLE, right ? 0x01E0u : 0x0120u);
    set_obj16(g, SLICER_ANGLE, right ? 0x0030u : 0x00D0u);
    set_obj16(g, SLICER_SPEED, 0x0280u);
    show_slicer(g, 1u);
    homing_slicer_open(g);
}

ROUTINE(homing_slicer_open) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
        start_anim(g, 0u);
    }
    step_anim(g);
}

ROUTINE(homing_slicer_fly) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: homing_slicer_fall(g); break;
    case 2u: homing_slicer_turn(g); break;
    case 4u: homing_slicer_pass(g); break;
    case 6u: homing_slicer_turn_up(g); break;
    case 8u: homing_slicer_leave(g); break;
    default: break;
    }
    homing_slicer_set_speed(g);
    move_object(g);
    hurt_player_on_touch(g);
    if (far_off_screen(g)) {
        remove_enemy(g);
        return;
    }
    step_anim(g);
}

ROUTINE(homing_slicer_fall) {
    if (((uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)) & 0x8000u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

static uint16_t swing(Game *g) {
    uint16_t angle = (uint16_t)(obj16(g, SLICER_ANGLE) + (facing_right(g) ? -2 : 2));
    set_obj16(g, SLICER_ANGLE, angle);
    return angle;
}

ROUTINE(homing_slicer_turn) {
    g->a = swing(g) & 0x00FFu;
    if (g->a == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(homing_slicer_pass) {
    uint16_t apart = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    if (apart & 0x8000u) {
        apart = negate16(apart);
    }
    g->a = apart;
    if ((uint16_t)(apart - 0x0020u) & 0x8000u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(homing_slicer_turn_up) {
    g->a = swing(g);
    if (g->a == obj16(g, SLICER_TOP_ANGLE)) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
}

ROUTINE(homing_slicer_leave) {
    (void)g;
}

ROUTINE(fan_slicer) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: fan_slicer_start(g); break;
    case 2u: fan_slicer_rise(g); break;
    case 4u: fan_slicer_drop(g); break;
    case 6u: fan_slicer_hit(g); break;
    default: break;
    }
    set_a8(g, obj8(g, OBJ_PARAM) & 0xF0u);
    if ((obj8(g, OBJ_PARAM) & 0xF0u) == 0u) {
        load_frame_tiles(g);
    }
    draw_on_screen(g);
}

ROUTINE(fan_slicer_start) {
    start_slicer(g, FAN_SLICER_START_HITBOX);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0680u);
    show_slicer(g, 2u);
}

ROUTINE(fan_slicer_rise) {
    move_object(g);
    if (touched(g)) {
        get_caught(g);
        return;
    }
    if (((uint16_t)(ram16(g, WRAM_CAMERA_Y) - 0x0040u - obj16(g, OBJ_Y)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xF980u);
        g->x = (uint8_t)((obj8(g, OBJ_PARAM) & 0xF0u) >> 3);
        set_obj16(g, OBJ_X, (uint16_t)(rom16(g, FAN_SLICER_RISE_DATA + g->x) + ram16(g, WRAM_PLAYER_X)));
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x80u));
        set_obj8(g, OBJ_STATE, 4u);
    }
    step_anim(g);
}

ROUTINE(fan_slicer_drop) {
    move_object(g);
    if (touched(g)) {
        get_caught(g);
        return;
    }
    if (((uint16_t)(obj16(g, OBJ_Y) - 0x00F0u - ram16(g, WRAM_CAMERA_Y)) & 0x8000u) == 0u) {
        remove_enemy(g);
        return;
    }
    step_anim(g);
}

ROUTINE(fan_slicer_hit) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_enemy(g);
        return;
    }
    step_anim(g);
}

ROUTINE(homing_slicer_set_speed) {
    uint16_t speed;
    reg_write16(g, CX4_X, obj16(g, SLICER_ANGLE));
    reg_write16(g, CX4_Y, obj16(g, SLICER_SPEED));
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    call_cx4(g, 0x10u);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, CX4_SPEED));
    set_obj16(g, OBJ_Y_SPEED, negate16(reg_read16(g, CX4_X_SPEED)));
    speed = (uint16_t)(obj16(g, SLICER_SPEED) + 1u);
    if ((uint16_t)(speed - 0x0300u) & 0x8000u) {
        speed = 0x0500u;
    }
    g->a = speed;
    set_obj16(g, SLICER_SPEED, speed);
}
