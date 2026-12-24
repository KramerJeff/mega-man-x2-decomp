#include "common.h"

#define FRAME_OWNER OBJ_Y_ACCEL
#define FRAME_DOWN OBJ_SUB_STATE

static bool owner_holds_frame(Game *g, uint16_t owner) {
    return slot8(g, owner, 0u) != 0u && slot8(g, owner, 0x0Au) == 4u && (slot8(g, owner, 0x27u) & 0x7Fu) != 0u;
}

static void follow_owner(Game *g, uint16_t owner) {
    set_obj16(g, OBJ_X, slot16(g, owner, 5u));
    set_obj16(g, OBJ_Y, slot16(g, owner, 8u));
}

static uint16_t add_piece(Game *g, uint8_t side, int x_offset, uint32_t owner_field) {
    find_enemy_slot(g);
    uint16_t slot = g->x;
    count_slot(g, slot, 0x06u);
    set_slot8(g, slot, OBJ_PARAM, side);
    set_slot16(g, slot, OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 5u));
    set_slot16(g, slot, OBJ_X, (uint16_t)(obj16(g, OBJ_X) + x_offset));
    uint16_t owner = obj16(g, FRAME_OWNER);
    g->y = owner;
    set_slot16(g, owner, owner_field, slot);
    set_slot16(g, slot, 0x33u, owner);
    return slot;
}

ROUTINE(installer_frame_remove) {
    narrow_index(g);
    remove_object(g);
}

static void settle(Game *g) {
    narrow_index(g);
    set_obj8(g, OBJ_STATE, 4u);
    add_piece(g, 0u, -0x10, 0x39u);
    narrow_index(g);
    add_piece(g, 2u, 0x0E, 0x3Bu);
}

ROUTINE(installer_frame_follow) {
    uint16_t owner = obj16(g, FRAME_OWNER);
    g->x = owner;
    if (!owner_holds_frame(g, owner)) {
        installer_frame_remove(g);
        return;
    }
    follow_owner(g, owner);
    if (slot8(g, owner, 1u) == 6u) {
        settle(g);
        return;
    }
    narrow_index(g);
    step_anim(g);
}

ROUTINE(installer_frame_hold) {
    set_obj8(g, FRAME_DOWN, 1u);
    uint16_t owner = obj16(g, FRAME_OWNER);
    g->x = owner;
    if (!owner_holds_frame(g, owner)) {
        installer_frame_remove(g);
        return;
    }
    follow_owner(g, owner);
    step_anim(g);
}

ROUTINE(installer_frame_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 2u);
    start_anim(g, 3u);
    set_obj8(g, FRAME_DOWN, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    installer_frame_follow(g);
}

ROUTINE(effect_nothing) {
    (void)g;
}

ROUTINE(update_installer_frame) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: installer_frame_start(g); break;
    case 2u: installer_frame_follow(g); break;
    case 4u: installer_frame_hold(g); break;
    default: break;
    }
    if (ram8(g, WRAM_SCENE_VARS + 11u) == 2u) {
        installer_frame_remove(g);
    }
    if (obj8(g, OBJ_ACTIVE) == 0u) {
        return;
    }
    uint16_t owner = obj16(g, FRAME_OWNER);
    g->x = owner;
    set_obj8(g, OBJ_ATTR, slot8(g, owner, 0x11u));
    uint8_t phase = slot8(g, owner, 1u);
    narrow_index(g);
    if (phase == 4u || phase >= 8u) {
        draw_on_screen(g);
    }
}
