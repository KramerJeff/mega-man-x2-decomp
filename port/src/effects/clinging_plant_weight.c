#include "common.h"

ROUTINE(update_clinging_plant_weight) {
    if (obj8(g, OBJ_STATE) == 0u) {
        set_ram8(g, WRAM_SCENE_VARS + 13u, 0u);
        add_obj8(g, OBJ_STATE, 1);
        return;
    }
    if (ram16(g, WRAM_PLAYER_X) >= 0x1780u) {
        remove_object(g);
        return;
    }
    if (ram8(g, WRAM_SCENE_VARS + 13u) != 0u) {
        set_ram8(g, WRAM_PLAYER_Y_ACCEL, 0x80u);
    }
}
