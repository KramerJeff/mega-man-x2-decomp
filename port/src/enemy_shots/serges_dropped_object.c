#include "common.h"

ROUTINE(update_serges_dropped_object) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_power(g, 1u);
        set_obj16(g, OBJ_X_SPEED, 0xFE00u);
        set_obj16(g, OBJ_Y_SPEED, 0x0330u);
        set_obj16(g, OBJ_Y_ACCEL, 0x0010u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)UPDATE_SERGES_DROPPED_OBJECT_HITBOX);
        set_obj8(g, OBJ_SPRITE_SET, 0x7Cu);
        set_obj8(g, OBJ_VISIBLE, 0x7Cu);
        set_a8(g, 6u);
        serges_set_anim(g);
        return;
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_enemy(g);
        return;
    }
    move_brake_both(g);
    hurt_player_on_touch(g);
    g->c = (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
    if (g->c) {
        draw_on_screen(g);
    }
}

ROUTINE(serges_set_anim) {
    set_anim(g);
}

ROUTINE(serges_step_anim) {
    step_anim(g);
}

ROUTINE(serges_set_sub_state) {
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->a);
    set_obj8(g, OBJ_STEP, 0u);
}
