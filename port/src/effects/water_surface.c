#include "common.h"

#define SURFACE_TOP OBJ_ANIM_STEP

ROUTINE(water_surface_find_level) {
    uint16_t level = ram16(g, WRAM_WATER_LEVEL);
    if (level != 0u) {
        set_obj16(g, SURFACE_TOP, level);
        return;
    }
    if (ram16(g, WRAM_PLAYER_Y) < 0x0400u) {
        return;
    }
    uint16_t player = ram16(g, WRAM_PLAYER_X);
    g->x = 0u;
    for (g->y = 3u; g->y != 0u; g->y--) {
        if (player < table16(g, WATER_SURFACE_FIND_LEVEL_DATA, g->x)) {
            break;
        }
        g->x = (uint8_t)(g->x + 2u);
    }
    set_obj16(g, SURFACE_TOP, table16(g, WATER_SURFACE_FIND_LEVEL_ANIM_STEP, g->x));
}

ROUTINE(water_surface_scroll) {
    g->x = ram8(g, WRAM_MESSAGE_RUNNING);
    if (g->x != 0u) {
        if (ram8(g, WRAM_STAGE) == 0x0Au) {
            remove_object(g);
        }
        return;
    }
    uint16_t depth = (uint16_t)(ram16(g, WRAM_CAMERA_Y) - obj16(g, SURFACE_TOP));
    if (!(depth & 0x8000u)) {
        depth = 8u;
    }
    if ((uint16_t)(depth - 0xFF00u) & 0x8000u) {
        depth = 0xFF00u;
    }
    set_ram16(g, WRAM_BG3_Y, depth);
    set_ram16(g, WRAM_BG3_X, ram16(g, WRAM_CAMERA_X));
}

ROUTINE(water_surface_run) {
    water_surface_find_level(g);
    water_surface_scroll(g);
}

ROUTINE(water_surface_start) {
    list_same_effects(g);
    if ((uint8_t)g->y != 0u) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x13u);
    set_ram8(g, WRAM_COLOUR_SELECT, 2u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x5Fu);
    if (ram8(g, WRAM_STAGE) == 0x0Au) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj16(g, SURFACE_TOP, 0x02E2u);
        return;
    }
    g->x = ram8(g, WRAM_CHECKPOINT);
    set_obj16(g, SURFACE_TOP, g->x == 3u ? 0x05E0u : 0x0272u);
    water_surface_run(g);
}

ROUTINE(update_water_surface) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: water_surface_start(g); break;
    case 2u: water_surface_run(g); break;
    case 4u: water_surface_scroll(g); break;
    default: break;
    }
}
