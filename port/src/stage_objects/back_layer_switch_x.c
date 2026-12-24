#include "common.h"

ROUTINE(back_layer_switch_x_release) {
    if (start_back_fade(g)) {
        set_ram8(g, WRAM_BACK_LAYER_BUSY, 0u);
        set_ram8(g, 0x1E98u, 1u);
    }
}

ROUTINE(back_layer_switch_x_idle) {
    (void)g;
}

ROUTINE(back_layer_switch_x_redraw_left) {
    redraw_back_from(g, 0x0100u);
}

ROUTINE(back_layer_switch_x_redraw_right) {
    redraw_back_second(g);
}

ROUTINE(back_layer_switch_x_show) {
    show_redrawn_back(g, 6u);
}

ROUTINE(back_layer_switch_x_lock) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: back_layer_switch_x_redraw_left(g); break;
    case 2u: back_layer_switch_x_redraw_right(g); break;
    case 4u: back_layer_switch_x_show(g); break;
    default: break;
    }
}

ROUTINE(back_layer_switch_x_find_zone) {
    find_back_zone(g, BACK_LAYER_SWITCH_X_FIND_ZONE_DATA, 2u, ram16(g, WRAM_PLAYER_X));
    change_back_zone(g);
}

ROUTINE(update_back_layer_switch_x) {
    if (!set_up_back_switch(g, 6u)) {
        return;
    }
    if (ram16(g, WRAM_PLAYER_Y) < 0x0480u) {
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_X, obj8(g, OBJ_X_SUB));
    back_layer_switch_x_find_zone(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u:
    case 4u: back_layer_switch_x_release(g); break;
    case 2u: back_layer_switch_x_lock(g); break;
    case 6u: back_layer_switch_x_idle(g); break;
    default: break;
    }
}
