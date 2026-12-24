#include "common.h"

#define FACING_RIGHT 0x40u

ROUTINE(rushing_puff_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x17u);
    start_anim(g, 0u);
    set_obj_bits(g, OBJ_ATTR, 0x34u);
    bool right = (obj8(g, OBJ_ATTR) & FACING_RIGHT) != 0u;
    set_obj16(g, OBJ_X_SPEED, right ? 0x0400u : 0xFC00u);
    random(g);
    uint16_t ahead = g->a & 0xFFu;
    set_obj16(g, OBJ_X, (uint16_t)(right ? obj16(g, OBJ_X) + ahead : obj16(g, OBJ_X) - ahead));
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0x20u);
    set_obj8(g, OBJ_Y_ACCEL, 0x10u);
    draw_on_screen(g);
}

ROUTINE(rushing_puff_run) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_object(g);
        return;
    }
    if (obj8(g, OBJ_ATTR) & FACING_RIGHT) {
        move_speed_y_brake_x(g);
    } else {
        move_speed_both(g);
    }
    draw_on_screen(g);
}

ROUTINE(update_rushing_puff) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: rushing_puff_start(g); break;
    case 2u: rushing_puff_run(g); break;
    default: break;
    }
}
