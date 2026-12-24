#include "common.h"

ROUTINE(update_boss_teleporter_setup) {
    uint8_t param = obj8(g, OBJ_PARAM);
    g->x = param;
    if (mem8(g, 0x060000u | ((BOSS_TELEPORTER_WAIT_DATA + param) & 0xFFFFu)) & ram8(g, WRAM_REMATCHES_WON)) {
        set_ram16(g, 0x002Cu, obj16(g, OBJ_X));
        set_ram16(g, 0x002Eu, obj16(g, OBJ_Y));
        set_a8(g, 3u);
        change_blocks_at(g);
    } else {
        find_item_slot(g);
        if (g->z) {
            uint16_t item = g->x;
            set_slot8(g, item, OBJ_ACTIVE, (uint8_t)(slot8(g, item, OBJ_ACTIVE) + 1u));
            set_slot8(g, item, OBJ_TYPE, 0x0Du);
            set_slot8(g, item, OBJ_PARAM, obj8(g, OBJ_PARAM));
            copy_position(g);
        }
        g->x &= 0xFFu;
        g->y &= 0xFFu;
    }
    remove_object(g);
}
