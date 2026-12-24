#include "common.h"

#define LINK_SWING_STEP OBJ_Y_ACCEL
#define LINK_SWING (WRAM_SCENE_VARS + 1u)

static uint32_t offset_part(Game *g, uint16_t part, uint32_t field, uint32_t shift, uint32_t fraction) {
    uint32_t sum = (uint32_t)slot16(g, part, field) + ram16(g, shift);
    set_obj16(g, fraction, (uint16_t)sum);
    uint8_t extend = (ram8(g, shift + 1u) & 0x80u) ? 0xFFu : 0u;
    return extend + slot8(g, part, field + 2u) + (sum >> 16);
}

ROUTINE(cocoon_link_init) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 74u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 74u));
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_SPRITE_SET, 0x4Fu);
}

ROUTINE(cocoon_link_follow) {
    narrow_index(g);
    uint8_t swing = (uint8_t)(ram8(g, LINK_SWING) >> 4);
    if (swing != obj8(g, LINK_SWING_STEP)) {
        set_obj8(g, LINK_SWING_STEP, swing);
        g->x = (uint8_t)(swing * 2u);
        clear_obj_bits(g, OBJ_ATTR, 0xC0u);
        set_obj_bits(g, OBJ_ATTR, mem8(g, 0x060000u | ((COCOON_LINK_FOLLOW_DATA_2 + g->x) & 0xFFFFu)));
        start_anim(g, mem8(g, 0x060000u | ((COCOON_LINK_FOLLOW_DATA + g->x) & 0xFFFFu)));
    }
    uint16_t number = obj8(g, OBJ_PARAM);
    if (number != 0u) {
        uint16_t part = ram16(g, WRAM_PART_LIST + (uint16_t)(number - 2u));
        set_obj8(g, OBJ_X + 1u, (uint8_t)offset_part(g, part, 4u, WRAM_SCENE_VARS + 4u, OBJ_X_SUB));
        set_obj8(g, OBJ_Y + 1u, (uint8_t)offset_part(g, part, 7u, WRAM_SCENE_VARS + 6u, OBJ_Y_SUB));
        g->x = part;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(cocoon_climb_link_still) {
    (void)g;
}

ROUTINE(cocoon_climb_link_flicker) {
    clear_obj_bits(g, OBJ_ATTR, 0x40u);
    if (ram8(g, WRAM_FRAME_COUNTER) & 2u) {
        set_obj_bits(g, OBJ_ATTR, 0x40u);
    }
    if (ram8(g, WRAM_SCENE_VARS + 8u) != 0u) {
        clear_obj_bits(g, OBJ_ATTR, 0x40u);
        start_anim(g, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(cocoon_climb_link_start) {
    cocoon_link_init(g);
    start_anim(g, 9u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    draw_on_screen(g);
}

ROUTINE(cocoon_climb_link_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: cocoon_climb_link_flicker(g); break;
    case 2u: cocoon_climb_link_still(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(update_cocoon_climb_link) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cocoon_climb_link_start(g); break;
    case 2u: cocoon_climb_link_run(g); break;
    default: break;
    }
}
