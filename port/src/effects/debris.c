#include "common.h"

#define DEBRIS_KIND OBJ_VISIBLE
#define DEBRIS_AGE OBJ_GROUP
#define DEBRIS_FLOOR OBJ_SPAWN_FLAG
#define VISIBLE_DEBRIS_TYPE 0x37u
#define BUSTER_DEBRIS_TYPE 0x08u
#define FIRST_EFFECT 0x1818u

static uint8_t kind8(Game *g, uint16_t at) {
    return mem8(g, 0x060000u + obj16(g, DEBRIS_KIND) + at);
}

static void start(Game *g) {
    add_obj8(g, OBJ_STATE, 1);
    uint32_t table = obj8(g, OBJ_TYPE) == VISIBLE_DEBRIS_TYPE ? UPDATE_DEBRIS_VISIBLE : DEBRIS_KINDS;
    set_obj16(g, DEBRIS_KIND, (uint16_t)table);
    uint16_t at = (uint16_t)((obj8(g, OBJ_PARAM) & 0x7Fu) * 4u);
    uint16_t set = kind8(g, at);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + set));
    if (!(obj8(g, OBJ_ATTR) & 0x0Eu)) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x70u);
        set_obj_bits(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + set) & 0x0Fu);
    }
    set_obj8(g, OBJ_LAYER, kind8(g, (uint16_t)(at + 3u)));
    set_obj8(g, OBJ_SPRITE_SET, kind8(g, (uint16_t)(at + 1u)));
    set_obj8(g, DEBRIS_AGE, 0u);
    g->x = set;
    if (obj8(g, OBJ_PARAM) & 0x80u) {
        set_obj16(g, OBJ_Y_ACCEL, 0x30u);
        random(g);
        g->x = g->a & 0x0Eu;
        set_obj16(g, OBJ_X_SPEED, table16(g, UPDATE_DEBRIS_X_SPEED, g->x));
        random(g);
        g->x = g->a & 0x0Eu;
        set_obj16(g, OBJ_Y_SPEED, table16(g, UPDATE_DEBRIS_Y_SPEED, g->x));
    }
    set_obj8(g, OBJ_PARAM, (uint8_t)((g->dp - FIRST_EFFECT) & 0x20u));
    g->y = (uint16_t)(at + 2u);
    start_anim(g, kind8(g, g->y));
}

static void fly(Game *g) {
    uint16_t floor = obj16(g, DEBRIS_FLOOR);
    if (floor != 0u && floor < obj16(g, OBJ_Y)) {
        set_obj16(g, OBJ_Y, floor);
        set_obj16(g, DEBRIS_FLOOR, 0u);
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)((uint16_t)(0u - obj16(g, OBJ_Y_SPEED)) >> 1));
    }
    add_obj8(g, DEBRIS_AGE, 1);
    check_far_off_screen(g);
    if (g->c) {
        if (obj8(g, OBJ_TYPE) == BUSTER_DEBRIS_TYPE) {
            add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
        }
        remove_object(g);
        return;
    }
    move_brake_both(g);
    step_anim(g);
    bool odd = obj8(g, DEBRIS_AGE) & 1u;
    g->x = obj8(g, OBJ_PARAM);
    if (odd == (g->x == 0u)) {
        draw_on_screen(g);
    }
}

ROUTINE(update_debris) {
    if (obj8(g, OBJ_STATE) == 0u) {
        start(g);
    } else {
        fly(g);
    }
}
