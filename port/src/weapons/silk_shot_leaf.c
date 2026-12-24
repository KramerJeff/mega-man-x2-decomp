#include "common.h"

#define OBJ_LIFE OBJ_GROUP

ROUTINE(update_silk_shot_leaf) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_LAYER, 4u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(0u - (random8(g) + 0x0100u)));
        set_obj8(g, OBJ_LIFE, 0x3Cu);
        set_obj8(g, OBJ_SPRITE_SET, 0x48u);
        start_anim(g, 0x11u);
    }
    add_obj8(g, OBJ_LIFE, -1);
    if (obj8(g, OBJ_LIFE) == 0u) {
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
        remove_object(g);
        return;
    }
    step_anim(g);
    move_object(g);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        draw_on_screen(g);
    }
}
