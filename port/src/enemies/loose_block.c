#include "helpers.h"

#define BLOCK_TIMER 0x33u
#define BLOCK_SIGNAL (WRAM_SCENE_VARS + 4u)
#define CHANGE_X 0x002Cu
#define CHANGE_Y 0x002Eu

static void carry_if_standing(Game *g) {
    if (obj8(g, OBJ_CONTACT) & 0x7Fu) {
        carry_player(g);
    }
}

ROUTINE(update_loose_block) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: loose_block_start(g); break;
    case 2u: loose_block_run(g); break;
    case 4u: loose_block_remove(g); break;
    default: break;
    }
}

ROUTINE(loose_block_start) {
    init_object(g);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x30u));
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)LOOSE_BLOCK_START_HITBOX);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    if (obj8(g, OBJ_PARAM) & 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(loose_block_run) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_player_out(g);
    touch_player(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: loose_block_wait(g); break;
    case 2u: loose_block_go(g); break;
    default: break;
    }
}

ROUTINE(loose_block_wait) {
    if (ram8(g, BLOCK_SIGNAL) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    carry_if_standing(g);
}

ROUTINE(loose_block_go) {
    uint16_t bottom = (obj8(g, OBJ_PARAM) & 0x80u) ? 0x0610u : 0x0210u;
    if (bottom < obj16(g, OBJ_Y)) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    switch (obj8(g, OBJ_STEP)) {
    case 0u: loose_block_loosen(g); break;
    case 2u: loose_block_shake(g); break;
    case 4u: loose_block_fall(g); break;
    default: break;
    }
    carry_if_standing(g);
    draw_on_screen(g);
}

ROUTINE(loose_block_loosen) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, BLOCK_TIMER, 0x1Eu);
    start_anim(g, 1u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(loose_block_shake) {
    step_anim(g);
    add_obj8(g, BLOCK_TIMER, -1);
    if (obj8(g, BLOCK_TIMER) != 0u) {
        return;
    }
    if (obj8(g, OBJ_PARAM) & 0x80u) {
        set_ram16(g, CHANGE_X, (uint16_t)(obj16(g, OBJ_X) - 8u));
        set_ram16(g, CHANGE_Y, (uint16_t)(obj16(g, OBJ_Y) - 7u));
        set_a8(g, 7u);
        change_blocks_at(g);
    } else {
        set_a8(g, (uint8_t)(obj8(g, OBJ_PARAM) + 3u));
        change_blocks(g);
    }
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(loose_block_fall) {
    step_anim(g);
    move_fall(g);
}

ROUTINE(loose_block_remove) {
    remove_object(g);
}

ROUTINE(loose_block_check_bottom) {
    (void)g;
}
