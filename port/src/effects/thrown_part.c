#include "common.h"

ROUTINE(thrown_part_fall) {
    move_fall(g);
    step_anim(g);
    check_far_off_screen(g);
    if (g->c) {
        remove_object(g);
    }
}

ROUTINE(thrown_part_start) {
    set_obj8(g, OBJ_Y_ACCEL, 0x30u);
    clear_obj_bits(g, OBJ_ATTR, 0x40u);
    set_obj_bits(g, OBJ_ATTR, random8(g) & 0x40u);
    random(g);
    set_obj16(g, OBJ_Y_SPEED, g->a & 0x03FFu);
    random(g);
    set_obj16(g, OBJ_X_SPEED, (uint16_t)((g->a & 0x01FFu) - 0x100u));
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_SPRITE_SET, obj8(g, OBJ_PARAM));
    start_anim(g, 0x12u);
    set_obj8(g, OBJ_STATE, 2u);
    thrown_part_fall(g);
}

ROUTINE(update_thrown_part) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: thrown_part_start(g); break;
    case 2u: thrown_part_fall(g); break;
    default: break;
    }
    if (obj8(g, OBJ_ACTIVE) != 0u) {
        draw_on_screen(g);
    }
}
