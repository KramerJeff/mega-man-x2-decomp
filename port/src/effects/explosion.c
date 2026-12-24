#include "common.h"

ROUTINE(update_explosion) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | 4u));
        set_obj8(g, OBJ_LAYER, 0u);
        start_anim(g, obj8(g, OBJ_PARAM));
        draw_on_screen(g);
        return;
    }
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        step_anim(g);
        if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
            draw_on_screen(g);
            return;
        }
    }
    remove_object(g);
}
