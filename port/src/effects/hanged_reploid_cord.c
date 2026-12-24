#include "common.h"

#define CORD_TOP OBJ_X_SPEED
#define CORD_TIME OBJ_X_ACCEL

ROUTINE(hanged_reploid_cord_start) {
    set_obj16(g, CORD_TOP, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    set_obj8(g, CORD_TIME, 8u);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Du);
    start_anim(g, 0x12u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(hanged_reploid_cord_scroll) {
    move_object_y(g);
    add_obj8(g, CORD_TIME, -1);
    if (obj8(g, CORD_TIME) == 0u) {
        set_obj8(g, CORD_TIME, 8u);
        set_obj16(g, OBJ_Y, obj16(g, CORD_TOP));
    }
    step_and_draw(g);
}

ROUTINE(update_hanged_reploid_cord) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: hanged_reploid_cord_start(g); break;
    case 2u: hanged_reploid_cord_scroll(g); break;
    default: break;
    }
}
