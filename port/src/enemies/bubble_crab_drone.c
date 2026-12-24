#include "helpers.h"

#define DRONE_PARENT 0x33u
#define DRONE_PALETTE 0x35u
#define DRONE_COLUMN 0x36u
#define DRONE_ROW 0x37u
#define DRONE_SPREAD_TIME 0x38u
#define PARENT_LINK 0x37u
#define DRONES_OUT (WRAM_BOSS_VARS + 64u)
#define CX4_X 0x7F80u
#define CX4_Y 0x7F83u
#define CX4_SPEED 0x7F86u
#define CX4_X_SPEED 0x7F89u
#define CX4_Y_SPEED 0x7F8Cu

static uint8_t parent8(Game *g, uint32_t field) {
    return mem8(g, 0x060000u + g->x + field);
}

static uint16_t parent16(Game *g, uint32_t field) {
    return mem16(g, 0x060000u + g->x + field);
}

ROUTINE(update_bubble_crab_drone) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: bubble_crab_drone_start(g); break;
    case 2u: bubble_crab_drone_run(g); break;
    case 4u: bubble_crab_drone_destroyed(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_drone_start) {
    uint16_t bubble;
    uint8_t attr;
    find_enemy_shot_slot(g);
    if (!g->z) {
        remove_object(g);
        return;
    }
    bubble = g->x;
    add_ram8(g, bubble + OBJ_ACTIVE, 1);
    set_ram8(g, bubble + OBJ_TYPE, 9u);
    set_ram8(g, bubble + OBJ_PARAM, 6u);
    add_ram8(g, DRONES_OUT, 1);
    set_ram16(g, bubble + PARENT_LINK, g->dp);
    g->x = obj16(g, DRONE_PARENT);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_TILE_BASE, parent8(g, OBJ_TILE_BASE));
    attr = (uint8_t)((parent8(g, OBJ_ATTR) & 0xF1u) | 0x0Cu);
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, DRONE_PALETTE, attr & 0x0Eu);
    set_obj8(g, OBJ_HEALTH, 3u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 8u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0180u);
    set_obj16(g, OBJ_X, parent16(g, OBJ_X));
    set_obj16(g, OBJ_Y, parent16(g, OBJ_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)BUBBLE_CRAB_DRONE_START_HITBOX);
    g->x &= 0xFFu;
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_WEAKNESS, 8u);
    set_obj8(g, OBJ_SPRITE_SET, 0x33u);
    start_anim(g, 0x13u);
    bubble_crab_drone_run(g);
}

ROUTINE(bubble_crab_drone_run) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, DRONE_PALETTE)));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: bubble_crab_drone_rise(g); break;
    case 2u: bubble_crab_drone_spread(g); break;
    case 4u: bubble_crab_drone_float(g); break;
    case 6u: bubble_crab_drone_attack(g); break;
    default: break;
    }
    if (obj8(g, OBJ_INVULNERABLE) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        if ((obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
        }
    }
    check_far_off_screen(g);
    if (g->c) {
        remove_object(g);
    }
    draw_on_screen(g);
}

ROUTINE(bubble_crab_drone_rise) {
    uint16_t water;
    move_object(g);
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    water = ram16(g, WRAM_WATER_LEVEL);
    g->c = water >= obj16(g, OBJ_Y);
    if (!((uint16_t)(water - obj16(g, OBJ_Y)) & 0x8000u)) {
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_ram8(g, 0x0000u, (uint8_t)(obj8(g, DRONE_COLUMN) << 3));
        g->x = (uint8_t)((uint8_t)(obj8(g, DRONE_ROW) << 1) + ram8(g, 0x0000u));
        set_obj16(g, OBJ_X_SPEED, (uint16_t)((uint16_t)(rom16(g, BUBBLE_CRAB_DRONE_RISE_DATA + g->x) - obj16(g, OBJ_X) + ram16(g, WRAM_CAMERA_X)) << 2));
        set_obj8(g, DRONE_SPREAD_TIME, 0x40u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    step_anim(g);
}

static void stay_on_water(Game *g) {
    set_obj16(g, OBJ_Y, ram16(g, WRAM_WATER_LEVEL));
}

ROUTINE(bubble_crab_drone_spread) {
    move_object(g);
    stay_on_water(g);
    add_obj8(g, DRONE_SPREAD_TIME, -1);
    if (obj8(g, DRONE_SPREAD_TIME) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
    step_anim(g);
}

ROUTINE(bubble_crab_drone_float) {
    stay_on_water(g);
    step_anim(g);
}

ROUTINE(bubble_crab_drone_attack) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bubble_crab_drone_aim(g); break;
    case 2u: bubble_crab_drone_fly(g); break;
    default: break;
    }
}

ROUTINE(bubble_crab_drone_aim) {
    set_obj8(g, OBJ_STEP, 2u);
    reg_write16(g, CX4_SPEED, 0x0400u);
    reg_write16(g, CX4_X, (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)));
    reg_write16(g, CX4_Y, (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)));
    set_a8(g, 2u);
    g->y = 0x0Du;
    cx4_run(g);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, CX4_X_SPEED));
    set_obj16(g, OBJ_Y_SPEED, reg_read16(g, CX4_Y_SPEED));
    if ((obj16(g, OBJ_X_SPEED) | obj16(g, OBJ_Y_SPEED)) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
    }
    bubble_crab_drone_fly(g);
}

ROUTINE(bubble_crab_drone_fly) {
    move_object(g);
    step_anim(g);
}

ROUTINE(bubble_crab_drone_destroyed) {
    spawn_explosion(g);
    remove_object(g);
}
