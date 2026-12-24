#ifndef MMX2_WEAPONS_CHAIN_H
#define MMX2_WEAPONS_CHAIN_H

#include "common.h"

#define OBJ_REACH_TIMER 0x37u
#define OBJ_START_FACING 0x38u
#define OBJ_HELD_ITEM 0x3Du
#define SCRATCH_AMOUNT 0x0000u
#define CHAIN_ENERGY (WRAM_WEAPON_ENERGY + 9u)
#define ENERGY_MASK 0x3FFFu
#define ENERGY_CHANGED 0xC000u

static inline void drain_chain_energy(Game *g, uint16_t amount) {
    set_ram16(g, SCRATCH_AMOUNT, amount);
    armour_halve_damage(g);
    uint16_t left = (uint16_t)((ram16(g, CHAIN_ENERGY) & ENERGY_MASK) - ram16(g, SCRATCH_AMOUNT));
    if (left >= 0x8000u) {
        left = 0u;
    }
    set_ram16(g, CHAIN_ENERGY, (uint16_t)(left | ENERGY_CHANGED));
}

static inline bool hits_grabbable_wall(const Game *g) {
    uint8_t tile = obj8(g, OBJ_WALL_TILE);
    return (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) != 0u && tile != 0x39u && tile != 0x3Au;
}

static inline void turn_back(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 4u);
    negate_obj16(g, OBJ_X_SPEED);
}

static inline void stop_in_wall(Game *g) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X));
    set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y));
}

static inline void stop_chain_if_needed(Game *g) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj8(g, OBJ_INVULNERABLE, 0x0Au);
}

static inline void pull_player_along(Game *g) {
    strike_chain_player_arrived(g);
    bool done = !g->z;
    if (!done) {
        strike_chain_pull_blocked(g);
        done = !g->z;
    }
    if (done) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_ram16(g, WRAM_PLAYER_Y_SPEED, 0u);
        return;
    }
    int step = (int8_t)(uint8_t)(obj16(g, OBJ_X_SPEED) >> 8);
    add_ram16(g, WRAM_PLAYER_X, step);
    g->x = ram8(g, WRAM_PLAYER_MUZZLE);
    uint16_t offset = (uint16_t)(int16_t)(int8_t)rom8(g, MUZZLE_Y + g->x);
    set_ram16(g, WRAM_PLAYER_Y, (uint16_t)(obj16(g, OBJ_Y) - offset));
}

static inline void bring_item_along(Game *g) {
    uint16_t item = obj16(g, OBJ_HELD_ITEM);
    set_ram16(g, item + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, item + OBJ_Y, obj16(g, OBJ_Y));
    move_object_x(g);
    strike_chain_hook_returned(g);
    if (!g->z) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
}

static inline void reel_in(Game *g) {
    move_object_x(g);
    strike_chain_hook_returned(g);
    if (!g->z) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
}

static inline void release_held_item(Game *g) {
    g->x = obj16(g, OBJ_HELD_ITEM);
    if (g->x != 0u) {
        check_item_can_be_pulled(g);
        if (g->z) {
            set_ram8(g, g->x + OBJ_WEAKNESS, 0u);
        }
    }
}

static inline void spawn_links(Game *g, uint8_t kind) {
    for (g->y = 8u; g->y < 0x8000u; g->y--) {
        find_shot_effect_slot(g);
        if (!g->z) {
            break;
        }
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 3u);
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)(g->y | kind));
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

#endif
