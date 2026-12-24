#include "common.h"

#define EFFECT_LEFT OBJ_X_SPEED
#define EFFECT_OWNER OBJ_Y_SPEED

static void set_up(Game *g, uint32_t set, uint8_t keep) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + set));
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_SPRITE_SET_ATTR + set) & keep) + 2u));
}

static void rise(Game *g) {
    move_object(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_object(g);
    } else {
        step_and_draw(g);
    }
}

ROUTINE(ostrich_dust_start) {
    set_up(g, 77u, 0xFFu);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0080u);
    set_obj8(g, OBJ_SPRITE_SET, 0x49u);
    start_anim(g, 0x16u);
}

ROUTINE(ostrich_dust_rise) {
    rise(g);
}

ROUTINE(ostrich_dust) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: ostrich_dust_start(g); break;
    case 2u: ostrich_dust_rise(g); break;
    default: break;
    }
}

ROUTINE(ostrich_puff_start) {
    set_up(g, 79u, 0xCFu);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0040u);
    set_obj8(g, OBJ_GROUP, 0x4Fu);
    set_obj8(g, OBJ_SPRITE_SET, 0x4Bu);
    start_anim(g, 5u);
}

ROUTINE(ostrich_puff_rise) {
    rise(g);
}

ROUTINE(ostrich_puff) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: ostrich_puff_start(g); break;
    case 2u: ostrich_puff_rise(g); break;
    default: break;
    }
}

ROUTINE(ostrich_attached_effect_start) {
    set_up(g, 77u, 0xFFu);
    set_obj8(g, OBJ_GROUP, 0x4Du);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, EFFECT_LEFT, 0x60u);
    set_obj8(g, OBJ_SPRITE_SET, 0x49u);
    start_anim(g, 0x17u);
}

ROUTINE(ostrich_attached_effect_follow) {
    uint16_t owner = obj16(g, EFFECT_OWNER);
    set_obj16(g, OBJ_X, slot16(g, owner, 5u));
    set_obj16(g, OBJ_Y, slot16(g, owner, 8u));
    uint8_t alive = slot8(g, owner, 0x27u) & 0x7Fu;
    g->x = owner & 0xFFu;
    g->y &= 0xFFu;
    if (alive != 0u) {
        add_obj8(g, EFFECT_LEFT, -1);
        if (obj8(g, EFFECT_LEFT) != 0u) {
            step_and_draw(g);
            return;
        }
    }
    remove_object(g);
}

ROUTINE(ostrich_attached_effect) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: ostrich_attached_effect_start(g); break;
    case 2u: ostrich_attached_effect_follow(g); break;
    default: break;
    }
}

ROUTINE(update_ostrich_effect) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: ostrich_dust(g); break;
    case 2u: ostrich_puff(g); break;
    case 4u: ostrich_attached_effect(g); break;
    default: break;
    }
}
