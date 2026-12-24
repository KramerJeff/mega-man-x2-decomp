#include "common.h"

static void follow_player(Game *g) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
}

ROUTINE(update_player_state_flash) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj_bits(g, OBJ_ACTIVE, 0x80u);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_LAYER, 2u);
        set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x70u) | 2u));
        follow_player(g);
        set_obj8(g, OBJ_SPRITE_SET, 0x60u);
        g->x = obj8(g, OBJ_PARAM);
        start_anim(g, table8(g, UPDATE_PLAYER_STATE_FLASH_DATA, g->x));
        return;
    }
    g->x = obj8(g, OBJ_PARAM);
    if (g->x == 0u) {
        follow_player(g);
    }
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != table8(g, UPDATE_PLAYER_STATE_FLASH_DATA_2, g->x)
        || (obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        remove_object(g);
        return;
    }
    draw_on_screen(g);
    step_anim(g);
}
