#include "common.h"

#define OBJ_RECORD_PLACE 0x3Du
#define RECORD_BANK 0x10000u
#define NO_RECORD 0xFFFFu

ROUTINE(update_shot_1d_trail) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_SPRITE_SET, 0x54u);
        g->x = obj8(g, OBJ_PARAM);
        start_anim(g, rom8(g, UPDATE_SHOT_1D_TRAIL_DATA_2 + g->x));
    }
    uint16_t owner = obj16(g, OBJ_SPAWN_FLAG);
    uint16_t place = (uint16_t)((ram16(g, owner + OBJ_RECORD_PLACE) + rom16(g, UPDATE_SHOT_1D_TRAIL_DATA + obj8(g, OBJ_PARAM) * 2u)) & 0x00FFu);
    uint32_t record = RECORD_BANK + obj16(g, OBJ_X_SPEED) + place;
    uint16_t across = ram16(g, record);
    g->x = owner;
    g->y = place;
    if (across == NO_RECORD) {
        remove_object(g);
        return;
    }
    set_obj16(g, OBJ_X, across);
    set_obj16(g, OBJ_Y, ram16(g, record + 2u));
    set_obj8(g, OBJ_LAYER, ram8(g, record + 4u));
    g->y = (uint16_t)((place + 4u) & 0xFFu);
    g->x &= 0xFFu;
    draw_on_screen(g);
}
