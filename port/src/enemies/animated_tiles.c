#include "helpers.h"

ROUTINE(update_animated_tiles) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: animated_tiles_start(g); break;
    case 2u: animated_tiles_run(g); break;
    case 4u: animated_tiles_remove(g); break;
    default: break;
    }
}

ROUTINE(animated_tiles_start) {
    uint16_t other;
    uint8_t param;
    for (other = 0x0D18u; other < 0x10D8u; other = (uint16_t)(other + 0x40u)) {
        if (ram16(g, other + OBJ_ACTIVE) != 0u && other != g->dp && ram16(g, other + OBJ_TYPE) == obj16(g, OBJ_TYPE)) {
            g->x = other;
            remove_and_respawn(g);
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    param = obj8(g, OBJ_PARAM);
    set_obj16(g, OBJ_TILE_SET, rom16(g, ANIMATED_TILES_START_TILE_SET + (uint8_t)(param * 2u)));
    g->x = param;
    set_obj8(g, OBJ_TILE_BASE, rom8(g, ANIMATED_TILES_START_TILE_BASE + param));
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, ANIMATED_TILES_START_SPRITE_SET + param));
    start_anim(g, rom8(g, ANIMATED_TILES_START_DATA + param));
}

ROUTINE(animated_tiles_run) {
    uint16_t camera = ram16(g, WRAM_CAMERA_X);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 4u);
    if (camera >= rom16(g, ANIMATED_TILES_RUN_DATA + g->x) && camera < rom16(g, ANIMATED_TILES_RUN_DATA_2 + g->x)) {
        step_anim(g);
        load_frame_tiles(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(animated_tiles_remove) {
    remove_and_respawn(g);
}
