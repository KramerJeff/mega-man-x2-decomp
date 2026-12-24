#include "common.h"

ROUTINE(update_puff) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj_bits(g, OBJ_ATTR, 0x34u);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_SPRITE_SET, 0x17u);
        start_anim(g, obj8(g, OBJ_PARAM));
    }
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_object(g);
    } else {
        draw_near_screen(g);
    }
}
