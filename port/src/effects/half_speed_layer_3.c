#include "common.h"

ROUTINE(update_half_speed_layer_3) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        list_same_effects(g);
        if ((uint8_t)g->y != 0u) {
            remove_and_respawn(g);
            return;
        }
        add_obj8(g, OBJ_STATE, 1);
    }
    g->x = ram8(g, WRAM_MESSAGE_STATE);
    if (!(g->x & 0x80u)) {
        set_ram16(g, WRAM_BG3_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) >> 1));
        set_ram16(g, WRAM_BG3_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) >> 1));
    }
}
