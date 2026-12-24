#include "common.h"

ROUTINE(update_attached_flash) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 37u));
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x71u);
        set_obj8(g, OBJ_SPRITE_SET, 0x1Eu);
        start_anim(g, obj8(g, OBJ_PARAM));
        return;
    }
    uint16_t owner = obj16(g, OBJ_SPAWN_FLAG);
    g->y &= 0xFFu;
    if (owner != 0u) {
        set_obj16(g, OBJ_X, slot16(g, owner, 5u));
        set_obj16(g, OBJ_Y, slot16(g, owner, 8u));
    }
    g->x = owner & 0xFFu;
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_object(g);
        return;
    }
    step_and_draw(g);
}
