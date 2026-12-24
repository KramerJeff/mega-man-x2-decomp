#include "common.h"

#define OBJ_TURN 0x37u
#define OBJ_DRIFT_X 0x38u
#define OBJ_DRIFT_Y 0x3Au

ROUTINE(swirling_shot_start) {
    init_buster_shot(g);
    set_obj8(g, OBJ_TURN, 0u);
    set_obj16(g, OBJ_DRIFT_X, 0x0600u);
    set_obj16(g, OBJ_DRIFT_Y, 0u);
    set_hitbox(g, SWIRLING_SHOT_START_HITBOX);
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x08u);
    start_anim(g, 0x05u);
}

ROUTINE(swirling_shot_remove) {
    add_obj8(g, OBJ_INVULNERABLE, 1);
    drop_shot(g);
}

ROUTINE(swirling_shot_fly) {
    uint8_t turn = obj8(g, OBJ_TURN);
    if (faces_right(g)) {
        turn = (uint8_t)(turn + 4u);
        if ((uint8_t)(turn - 0x1Du) < 0x80u) {
            turn = 0u;
        }
    } else {
        turn = (uint8_t)(turn - 4u);
        if (turn >= 0x80u) {
            turn = 0x1Cu;
        }
    }
    set_obj8(g, OBJ_TURN, turn);
    g->x = (uint8_t)(turn * 4u);
    set_obj16(g, OBJ_X_SPEED, (uint16_t)(rom16(g, SINE_TABLE + g->x) * 8u));
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)(rom16(g, COSINE_TABLE + g->x) * 8u));
    uint16_t drift = obj16(g, OBJ_DRIFT_X);
    if (!faces_right(g)) {
        drift = (uint16_t)(0u - drift);
    }
    add_obj16(g, OBJ_X_SPEED, drift);
    add_obj16(g, OBJ_Y_SPEED, obj16(g, OBJ_DRIFT_Y));
    move_object(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        swirling_shot_remove(g);
    } else {
        step_anim(g);
    }
}

ROUTINE(swirling_shot_pierce) {
    set_obj8(g, OBJ_STATE, 2u);
    step_anim(g);
}

ROUTINE(swirling_shot_deflected) {
    negate_obj16(g, OBJ_DRIFT_X);
    set_obj16(g, OBJ_DRIFT_Y, 0x0300u);
    draw_on_screen(g);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    swirling_shot_pierce(g);
}

ROUTINE(update_swirling_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: swirling_shot_start(g); break;
    case 2u: swirling_shot_fly(g); break;
    case 4u: swirling_shot_deflected(g); break;
    case 6u: swirling_shot_pierce(g); break;
    case 8u: swirling_shot_remove(g); break;
    default: break;
    }
}
