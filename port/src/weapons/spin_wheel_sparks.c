#include "common.h"

ROUTINE(update_spin_wheel_sparks) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, OBJ_SPRITE_SET, 0x46u);
        start_anim(g, 0x05u);
        return;
    }
    uint8_t change = obj8(g, OBJ_PARAM);
    if (change != 0u) {
        start_anim(g, change & 0x7Fu);
        set_obj8(g, OBJ_PARAM, 0u);
    } else {
        step_anim(g);
    }
    if (obj8(g, OBJ_STEP) != 0u) {
        draw_on_screen(g);
    }
}
