#include "common.h"

#define GLOW_RED OBJ_ANIM_STEP
#define GLOW_BLUE OBJ_TILE_BASE
#define GLOW_HOLD OBJ_GROUP

static void go_to(Game *g, uint8_t phase) {
    g->x = phase;
    set_obj8(g, OBJ_SUB_STATE, phase);
}

static void hold_next(Game *g, uint8_t phase) {
    go_to(g, phase);
    g->x = 0x3Cu;
    set_obj8(g, GLOW_HOLD, 0x3Cu);
}

static void brighten(Game *g, uint32_t level, uint16_t top, uint8_t next) {
    uint16_t value = (uint16_t)(obj16(g, level) + 0x10u);
    if (value >= top) {
        hold_next(g, next);
        value = top;
    }
    set_obj16(g, level, value);
}

static void darken(Game *g, uint32_t level, uint8_t next) {
    uint16_t value = (uint16_t)(obj16(g, level) - 0x10u);
    if (value & 0x8000u) {
        hold_next(g, next);
        value = 0u;
    }
    set_obj16(g, level, value);
}

static void wait_then(Game *g, uint8_t next) {
    add_obj8(g, GLOW_HOLD, -1);
    if (obj8(g, GLOW_HOLD) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, next);
    }
}

ROUTINE(cave_glow_red_up) {
    brighten(g, GLOW_RED, 0x0300u, 2u);
}

ROUTINE(cave_glow_red_hold) {
    wait_then(g, 4u);
}

ROUTINE(cave_glow_red_down) {
    darken(g, GLOW_RED, 6u);
}

ROUTINE(cave_glow_dark_after_red) {
    wait_then(g, 8u);
}

ROUTINE(cave_glow_blue_up) {
    brighten(g, GLOW_BLUE, 0x0500u, 0x0Au);
}

ROUTINE(cave_glow_blue_hold) {
    wait_then(g, 0x0Cu);
}

ROUTINE(cave_glow_blue_down) {
    darken(g, GLOW_BLUE, 0x0Eu);
}

ROUTINE(cave_glow_dark_after_blue) {
    wait_then(g, 0u);
}

ROUTINE(update_cave_glow) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        list_same_effects(g);
        if ((uint8_t)g->y != 0u) {
            remove_object(g);
            return;
        }
        add_obj8(g, OBJ_STATE, 1);
        set_ram8(g, WRAM_COLOUR_SELECT, 0u);
        set_ram8(g, WRAM_COLOUR_MATH, 1u);
        set_obj16(g, OBJ_ANIM_STEP, 0u);
        set_obj16(g, OBJ_SPRITE_SET, 0u);
        set_obj16(g, OBJ_TILE_BASE, 0u);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: cave_glow_red_up(g); break;
    case 0x02u: cave_glow_red_hold(g); break;
    case 0x04u: cave_glow_red_down(g); break;
    case 0x06u: cave_glow_dark_after_red(g); break;
    case 0x08u: cave_glow_blue_up(g); break;
    case 0x0Au: cave_glow_blue_hold(g); break;
    case 0x0Cu: cave_glow_blue_down(g); break;
    case 0x0Eu: cave_glow_dark_after_blue(g); break;
    default: break;
    }
    set_ram8(g, WRAM_FIXED_RED, obj8(g, OBJ_ANIM_STEP + 1u));
    set_ram8(g, WRAM_FIXED_GREEN, obj8(g, OBJ_FRAME));
    set_ram8(g, WRAM_FIXED_BLUE, obj8(g, OBJ_ANIM_FLAGS));
}
