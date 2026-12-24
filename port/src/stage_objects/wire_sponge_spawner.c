#include "common.h"

ROUTINE(update_wire_sponge_spawner) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        clear_enemies(g);
        return;
    }
    find_enemy_slot(g);
    uint16_t slot = g->x;
    count_slot(g, slot, 0x23u);
    set_slot8(g, slot, OBJ_PARAM, obj8(g, OBJ_PARAM));
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_slot16(g, slot, OBJ_Y, 0x04A0u);
    }
    narrow_index(g);
    remove_object(g);
}
