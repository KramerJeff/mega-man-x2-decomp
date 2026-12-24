#include "game.h"

#define MUZZLE_INDEX 0x3Cu

static void move_to_muzzle(Game *g, bool follows_height) {
    uint8_t muzzle = obj8(g, MUZZLE_INDEX);
    uint16_t across = rom8(g, MUZZLE_X + muzzle);
    uint8_t down = rom8(g, MUZZLE_Y + muzzle);
    uint16_t down_wide = (uint16_t)(down | (down >= 0x80u ? 0xFF00u : 0u));
    set_ram16(g, 0u, across);
    set_ram16(g, 2u, down_wide);
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        across = (uint16_t)(0u - across);
    }
    g->a = (uint16_t)(across + ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_X, g->a);
    if (follows_height) {
        g->a = (uint16_t)(ram16(g, WRAM_PLAYER_Y) + down_wide);
        set_obj16(g, OBJ_Y, g->a);
    }
}

ROUTINE(move_shot_to_muzzle) {
    g->x = obj8(g, OBJ_TYPE);
    move_to_muzzle(g, g->x != 1u);
}

ROUTINE(move_shot_to_muzzle_long) {
    g->x = obj8(g, MUZZLE_INDEX);
    move_to_muzzle(g, true);
}

ROUTINE(init_buster_shot) {
    uint8_t layer;
    set_obj8(g, OBJ_STATE, 2u);
    layer = obj8(g, OBJ_TYPE) == 1u ? 6u : 4u;
    g->y = layer;
    g->x = ram8(g, WRAM_STAGE);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | layer));
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    move_shot_to_muzzle(g);
}
