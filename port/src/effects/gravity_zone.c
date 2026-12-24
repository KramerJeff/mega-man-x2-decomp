#include "common.h"

#define ZONE_TIME OBJ_X_SPEED
#define ZONE_PARTICLE_SLOT OBJ_Y_SPEED
#define ZONE_SIGN_SLOT OBJ_ANIM_STEP
#define ZONE_SPAWN_TIME OBJ_ATTR
#define PULL_ACCEL 0x0000u
#define JUNK_LIMIT 0x40u

static uint8_t zone_at(const Game *g) {
    return (uint8_t)(obj8(g, OBJ_PARAM) * 9u);
}

static bool is_outside_width(Game *g, uint16_t x, uint8_t at) {
    return x < table16(g, HANGED_REPLOID_SET_GRAVITY_DATA, at) || x >= table16(g, HANGED_REPLOID_SET_GRAVITY_DATA_2, at);
}

ROUTINE(gravity_zone_check_player) {
    uint8_t at = zone_at(g);
    uint16_t x = (uint16_t)(ram16(g, WRAM_PLAYER_X) + 0x00C0u);
    bool inside = false;
    if (x >= table16(g, HANGED_REPLOID_SET_GRAVITY_DATA, at)
        && (uint16_t)(x - 0x0180u) < table16(g, HANGED_REPLOID_SET_GRAVITY_DATA_2, at)) {
        uint16_t y = ram16(g, WRAM_PLAYER_Y);
        inside = y >= table16(g, GRAVITY_ZONE_LIGHT_DATA, at) && y < table16(g, GRAVITY_ZONE_LIGHT_DATA_2, at);
    }
    g->c = !inside;
    g->y = at;
    g->x &= 0xFFu;
}

ROUTINE(gravity_zone_pull_player) {
    uint8_t at = zone_at(g);
    g->y = at;
    g->x &= 0xFFu;
    set_ram8(g, WRAM_PLAYER_Y_ACCEL,
             is_outside_width(g, ram16(g, WRAM_PLAYER_X), at) ? 0x40u : ram8(g, PULL_ACCEL));
}

ROUTINE(gravity_zone_check_junk_room) {
    set_obj8(g, OBJ_TYPE, 0x1Au);
    list_same_effects(g);
    set_obj8(g, OBJ_TYPE, 0x1Bu);
    g->y &= 0xFFu;
    g->c = g->y >= JUNK_LIMIT;
}

ROUTINE(gravity_zone_restore_palette) {
    for (int i = 4; i >= 0; i -= 2) {
        set_ram16(g, WRAM_PALETTE + 186u + (uint32_t)i, mem16(g, GRAVITY_ZONE_RESTORE_PALETTE_PALETTE + (uint32_t)i));
    }
    g->x = 0xFEu;
    g->y &= 0xFFu;
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
}

static void drop_helper(Game *g, uint32_t field) {
    uint16_t slot = obj16(g, field);
    g->x = slot;
    if (slot != 0u) {
        set_slot16(g, slot, 0u, 0u);
        set_slot16(g, slot, 2u, 0u);
        set_obj16(g, field, 0u);
    }
}

ROUTINE(gravity_zone_remove_helpers) {
    drop_helper(g, ZONE_PARTICLE_SLOT);
    drop_helper(g, ZONE_SIGN_SLOT);
    narrow_index(g);
}

static void set_up_helper(Game *g, uint16_t slot, uint8_t type, uint8_t param) {
    count_slot(g, slot, type);
    set_slot8(g, slot, OBJ_PARAM, param);
    set_slot8(g, slot, OBJ_STATE, 0u);
    set_slot16(g, slot, OBJ_SUB_STATE, 0u);
    set_slot16(g, slot, OBJ_X, obj16(g, OBJ_X));
    set_slot16(g, slot, OBJ_Y, obj16(g, OBJ_Y));
}

ROUTINE(gravity_zone_spawn_helpers) {
    uint8_t kind = (uint8_t)g->a;
    find_effect_slot(g);
    if (g->z) {
        set_obj16(g, ZONE_PARTICLE_SLOT, g->x);
        set_up_helper(g, g->x, 0x33u, kind);
        find_enemy_slot(g);
        if (g->z) {
            set_obj16(g, ZONE_SIGN_SLOT, g->x);
            set_up_helper(g, g->x, 0x02u, 0x07u);
        }
    }
}

