#include "common.h"

ROUTINE(cocoon_swing_link_start) {
    cocoon_link_init(g);
    start_anim(g, 0x0Au);
    set_obj8(g, OBJ_Y_ACCEL, 0xFFu);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    cocoon_link_follow(g);
    set_obj8(g, OBJ_STATE, 2u);
    draw_on_screen(g);
}

ROUTINE(cocoon_swing_link_run) {
    narrow_index(g);
    cocoon_link_follow(g);
    draw_on_screen(g);
}

ROUTINE(cocoon_link_remove) {
    remove_object(g);
}

ROUTINE(update_cocoon_swing_link) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cocoon_swing_link_start(g); break;
    case 2u: cocoon_swing_link_run(g); break;
    case 4u: cocoon_link_remove(g); break;
    default: break;
    }
}
