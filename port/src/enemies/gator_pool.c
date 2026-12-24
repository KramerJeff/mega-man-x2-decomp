#include "helpers.h"

#define POOL_SPEED_FRACTION 0x33u
#define POOL_SPEED_LOW 0x34u
#define POOL_SPEED_HIGH 0x35u
#define POOL_PULL 0x36u
#define POOL_ROUND 0x39u
#define POOL_LIMIT 0x3Au
#define POOL_WAVES_LEFT 0x3Cu
#define POOL_CALM (WRAM_SCENE_VARS + 1u)
#define POOL_CURSOR (WRAM_SCENE_VARS + 4u)
#define POOL_SURFACE_FLAG 0x1F6Au
#define POOL_HEIGHTS 0x6B00u

static void next_state(Game *g) {
    add_obj8(g, OBJ_STATE, 2);
}

static void load_speed(Game *g, uint8_t entry) {
    g->x = entry;
    set_obj8(g, POOL_SPEED_FRACTION, rom8(g, GATOR_POOL_LOAD_RISE_SPEED_DATA + entry));
    set_obj8(g, POOL_SPEED_LOW, rom8(g, GATOR_POOL_LOAD_RISE_SPEED_DATA_2 + entry));
    set_obj8(g, POOL_SPEED_HIGH, rom8(g, GATOR_POOL_LOAD_RISE_SPEED_DATA_3 + entry));
    set_obj8(g, POOL_PULL, rom8(g, GATOR_POOL_LOAD_RISE_SPEED_DATA_4 + entry));
}

static uint32_t speed(const Game *g) {
    return obj8(g, POOL_SPEED_FRACTION) | ((uint32_t)obj8(g, POOL_SPEED_LOW) << 8) | ((uint32_t)obj8(g, POOL_SPEED_HIGH) << 16);
}

static void move_surface(Game *g, uint32_t new_speed) {
    uint32_t height = obj8(g, OBJ_Y_SUB) | ((uint32_t)obj8(g, OBJ_Y) << 8) | ((uint32_t)obj8(g, OBJ_Y + 1u) << 16);
    set_obj8(g, POOL_SPEED_FRACTION, (uint8_t)new_speed);
    set_obj8(g, POOL_SPEED_LOW, (uint8_t)(new_speed >> 8));
    set_obj8(g, POOL_SPEED_HIGH, (uint8_t)(new_speed >> 16));
    height += new_speed & 0xFFFFFFu;
    set_obj8(g, OBJ_Y_SUB, (uint8_t)height);
    set_obj8(g, OBJ_Y, (uint8_t)(height >> 8));
    set_obj8(g, OBJ_Y + 1u, (uint8_t)(height >> 16));
}

ROUTINE(update_gator_pool) {
    uint8_t state = obj8(g, OBJ_STATE);
    if (state != 0u && ram8(g, WRAM_PLAYER_WEAPON_WAIT) == 0u && (ram8(g, WRAM_PLAYER_PAD_PRESSED) & 0x30u)) {
        set_ram8(g, WRAM_PLAYER_WEAPON_WAIT, 4u);
    } else {
        g->x = state;
        switch (state) {
        case 0u: gator_pool_start(g); break;
        case 2u: gator_pool_calm_start(g); break;
        case 4u: gator_pool_calm_rise(g); break;
        case 6u: gator_pool_calm_rising(g); break;
        case 8u: gator_pool_calm_fall(g); break;
        case 10u: gator_pool_calm_falling(g); break;
        case 12u: gator_pool_storm_start(g); break;
        case 14u: gator_pool_storm_rise(g); break;
        case 16u: gator_pool_storm_rising(g); break;
        case 18u: gator_pool_storm_fall(g); break;
        case 20u: gator_pool_storm_falling(g); break;
        default: break;
        }
    }
    if (ram8(g, POOL_CALM) == 0u) {
        gator_pool_hold_player(g);
    }
}

ROUTINE(gator_pool_start) {
    gator_pool_reset(g);
    next_state(g);
    set_ram8(g, WRAM_SCENE_VARS, 0u);
    set_ram8(g, POOL_CALM, 0u);
}

ROUTINE(gator_pool_calm_start) {
    set_obj8(g, POOL_ROUND, 5u);
    gator_pool_calm_rise(g);
}

ROUTINE(gator_pool_calm_rise) {
    gator_pool_begin_rise(g);
    gator_pool_calm_rising(g);
}

ROUTINE(gator_pool_calm_rising) {
    gator_pool_rise_step(g);
}

ROUTINE(gator_pool_calm_fall) {
    gator_pool_begin_fall(g);
    gator_pool_calm_falling(g);
}

ROUTINE(gator_pool_calm_falling) {
    gator_pool_fall_step(g);
    if (!g->c) {
        return;
    }
    if (ram8(g, WRAM_SCENE_VARS) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Cu);
    set_obj8(g, POOL_ROUND, 0u);
}

