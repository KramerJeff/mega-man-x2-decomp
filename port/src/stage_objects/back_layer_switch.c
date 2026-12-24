#include "common.h"

#define SWITCH_ZONE OBJ_X_SUB

ROUTINE(back_layer_switch_front) {
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
    set_ram8(g, 0x1EAAu, 0u);
    add_ram8(g, 0x1E98u, 1);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(back_layer_switch_nothing) {
    (void)g;
}

ROUTINE(back_layer_switch_load_first) {
    redraw_back_from(g, 0x0400u);
}

ROUTINE(back_layer_switch_load_second) {
    redraw_back_second(g);
}

ROUTINE(back_layer_switch_load_end) {
    show_redrawn_back(g, 4u);
}

ROUTINE(back_layer_switch_load) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: back_layer_switch_load_first(g); break;
    case 2u: back_layer_switch_load_second(g); break;
    case 4u: back_layer_switch_load_end(g); break;
    default: break;
    }
}

ROUTINE(back_layer_switch_check_player) {
    g->x = 0u;
    if (ram16(g, WRAM_PLAYER_Y) >= table16(g, BACK_LAYER_SWITCH_CHECK_PLAYER_DATA, 0u)) {
        g->x = 2u;
    }
    change_back_zone(g);
}

ROUTINE(update_back_layer_switch) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, SWITCH_ZONE, 4u);
    }
    uint16_t x = ram16(g, WRAM_PLAYER_X);
    if (x >= 0x0C20u) {
        remove_object(g);
        return;
    }
    if (x < 0x0B00u) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_X, obj8(g, SWITCH_ZONE));
    back_layer_switch_check_player(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: back_layer_switch_front(g); break;
    case 2u: back_layer_switch_load(g); break;
    case 4u: back_layer_switch_nothing(g); break;
    default: break;
    }
}
