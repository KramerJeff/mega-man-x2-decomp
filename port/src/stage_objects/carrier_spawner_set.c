#include "common.h"

#define SET_NEXT OBJ_VISIBLE

ROUTINE(carrier_spawner_set_start) {
    set_obj8(g, OBJ_TYPE, 0x03u);
    list_same_small_objects(g);
    set_obj8(g, OBJ_TYPE, 0x05u);
    set_obj8(g, SET_NEXT, (uint8_t)g->y);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(carrier_spawner_set_fill) {
    for (;;) {
        if (obj8(g, SET_NEXT) >= 6u) {
            set_obj8(g, OBJ_STATE, 4u);
            break;
        }
        find_small_object_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t slot = g->x;
        set_slot8(g, slot, OBJ_ACTIVE, 1u);
        set_slot8(g, slot, OBJ_TYPE, 0x03u);
        set_slot8(g, slot, OBJ_PARAM, obj8(g, SET_NEXT));
        set_slot8(g, slot, OBJ_STATE, 0u);
        set_slot8(g, slot, OBJ_SUB_STATE, 0u);
        set_slot8(g, slot, OBJ_STEP, 0u);
        set_slot16(g, slot, OBJ_X, obj16(g, OBJ_X));
        set_slot16(g, slot, OBJ_Y, obj16(g, OBJ_Y));
        add_obj8(g, SET_NEXT, 2);
    }
    narrow_index(g);
}

ROUTINE(carrier_spawner_set_remove) {
    remove_and_respawn(g);
}

ROUTINE(update_carrier_spawner_set) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: carrier_spawner_set_start(g); break;
    case 2u: carrier_spawner_set_fill(g); break;
    case 4u: carrier_spawner_set_remove(g); break;
    default: break;
    }
}
