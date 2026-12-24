#include "common.h"

#define ARMS_BODY OBJ_X_SPEED
#define BODY_HOLDING 0x0Au

ROUTINE(claw_flyer_arms_follow) {
    uint16_t body = obj16(g, ARMS_BODY);
    g->x = body;
    if (slot8(g, body, 0x0Au) == BODY_HOLDING) {
        set_obj16(g, OBJ_X, slot16(g, body, 5u));
        set_obj16(g, OBJ_Y, slot16(g, body, 8u));
        return;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(claw_flyer_arms_fall) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x10u);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    move_speed_y_brake_x(g);
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(claw_flyer_arms_start) {
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 6u);
    start_anim(g, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    draw_on_screen(g);
}

ROUTINE(claw_flyer_arms_run) {
    narrow_index(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: claw_flyer_arms_follow(g); break;
    case 2u: claw_flyer_arms_fall(g); break;
    default: break;
    }
    step_and_draw(g);
}

ROUTINE(claw_flyer_arms_remove) {
    remove_object(g);
}

ROUTINE(update_claw_flyer_arms) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: claw_flyer_arms_start(g); break;
    case 2u: claw_flyer_arms_run(g); break;
    case 4u: claw_flyer_arms_remove(g); break;
    default: break;
    }
}
