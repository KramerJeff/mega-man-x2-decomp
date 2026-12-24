#include "common.h"

#define NO_CHAIN 0xFFFFu

ROUTINE(update_strike_chain_link) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_TILE_BASE, 2u);
        set_obj8(g, OBJ_LAYER, 4u);
        set_obj8(g, OBJ_SPRITE_SET, 0x47u);
        g->x = obj8(g, OBJ_PARAM);
        start_anim(g, g->x >= 0x80u ? 0x0Au : 0x04u);
    }
    uint16_t height = ram16(g, WRAM_SHOT_BUFFERS);
    if (height == NO_CHAIN) {
        remove_object(g);
        return;
    }
    set_obj16(g, OBJ_Y, height);
    g->x = (uint16_t)((obj8(g, OBJ_PARAM) & 0x7Fu) * 2u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_SHOT_BUFFERS + 2u + g->x));
    g->x &= 0xFFu;
    step_anim(g);
    draw_on_screen(g);
}
