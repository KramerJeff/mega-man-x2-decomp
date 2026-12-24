#include "common.h"

#define GLOW_OWNER OBJ_Y_ACCEL

ROUTINE(installer_glow_remove) {
    narrow_index(g);
    remove_object(g);
}

ROUTINE(installer_glow_follow) {
    uint16_t owner = obj16(g, GLOW_OWNER);
    g->x = owner;
    if (slot8(g, owner, 0u) == 0u || slot8(g, owner, 0x0Au) != 4u || (slot8(g, owner, 0x27u) & 0x7Fu) == 0u) {
        installer_glow_remove(g);
        return;
    }
    set_obj16(g, OBJ_X, slot16(g, owner, 5u));
    set_obj16(g, OBJ_Y, slot16(g, owner, 8u));
    narrow_index(g);
    step_anim(g);
}

ROUTINE(installer_glow_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 2u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    installer_glow_follow(g);
}

ROUTINE(update_installer_glow) {
    if (ram8(g, WRAM_SCENE_VARS + 11u) == 2u) {
        installer_glow_remove(g);
    }
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: installer_glow_start(g); break;
    case 2u: installer_glow_follow(g); break;
    default: break;
    }
    g->x = obj16(g, GLOW_OWNER);
    set_obj8(g, OBJ_ATTR, slot8(g, g->x, 0x11u));
    narrow_index(g);
    if (obj8(g, OBJ_ACTIVE) != 0u) {
        draw_on_screen(g);
    }
}
