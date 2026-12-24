#include "common.h"

#define LEVEL_WAIT OBJ_X_SPEED
#define LEVEL_STEP OBJ_Y_ACCEL
#define LEVEL_LAST OBJ_X_ACCEL
#define LEVEL_OVER (WRAM_BOSS_VARS + 65u)

ROUTINE(crab_splash_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 49u));
    uint8_t turn = (uint8_t)(obj8(g, OBJ_STEP) * 2u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((turn + ram8(g, WRAM_SPRITE_SET_ATTR + 49u)) | 0x10u));
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x33u);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) >> 1);
    start_anim(g, table8(g, CRAB_SPLASH_START_DATA, g->x));
}

ROUTINE(crab_splash_run) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_object(g);
        return;
    }
    step_and_draw(g);
}

ROUTINE(crab_splash) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: crab_splash_start(g); break;
    case 2u: crab_splash_run(g); break;
    default: break;
    }
}

ROUTINE(crab_water_level_wait) {
    set_obj16(g, LEVEL_WAIT, (uint16_t)(obj16(g, LEVEL_WAIT) - 1u));
    if (obj16(g, LEVEL_WAIT) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->x = (uint8_t)((obj8(g, LEVEL_STEP) & 0x0Fu) * 4u);
    set_obj16(g, LEVEL_WAIT, table16(g, CRAB_WATER_LEVEL_WAIT_X_SPEED, g->x));
    uint8_t at = table8(g, CRAB_WATER_LEVEL_START_DATA, g->x);
    uint16_t speed = table16(g, CRAB_WATER_LEVEL_START_DATA_2, at);
    g->y = table8(g, CRAB_WATER_LEVEL_WAIT_DATA, g->x);
    if ((uint8_t)(g->y - obj8(g, LEVEL_LAST)) & 0x80u) {
        speed = (uint16_t)(0u - speed);
    }
    set_obj16(g, OBJ_Y_SPEED, speed);
}

ROUTINE(crab_water_level_move) {
    if (ram8(g, LEVEL_OVER) & 0x80u) {
        remove_object(g);
        return;
    }
    uint8_t shown = (uint8_t)(ram16(g, WRAM_WATER_LEVEL) - ram16(g, WRAM_CAMERA_Y));
    set_ram8(g, 0x0000u, shown);
    g->x = (uint8_t)((obj8(g, LEVEL_STEP) & 0x0Fu) * 4u);
    g->y = table8(g, CRAB_WATER_LEVEL_WAIT_DATA, g->x);
    if (table8(g, CRAB_WATER_LEVEL_MOVE_DATA, g->y) == shown) {
        add_obj8(g, LEVEL_STEP, 1);
        set_obj8(g, LEVEL_LAST, (uint8_t)g->y);
        set_obj8(g, OBJ_STATE, 2u);
        return;
    }
    uint16_t before = obj16(g, OBJ_Y_SUB);
    uint16_t speed = obj16(g, OBJ_Y_SPEED);
    set_obj16(g, OBJ_Y_SUB, (uint16_t)(before - speed));
    uint8_t extend = (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) ? 0xFFu : 0u;
    set_obj8(g, OBJ_Y + 1u, (uint8_t)(obj8(g, OBJ_Y + 1u) - extend - (before < speed)));
    set_ram16(g, WRAM_WATER_LEVEL, obj16(g, OBJ_Y));
}

ROUTINE(crab_water_level_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, LEVEL_STEP, 0u);
    set_ram8(g, LEVEL_OVER, 0u);
    set_obj16(g, LEVEL_WAIT, 1u);
    g->y = table8(g, CRAB_WATER_LEVEL_START_DATA, 0u);
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)(0u - table16(g, CRAB_WATER_LEVEL_START_DATA_2, g->y)));
    set_obj16(g, OBJ_Y_SUB, 0u);
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0xF0u));
    set_obj8(g, LEVEL_LAST, 0u);
    crab_water_level_wait(g);
}

ROUTINE(crab_water_level) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: crab_water_level_start(g); break;
    case 2u: crab_water_level_wait(g); break;
    case 4u: crab_water_level_move(g); break;
    default: break;
    }
}

ROUTINE(update_crab_water_effect) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u:
    case 2u: crab_splash(g); break;
    case 4u: crab_water_level(g); break;
    default: break;
    }
}
