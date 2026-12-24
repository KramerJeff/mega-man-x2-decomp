#include "common.h"

#define BACK_LAYER_HOLDS 0x1E98u

ROUTINE(update_shaking_back_layer) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: shaking_back_layer_start(g); break;
    case 2u: shaking_back_layer_run(g); break;
    case 4u: shaking_back_layer_remove(g); break;
    default: break;
    }
}

ROUTINE(shaking_back_layer_start) {
    list_same_items(g);
    if ((uint8_t)g->y != 0u) {
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    back_layer_hold(g);
    add_ram8(g, BACK_LAYER_HOLDS, 1);
    set_obj16(g, OBJ_X, ram16(g, WRAM_BACK_LAYER_X));
    set_obj16(g, OBJ_X_SPEED, 0x0100u);
}

ROUTINE(shaking_back_layer_run) {
    set_ram16(g, WRAM_BACK_LAYER_LAST_X, ram16(g, WRAM_BACK_LAYER_X));
    set_ram16(g, WRAM_BACK_LAYER_LAST_Y, ram16(g, WRAM_BACK_LAYER_Y));
    move_object_x(g);
    set_ram16(g, WRAM_BACK_LAYER_X, obj16(g, OBJ_X) & 0x1FFFu);
    set_ram16(g, WRAM_BACK_LAYER_Y, ram16(g, WRAM_CAMERA_Y) >> 1);
    if (ram16(g, WRAM_PLAYER_X) < 0x0F00u && (ram8(g, WRAM_FRAME_COUNTER) & 0x3Fu) == 0u) {
        set_a8(g, (uint8_t)((random8(g) & 0x1Fu) + 0x20u));
        g->x = 2u;
        g->y = 1u;
        start_shake_x_with(g);
    }
}

ROUTINE(shaking_back_layer_remove) {
    remove_object(g);
}
