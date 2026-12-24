#include "common.h"

#define OBJ_RECORD_PLACE 0x3Du
#define RECORD_BANK 0x10000u
#define RECORD_END 0xFFFFu

ROUTINE(update_sonic_slicer_trail) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_TILE_BASE, 2u);
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, OBJ_SPRITE_SET, 0x41u);
        start_anim(g, (uint8_t)(obj8(g, OBJ_PARAM) + 2u));
    }
    uint16_t owner = obj16(g, OBJ_SPAWN_FLAG);
    uint16_t place = (uint16_t)((ram16(g, owner + OBJ_RECORD_PLACE) + rom16(g, UPDATE_SONIC_SLICER_TRAIL_DATA + obj8(g, OBJ_PARAM) * 2u)) & 0x007Fu);
    uint32_t record = RECORD_BANK + obj16(g, OBJ_X_SPEED) + place;
    uint16_t across = ram16(g, record);
    g->x = owner;
    g->y = place;
    if (across == RECORD_END) {
        remove_object(g);
        return;
    }
    set_obj16(g, OBJ_X, across);
    set_obj16(g, OBJ_Y, ram16(g, record + 2u));
    g->x &= 0xFFu;
    g->y = (uint16_t)((place + 2u) & 0xFFu);
    step_anim(g);
    draw_on_screen(g);
}
