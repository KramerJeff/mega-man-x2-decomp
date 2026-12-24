#include "common.h"

#define SCRAP_TARGET_SPEED OBJ_Y_ACCEL
#define SCRAP_BOTTOM OBJ_X_SPEED
#define SCRAP_TOP OBJ_SPAWN_FLAG
#define SCRAP_PULL WRAM_SCENE_VARS

ROUTINE(floating_scrap_start) {
    random(g);
    g->x = (uint16_t)((obj8(g, OBJ_PARAM) & 0x7Fu) * 2u);
    uint16_t speed = (uint16_t)((ram16(g, WRAM_RANDOM_SEED) & 0x3Fu) + table16(g, FLOATING_SCRAP_START_DATA, g->x));
    set_obj16(g, SCRAP_TARGET_SPEED, speed);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    if (!(obj8(g, OBJ_PARAM) & 0x80u)) {
        speed = (uint16_t)(0u - speed * 2u);
        set_obj16(g, SCRAP_TARGET_SPEED, speed);
        set_obj16(g, OBJ_Y_SPEED, speed);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 58u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 58u));
    set_obj8(g, OBJ_SPRITE_SET, 0x3Bu);
    start_anim(g, (uint8_t)((obj8(g, OBJ_PARAM) & 0x7Fu) + 1u));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(floating_scrap_change_speed) {
    uint16_t speed = obj16(g, OBJ_Y_SPEED);
    if ((uint16_t)(speed - obj16(g, SCRAP_TARGET_SPEED)) & 0x8000u) {
        speed = (uint16_t)(speed + 8u);
    } else {
        speed = (uint16_t)(speed - 8u);
    }
    set_obj16(g, OBJ_Y_SPEED, speed);
}

ROUTINE(floating_scrap_check_pull) {
    uint8_t pull = ram8(g, SCRAP_PULL);
    if (pull == 0u) {
        return;
    }
    uint16_t speed = obj16(g, SCRAP_TARGET_SPEED);
    bool upward = (speed & 0x8000u) != 0u;
    if (upward == (pull == 1u)) {
        set_obj16(g, SCRAP_TARGET_SPEED, (uint16_t)(0u - speed));
    }
}

ROUTINE(floating_scrap_check_range) {
    if (obj16(g, OBJ_Y_SPEED) & 0x8000u) {
        g->c = obj16(g, OBJ_Y) > obj16(g, SCRAP_BOTTOM);
    } else {
        g->c = obj16(g, OBJ_Y) < obj16(g, SCRAP_TOP);
    }
}

ROUTINE(floating_scrap_run) {
    floating_scrap_check_pull(g);
    floating_scrap_change_speed(g);
    move_object_y(g);
    floating_scrap_check_range(g);
    if (g->c) {
        remove_object(g);
    } else {
        draw_on_screen(g);
    }
}

ROUTINE(update_floating_scrap) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: floating_scrap_start(g); break;
    case 2u: floating_scrap_run(g); break;
    default: break;
    }
}
