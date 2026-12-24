#include "common.h"

#define CARRIER_DELAY OBJ_VISIBLE
#define CARRIER_STEP OBJ_SPAWN_FLAG
#define CARRIER_PATTERN OBJ_FRAME_FLAGS

ROUTINE(carrier_spawner_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, CARRIER_STEP, 1u);
    set_obj8(g, CARRIER_PATTERN, 0u);
}

ROUTINE(check_player_near_carriers) {
    uint16_t x = ram16(g, WRAM_PLAYER_X);
    g->z = negative16((uint32_t)x - 0x1100u) || !negative16((uint32_t)x - 0x1600u);
}

static uint8_t carrier_data(Game *g, uint16_t at) {
    return table8(g, CARRIER_SPAWNER_RUN_DATA, at);
}

static void add_cargo(Game *g, uint16_t effect) {
    set_slot8(g, effect, OBJ_ACTIVE, 1u);
    set_slot8(g, effect, OBJ_TYPE, 0x10u);
    set_slot8(g, effect, OBJ_ATTR, 0x20u);
    uint8_t cargo;
    for (;;) {
        uint8_t step = obj8(g, CARRIER_STEP);
        g->y = (uint8_t)(carrier_data(g, obj8(g, CARRIER_PATTERN)) + step);
        add_obj8(g, CARRIER_STEP, 1);
        cargo = carrier_data(g, g->y);
        if (!(cargo & 0x80u)) {
            break;
        }
        set_obj8(g, CARRIER_STEP, 0u);
        set_obj8(g, CARRIER_PATTERN, random8(g) & 0x0Fu);
    }
    uint16_t item = ram16(g, 0x0000u);
    g->y = item;
    if (cargo == 0u) {
        set_slot8(g, item, 0x27u, 0u);
        set_slot8(g, item, 0x28u, 0u);
        for (uint16_t i = 0u; i < 4u; i++) {
            set_slot8(g, effect, i, 0u);
        }
        return;
    }
    set_slot8(g, item, 0x29u, cargo);
    set_slot8(g, effect, OBJ_PARAM, cargo);
    set_slot8(g, effect, 1u, 0u);
    set_slot8(g, effect, 2u, 4u);
    set_slot8(g, effect, 3u, 0u);
}

ROUTINE(carrier_spawner_run) {
    check_player_near_carriers(g);
    if (g->z) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x != 0u) {
        add_obj8(g, CARRIER_DELAY, -1);
        if (obj8(g, CARRIER_DELAY) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 0u);
        }
        return;
    }
    find_item_slot(g);
    if (!g->z) {
        return;
    }
    uint16_t item = g->x;
    set_slot8(g, item, OBJ_ACTIVE, 1u);
    set_slot8(g, item, OBJ_TYPE, 0x08u);
    set_slot8(g, item, OBJ_PARAM, obj8(g, OBJ_PARAM));
    set_a8(g, (uint8_t)((obj8(g, OBJ_PARAM) << 1) & 0xFEu));
    g->y = g->a;
    set_slot16(g, item, OBJ_X, table16(g, CARRIER_SPAWNER_RUN_X, g->y));
    set_slot16(g, item, OBJ_Y, table16(g, CARRIER_SPAWNER_RUN_Y, g->y));
    set_slot8(g, item, OBJ_STATE, 0u);
    set_slot8(g, item, OBJ_SUB_STATE, 0u);
    set_slot8(g, item, OBJ_STEP, 0u);
    set_ram16(g, 0x0000u, item);
    find_effect_slot(g);
    if (g->z) {
        uint16_t effect = g->x;
        set_slot16(g, item, 0x27u, effect);
        add_cargo(g, effect);
    }
    set_obj8(g, CARRIER_DELAY, 0x78u);
    set_obj8(g, OBJ_SUB_STATE, 1u);
}

ROUTINE(carrier_spawner_remove) {
    remove_object(g);
}

ROUTINE(update_carrier_spawner) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: carrier_spawner_start(g); break;
    case 2u: carrier_spawner_run(g); break;
    case 4u: carrier_spawner_remove(g); break;
    default: break;
    }
}