static void drop_junk(Game *g, bool heavy) {
    add_obj8(g, ZONE_SPAWN_TIME, -1);
    if (obj8(g, ZONE_SPAWN_TIME) != 0u) {
        return;
    }
    gravity_zone_check_junk_room(g);
    if (g->c) {
        return;
    }
    set_obj8(g, ZONE_SPAWN_TIME, (uint8_t)((random8(g) & 0x1Fu) + 1u));
    uint8_t layer = random8(g) & 3u;
    uint16_t slot;
    if (layer != 0u) {
        layer--;
        if (layer >= 2u) {
            layer = 1u;
        }
        set_obj8(g, OBJ_LAYER, layer);
        find_effect_slot(g);
        if (!g->z) {
            return;
        }
        slot = g->x;
        set_slot8(g, slot, OBJ_TYPE, 0x1Au);
    } else {
        find_enemy_shot_slot(g);
        if (!g->z) {
            return;
        }
        slot = g->x;
        set_slot8(g, slot, OBJ_TYPE, 0x0Au);
        set_obj8(g, OBJ_LAYER, 0u);
    }
    set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
    set_slot8(g, slot, OBJ_STATE, 0u);
    set_slot8(g, slot, OBJ_SUB_STATE, 0u);
    set_slot8(g, slot, OBJ_STEP, 0u);
    set_slot8(g, slot, OBJ_PARAM, heavy ? obj8(g, OBJ_LAYER) : (uint8_t)(obj8(g, OBJ_LAYER) | 0x80u));
    uint8_t at = zone_at(g);
    g->y = at;
    uint16_t x;
    do {
        random(g);
        uint16_t spread = (uint16_t)((ram16(g, WRAM_RANDOM_SEED) & 0xFFu) * 2u - 0x100u);
        set_ram16(g, 0x0000u, spread);
        x = (uint16_t)(ram16(g, WRAM_PLAYER_X) + spread);
    } while (is_outside_width(g, x, at));
    set_slot16(g, slot, 5u, x);
    if (heavy) {
        uint16_t top = table16(g, GRAVITY_ZONE_LIGHT_DATA, at);
        set_slot16(g, slot, 8u, top);
        set_ram16(g, 0x000Cu + at, top);
        set_slot16(g, slot, 0x1Au, table16(g, GRAVITY_ZONE_LIGHT_DATA_2, at));
    } else {
        uint16_t bottom = table16(g, GRAVITY_ZONE_LIGHT_DATA_2, at);
        set_slot16(g, slot, 8u, bottom);
        set_slot16(g, slot, 0x1Au, bottom);
        set_slot16(g, slot, 0x0Cu, table16(g, GRAVITY_ZONE_LIGHT_DATA, at));
    }
}

static void pull(Game *g, uint8_t state, uint8_t accel) {
    set_ram8(g, WRAM_SCENE_VARS, state);
    set_ram8(g, PULL_ACCEL, accel);
    gravity_zone_pull_player(g);
}

ROUTINE(gravity_zone_light) {
    pull(g, 1u, 0x20u);
    drop_junk(g, false);
}

ROUTINE(gravity_zone_heavy) {
    pull(g, 2u, 0x80u);
    drop_junk(g, true);
}

ROUTINE(gravity_zone_normal) {
    pull(g, 0u, 0x40u);
}

static void start_helpers(Game *g, uint8_t kind) {
    set_a8(g, kind);
    gravity_zone_spawn_helpers(g);
    narrow_index(g);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(gravity_zone_light_only_start) {
    start_helpers(g, 0x1Cu);
}

ROUTINE(gravity_zone_heavy_only_start) {
    start_helpers(g, 0x1Du);
}

ROUTINE(gravity_zone_light_only) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: gravity_zone_light_only_start(g); break;
    case 2u: gravity_zone_light(g); break;
    default: break;
    }
}

ROUTINE(gravity_zone_heavy_only) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: gravity_zone_heavy_only_start(g); break;
    case 2u: gravity_zone_heavy(g); break;
    default: break;
    }
}

ROUTINE(gravity_zone_cycle) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj16(g, ZONE_TIME, (uint16_t)(obj16(g, ZONE_TIME) - 1u));
    if (obj16(g, ZONE_TIME) != 0u) {
        g->x = obj8(g, OBJ_STEP);
        switch (g->x) {
        case 0u:
        case 4u: gravity_zone_normal(g); break;
        case 2u: gravity_zone_light(g); break;
        case 6u: gravity_zone_heavy(g); break;
        default: break;
        }
        return;
    }
    gravity_zone_remove_helpers(g);
    gravity_zone_restore_palette(g);
    narrow_index(g);
    uint8_t step = (uint8_t)(obj8(g, OBJ_STEP) + 2u);
    if (step >= 8u) {
        step = 0u;
    }
    set_obj8(g, OBJ_STEP, step);
    if (step == 2u || step == 6u) {
        set_a8(g, step == 2u ? 0x1Cu : 0x1Du);
        gravity_zone_spawn_helpers(g);
    }
    g->x = obj8(g, OBJ_STEP);
    set_obj16(g, ZONE_TIME, table16(g, GRAVITY_ZONE_CYCLE_X_SPEED, g->x));
}

ROUTINE(gravity_zone_start) {
    list_same_effects(g);
    if ((uint8_t)g->y != 0u) {
        remove_and_respawn(g);
        return;
    }
    set_obj16(g, ZONE_TIME, 0x000Au);
    set_obj16(g, ZONE_PARTICLE_SLOT, 0u);
    set_obj16(g, ZONE_SIGN_SLOT, 0u);
    set_obj8(g, ZONE_SPAWN_TIME, 1u);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_PARAM));
    g->x = zone_at(g);
    set_obj8(g, OBJ_SUB_STATE, table8(g, GRAVITY_ZONE_START_SUB_STATE, g->x));
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(gravity_zone_run) {
    gravity_zone_check_player(g);
    if (g->c) {
        set_ram8(g, WRAM_SCENE_VARS, 0u);
        gravity_zone_remove_helpers(g);
        gravity_zone_restore_palette(g);
        remove_and_respawn(g);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: gravity_zone_light_only(g); break;
    case 2u: gravity_zone_heavy_only(g); break;
    case 4u: gravity_zone_cycle(g); break;
    default: break;
    }
}

ROUTINE(update_gravity_zone) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: gravity_zone_start(g); break;
    case 2u: gravity_zone_run(g); break;
    default: break;
    }
}
