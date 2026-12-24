#include "common.h"

#define THREAD_PARTS (WRAM_SCENE_VARS + 3u)

ROUTINE(update_cocoon_thread_head) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: cocoon_thread_head_start(g); break;
    case 2u: cocoon_thread_head_run(g); break;
    default: break;
    }
}

ROUTINE(cocoon_thread_head_start) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 74u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 74u) | 0x40u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 0x4Fu);
    start_anim(g, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)COCOON_THREAD_HEAD_START_HITBOX);
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_ram8(g, THREAD_PARTS, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 8u, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0x40u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(cocoon_thread_head_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: cocoon_thread_head_rise(g); break;
    case 2u: cocoon_thread_head_end(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(cocoon_thread_head_rise) {
    move_object_y(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u) != 0u) {
        set_ram8(g, WRAM_SCENE_VARS + 2u, 0xFFu);
        set_obj8(g, OBJ_X_SPEED, 0x0Au);
        set_ram8(g, WRAM_SCENE_VARS + 8u, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    uint8_t count = obj8(g, OBJ_X_SPEED);
    set_obj8(g, OBJ_X_SPEED, (uint8_t)(count + 1u));
    if ((count & 1u) != 0u) {
        return;
    }
    find_effect_slot(g);
    if (!g->z) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
        add_obj8(g, OBJ_X_SPEED, -2);
        return;
    }
    uint16_t slot = g->x;
    set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
    set_slot8(g, slot, OBJ_TYPE, 0x2Eu);
    set_slot8(g, slot, OBJ_PARAM, (uint8_t)(obj8(g, OBJ_X_SPEED) >> 1));
    set_slot8(g, slot, OBJ_STATE, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    set_slot16(g, slot, OBJ_X, obj16(g, OBJ_X));
    set_slot16(g, slot, OBJ_Y, obj16(g, OBJ_Y));
    set_slot16(g, slot, OBJ_SUB_STATE, 0u);
    set_ram16(g, WRAM_PART_LIST + (uint16_t)(ram8(g, THREAD_PARTS) * 2u), slot);
    add_ram8(g, THREAD_PARTS, 1);
}

ROUTINE(cocoon_thread_head_end) {
    add_obj8(g, OBJ_X_SPEED, -1);
    if (obj8(g, OBJ_X_SPEED) != 0u) {
        return;
    }
    set_ram8(g, WRAM_SCENE_VARS + 8u, 0u);
    remove_object(g);
}