ROUTINE(gator_pool_storm_start) {
    g->x = obj8(g, POOL_ROUND);
    set_obj8(g, POOL_WAVES_LEFT, rom8(g, GATOR_POOL_STORM_START_DATA + g->x));
    next_state(g);
    gator_pool_storm_rise(g);
}

ROUTINE(gator_pool_storm_rise) {
    gator_pool_begin_rise(g);
    gator_pool_storm_rising(g);
}

ROUTINE(gator_pool_storm_rising) {
    gator_pool_rise_step(g);
}

ROUTINE(gator_pool_storm_fall) {
    gator_pool_begin_fall(g);
    gator_pool_storm_falling(g);
}

ROUTINE(gator_pool_storm_falling) {
    gator_pool_fall_step(g);
    if (!g->c) {
        return;
    }
    add_obj8(g, POOL_WAVES_LEFT, -1);
    if (obj8(g, POOL_WAVES_LEFT) != 0u) {
        set_obj8(g, OBJ_STATE, 0x0Eu);
        return;
    }
    add_obj8(g, POOL_ROUND, 1);
    if (obj8(g, POOL_ROUND) != 5u) {
        set_obj8(g, OBJ_STATE, 0x0Cu);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_ram8(g, WRAM_SCENE_VARS, 0u);
}

ROUTINE(gator_pool_begin_rise) {
    set_a8(g, obj8(g, POOL_ROUND));
    gator_pool_load_rise_speed(g);
    next_state(g);
}

ROUTINE(gator_pool_rise_step) {
    gator_pool_subtract_speed(g);
    gator_pool_add_heights(g);
    if (obj16(g, OBJ_Y) < obj16(g, POOL_LIMIT)) {
        next_state(g);
    }
}

ROUTINE(gator_pool_begin_fall) {
    set_a8(g, obj8(g, POOL_ROUND));
    gator_pool_load_fall_speed(g);
    next_state(g);
}

ROUTINE(gator_pool_fall_step) {
    gator_pool_add_speed(g);
    gator_pool_add_heights(g);
    g->c = obj16(g, OBJ_Y) >= obj16(g, POOL_LIMIT);
}

ROUTINE(gator_pool_reset) {
    set_ram8(g, POOL_CURSOR, 0u);
    set_obj8(g, POOL_LIMIT, 0u);
    set_obj8(g, POOL_LIMIT + 1u, 1u);
    set_obj8(g, OBJ_Y, 0u);
    set_obj8(g, OBJ_Y + 1u, 1u);
    set_ram8(g, POOL_SURFACE_FLAG, 1u);
    add_ram8(g, WRAM_POOL_SURFACE_DRAW, 1);
}

ROUTINE(gator_pool_add_heights) {
    uint8_t height = obj8(g, OBJ_Y);
    uint8_t cursor = ram8(g, POOL_CURSOR);
    for (g->y = 2u; g->y != 0u; g->y--) {
        cursor--;
        if (cursor == 0xFFu) {
            cursor = 0x7Fu;
        }
        reg_write8(g, POOL_HEIGHTS + cursor, height);
    }
    g->x = cursor;
    set_ram8(g, POOL_CURSOR, cursor);
    set_ram8(g, WRAM_POOL_SURFACE_SHAPE, height);
    set_ram8(g, WRAM_POOL_SURFACE_SHAPE + 1u, cursor);
    add_ram8(g, WRAM_POOL_SURFACE_DRAW, 1);
}

ROUTINE(gator_pool_load_fall_speed) {
    load_speed(g, (uint8_t)(((uint8_t)g->a << 3) | 4u));
}

ROUTINE(gator_pool_load_rise_speed) {
    load_speed(g, (uint8_t)((uint8_t)g->a << 3));
}

ROUTINE(gator_pool_add_speed) {
    move_surface(g, speed(g) + obj8(g, POOL_PULL));
}

ROUTINE(gator_pool_subtract_speed) {
    move_surface(g, speed(g) - obj8(g, POOL_PULL) - 1u);
}

ROUTINE(gator_pool_hold_player) {
    g->x = ram8(g, WRAM_PLAYER_X);
    g->y = (uint8_t)(ram8(g, WRAM_PLAYER_Y) + 0x14u);
    gator_pool_compare_height(g);
    if (!g->c) {
        set_ram8(g, WRAM_PLAYER_Y, (uint8_t)(ram8(g, 0x0002u) - 0x10u));
        set_ram8(g, WRAM_PLAYER_CONTACT, 4u);
    }
}

ROUTINE(gator_pool_compare_height) {
    set_ram8(g, 0x0000u, (uint8_t)g->y);
    g->x = (uint8_t)(((uint8_t)g->x >> 1) + ram8(g, POOL_CURSOR)) & 0x7Fu;
    set_ram8(g, 0x0002u, (uint8_t)(reg_read8(g, POOL_HEIGHTS + g->x) + 0xD0u));
    g->c = ram8(g, 0x0002u) >= ram8(g, 0x0000u);
}
