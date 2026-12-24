#include "common.h"

#define PALETTE_WAIT OBJ_X_SUB
#define PALETTE_STEP (OBJ_X + 1u)

ROUTINE(update_gator_stage_palette) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        list_same_small_objects(g);
        if ((uint8_t)g->y != 0u) {
            remove_and_respawn(g);
            return;
        }
        set_obj16(g, PALETTE_WAIT, 0x12C0u);
        set_obj8(g, PALETTE_STEP, obj8(g, OBJ_PARAM));
        add_obj8(g, OBJ_STATE, 1);
        return;
    }
    narrow_index(g);
    if (ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS) == 0u && (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        uint16_t wait = obj16(g, PALETTE_WAIT);
        if (wait != 0u) {
            set_obj16(g, PALETTE_WAIT, (uint16_t)(wait - 1u));
        } else {
            g->x = obj8(g, PALETTE_STEP);
            if (!(table16(g, UPDATE_GATOR_STAGE_PALETTE_DATA, g->x) & 0x8000u)) {
                set_obj16(g, PALETTE_WAIT, 0x04B0u);
                uint16_t from = table16(g, UPDATE_GATOR_STAGE_PALETTE_DATA, obj8(g, PALETTE_STEP));
                for (uint16_t i = 0u; i < 0x40u; i += 2u) {
                    set_ram16(g, WRAM_PALETTE + 160u + i,
                              mem16(g, WEAPON_GET_BRIGHTEN_PALETTE + (uint16_t)(from + i)));
                }
                add_ram8(g, WRAM_PALETTE_DIRTY, 1);
                add_obj8(g, PALETTE_STEP, 2);
            }
        }
    }
    narrow_index(g);
}
