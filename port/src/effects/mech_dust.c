#include "common.h"

ROUTINE(update_mech_dust) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, OBJ_SPRITE_SET, 0x14u);
        g->x = obj8(g, OBJ_PARAM);
        start_anim(g, table8(g, UPDATE_MECH_DUST_DATA, g->x));
    }
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_object(g);
    } else {
        draw_on_screen(g);
    }
}
