#include "common.h"

ROUTINE(jelly_seeker_body_start) {
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(jelly_seeker_body_set_anim) {
    start_anim(g, obj8(g, OBJ_PARAM));
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(jelly_seeker_body_hide) {
    (void)g;
}

ROUTINE(jelly_seeker_body_flicker) {
    step_anim(g);
    if (ram8(g, WRAM_FRAME_COUNTER) & 1u) {
        jelly_seeker_body_hide(g);
        return;
    }
    draw_on_screen(g);
}

ROUTINE(jelly_seeker_body_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: jelly_seeker_body_set_anim(g); break;
    case 2u: jelly_seeker_body_flicker(g); break;
    case 4u: jelly_seeker_body_hide(g); break;
    default: break;
    }
}

ROUTINE(jelly_seeker_body_remove) {
    remove_object(g);
}

ROUTINE(update_jelly_seeker_body) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: jelly_seeker_body_start(g); break;
    case 2u: jelly_seeker_body_run(g); break;
    case 4u: jelly_seeker_body_remove(g); break;
    default: break;
    }
}
