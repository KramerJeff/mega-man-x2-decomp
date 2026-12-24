#include "game.h"

#define WRAM_PLAYER_ANIM_FLAGS 0x09F1u

ROUTINE(update_armour_overlay) {
    if (obj8(g, OBJ_STATE) == 0u) {
        set_obj8(g, OBJ_STATE, 1u);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_SPRITE_SET, (uint8_t)(obj8(g, OBJ_PARAM) + obj8(g, OBJ_GROUP)));
    }
    set_obj8(g, OBJ_VISIBLE, ram8(g, WRAM_PLAYER_VISIBLE));
    set_obj8(g, OBJ_FRAME, ram8(g, WRAM_PLAYER_FRAME));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_PLAYER_ATTR));
    set_obj8(g, OBJ_ANIM_FLAGS, ram8(g, WRAM_PLAYER_ANIM_FLAGS));
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
}
