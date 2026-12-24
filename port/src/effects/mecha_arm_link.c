#include "common.h"

#define LINK_ANGLE OBJ_Y_ACCEL
#define LINK_TIME OBJ_X_ACCEL
#define LINK_NUMBER OBJ_Y_SPEED
#define LINK_ENDING (OBJ_Y_SPEED + 1u)
#define LINK_ARM OBJ_X_SPEED

static uint16_t signed_table8(Game *g, uint32_t table, uint16_t at) {
    return (uint16_t)(int8_t)table8(g, table, at);
}

ROUTINE(mecha_arm_link_place) {
    uint16_t arm = obj16(g, LINK_ARM);
    uint8_t at = (uint8_t)((obj8(g, LINK_ANGLE) * 2u) & 0x7Eu);
    g->y = at;
    uint32_t x = (uint32_t)signed_table8(g, MECHA_ARM_LINK_PLACE_DATA, at) + slot16(g, arm, 5u);
    set_obj16(g, OBJ_X, (uint16_t)x);
    uint32_t y = (uint32_t)signed_table8(g, MECHA_ARM_LINK_PLACE_DATA_2, at) + slot16(g, arm, 8u);
    set_obj16(g, OBJ_Y, (uint16_t)y);
    g->x = arm & 0xFFu;
}

ROUTINE(mecha_arm_link_run) {
    if (ram8(g, WRAM_BOSS_VARS + 25u) != 0u) {
        draw_on_screen(g);
        return;
    }
    if (obj8(g, LINK_ENDING) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, (obj8(g, LINK_ENDING) & 0x80u) ? 4u : 0u);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    add_obj8(g, LINK_TIME, -1);
    if (obj8(g, LINK_TIME) == 0u) {
        set_obj8(g, LINK_TIME, 3u);
        g->x = obj8(g, LINK_NUMBER);
        uint8_t angle = obj8(g, LINK_ANGLE);
        uint8_t target = ram8(g, WRAM_BOSS_VARS + 1u + g->x);
        if (angle != target) {
            angle = (uint8_t)(((uint8_t)(angle - target) & 0x80u) ? angle + 1u : angle - 1u);
        }
        set_obj8(g, LINK_ANGLE, angle);
    }
    mecha_arm_link_place(g);
    start_anim(g, (uint8_t)(((obj8(g, LINK_ANGLE) >> 2) & 0x0Fu) + 3u));
    draw_on_screen(g);
}

ROUTINE(mecha_arm_link_remove) {
    g->x = obj16(g, LINK_ARM);
    set_slot8(g, g->x, 0x1Du, obj8(g, LINK_ENDING));
    remove_object(g);
}

ROUTINE(mecha_arm_link_wait) {
    add_obj8(g, LINK_TIME, -1);
    if (obj8(g, LINK_TIME) == 0u) {
        mecha_arm_link_remove(g);
    }
}

ROUTINE(mecha_arm_link_explode) {
    spawn_explosion(g);
    play_sound_here(g, 0x23u);
    set_obj8(g, LINK_TIME, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    mecha_arm_link_wait(g);
}

ROUTINE(mecha_arm_link_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, LINK_ANGLE, 0x20u);
    set_obj8(g, OBJ_SPRITE_SET, 3u);
    set_obj8(g, LINK_TIME, (uint8_t)(obj8(g, OBJ_PARAM) + 3u));
    set_obj8(g, LINK_ENDING, 0u);
    start_anim(g, 5u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(mecha_arm_link_destroyed) {
    narrow_index(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: mecha_arm_link_explode(g); break;
    case 2u: mecha_arm_link_wait(g); break;
    case 4u: mecha_arm_link_remove(g); break;
    default: break;
    }
}

ROUTINE(update_mecha_arm_link) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: mecha_arm_link_start(g); break;
    case 2u: mecha_arm_link_run(g); break;
    case 4u: mecha_arm_link_destroyed(g); break;
    default: break;
    }
}
