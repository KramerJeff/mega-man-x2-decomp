#include "common.h"

#define LAVA_FLOOR 0x0680u

static uint16_t capped_speed(Game *g, uint32_t table) {
    uint16_t speed;
    random(g);
    g->x = g->a & 0x000Eu;
    speed = rom16(g, table + g->x);
    return ((uint16_t)(speed - 0x0100u) & 0x8000u) != 0u ? speed : 0x0100u;
}

ROUTINE(update_lava_drop) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: lava_drop_start(g); break;
    case 2u: lava_drop_run(g); break;
    case 4u:
    case 6u: lava_drop_draw_only(g); break;
    default: break;
    }
}

ROUTINE(lava_drop_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)LAVA_DROP_START_HITBOX);
    set_obj16(g, OBJ_X_SPEED, capped_speed(g, UPDATE_DEBRIS_X_SPEED));
    set_obj16(g, OBJ_Y_SPEED, capped_speed(g, UPDATE_DEBRIS_Y_SPEED));
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    set_obj8(g, OBJ_SPRITE_SET, 0x37u);
    random(g);
    start_anim(g, (uint8_t)((g->a & 1u) + 1u));
    draw_on_screen(g);
}

ROUTINE(lava_drop_run) {
    if (obj16(g, OBJ_Y) >= LAVA_FLOOR) {
        remove_enemy(g);
        return;
    }
    step_anim(g);
    move_brake_both(g);
    if (((uint16_t)(0xFE00u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
    }
    spawn_lava_drop_smoke(g);
    take_shot_hits(g);
    if (!g->z && ram8(g, WRAM_HIT_SHOT_TYPE) != 7u) {
        spawn_explosion(g);
        remove_enemy(g);
        return;
    }
    g->c = (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
    if (g->c) {
        draw_on_screen(g);
    }
}

ROUTINE(lava_drop_draw_only) {
    draw_on_screen(g);
}

ROUTINE(spawn_lava_drop_smoke) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x1Fu) != 0u) {
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        set_ram8(g, g->x + OBJ_ACTIVE, (uint8_t)(ram8(g, g->x + OBJ_ACTIVE) + 1u));
        set_ram8(g, g->x + OBJ_TYPE, 0x2Bu);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        random(g);
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)(((g->a & 0x03u) + 0x60u) | 0x80u));
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
