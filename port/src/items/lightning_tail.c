#include "common.h"

ROUTINE(update_lightning_tail) {
    if (ram8(g, WRAM_SCENE_VARS + 11u) != 0u) {
        remove_object(g);
        return;
    }
    switch (obj8(g, OBJ_STATE)) {
    case 0u: lightning_tail_start(g); break;
    case 2u: lightning_tail_fall(g); break;
    default: break;
    }
}

ROUTINE(lightning_tail_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 4u);
    start_anim(g, 0x0Bu);
    if (obj8(g, OBJ_PARAM) != 7u) {
        set_ram16(g, 0u, 0x0020u);
        set_a8(g, 0x20u);
        spawn_lightning_tail(g);
    }
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(lightning_tail_fall) {
    step_anim(g);
    move_fall(g);
    draw_on_screen(g);
}
