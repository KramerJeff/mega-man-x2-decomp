#include "common.h"

ROUTINE(assembly_tray_trigger_check) {
    set_obj8(g, OBJ_TYPE, 0x06u);
    list_same_small_objects(g);
    set_obj8(g, OBJ_TYPE, 0x07u);
    set_obj8(g, OBJ_STATE, (uint8_t)g->y == 0u ? 2u : 4u);
}

ROUTINE(assembly_tray_trigger_spawn) {
    find_small_object_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_slot8(g, slot, OBJ_ACTIVE, 1u);
        set_slot8(g, slot, OBJ_TYPE, 0x06u);
        set_slot8(g, slot, OBJ_PARAM, obj8(g, OBJ_VISIBLE));
        set_slot8(g, slot, OBJ_STATE, 0u);
        set_slot8(g, slot, OBJ_SUB_STATE, 0u);
        set_slot8(g, slot, OBJ_STEP, 0u);
        set_slot16(g, slot, OBJ_X, obj16(g, OBJ_X));
        set_slot16(g, slot, OBJ_Y, obj16(g, OBJ_Y));
        set_obj8(g, OBJ_STATE, 4u);
    }
    narrow_index(g);
}

ROUTINE(assembly_tray_trigger_remove) {
    remove_and_respawn(g);
}

ROUTINE(update_assembly_tray_trigger) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: assembly_tray_trigger_check(g); break;
    case 2u: assembly_tray_trigger_spawn(g); break;
    case 4u: assembly_tray_trigger_remove(g); break;
    default: break;
    }
}
