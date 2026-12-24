#include "common.h"

#define MARKER_TURN WRAM_SCENE_VARS

ROUTINE(check_rematch_won) {
    g->x = table8(g, CHECK_REMATCH_WON_DATA, (uint8_t)(obj8(g, OBJ_SUB_STATE) - 1u));
    set_a8(g, 0xFFu);
    g->v = (ram8(g, WRAM_WEAPON_ENERGY + g->x) & 0x40u) != 0u;
}

ROUTINE(rematch_marker_start) {
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_ATTR, 0x38u);
    set_obj8(g, OBJ_SPRITE_SET, 0x56u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 4u);
    set_obj16(g, OBJ_X, table16(g, REMATCH_MARKER_START_X, g->x));
    set_obj16(g, OBJ_Y, table16(g, REMATCH_MARKER_START_Y, g->x));
    set_ram8(g, MARKER_TURN, 0u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(rematch_marker_run) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        uint8_t turn = (uint8_t)(ram8(g, MARKER_TURN) + 1u);
        set_ram8(g, MARKER_TURN, turn < 3u ? turn : 0u);
    }
    g->x = obj8(g, OBJ_PARAM);
    bool chosen = ram8(g, WRAM_CAMERA_WINDOW_TOP + 1u) == table8(g, REMATCH_MARKER_RUN_DATA, g->x)
        && ram8(g, WRAM_SCENE_VARS + 5u) != 0u;
    check_rematch_won(g);
    if (!g->v && (chosen || ram8(g, MARKER_TURN) != 0u)) {
        return;
    }
    step_and_draw(g);
}

ROUTINE(update_rematch_marker) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: rematch_marker_start(g); break;
    case 2u: rematch_marker_run(g); break;
    default: break;
    }
}
