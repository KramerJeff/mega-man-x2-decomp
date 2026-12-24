#include "common.h"

ROUTINE(cannon_smoke_start) {
    set_obj8(g, OBJ_SPRITE_SET, 0x0Bu);
    start_anim(g, 3u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(cannon_smoke_run) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    step_and_draw(g);
}

ROUTINE(cannon_smoke_remove) {
    remove_object(g);
}

ROUTINE(update_cannon_smoke) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cannon_smoke_start(g); break;
    case 2u: cannon_smoke_run(g); break;
    case 4u: cannon_smoke_remove(g); break;
    default: break;
    }
}
