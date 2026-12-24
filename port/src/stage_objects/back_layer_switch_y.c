#include "common.h"

ROUTINE(back_layer_switch_y_release) {
    if (start_back_fade(g)) {
        set_ram8(g, 0x1E98u, 1u);
    }
}

ROUTINE(back_layer_switch_y_idle) {
    (void)g;
}

ROUTINE(back_layer_switch_y_redraw_left) {
    redraw_back_from(g, 0x0100u);
}

ROUTINE(back_layer_switch_y_redraw_right) {
    redraw_back_second(g);
}

ROUTINE(back_layer_switch_y_show) {
    show_redrawn_back(g, 6u);
}

ROUTINE(back_layer_switch_y_lock) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: back_layer_switch_y_redraw_left(g); break;
    case 2u: back_layer_switch_y_redraw_right(g); break;
    case 4u: back_layer_switch_y_show(g); break;
    default: break;
    }
}

ROUTINE(back_layer_switch_y_find_zone) {
    find_back_zone(g, BACK_LAYER_SWITCH_Y_FIND_ZONE_DATA, 1u, ram16(g, WRAM_PLAYER_Y));
    change_back_zone(g);
}

ROUTINE(update_back_layer_switch_y) {
    if (!set_up_back_switch(g, 6u)) {
        return;
    }
    set_obj8(g, OBJ_X, obj8(g, OBJ_X_SUB));
    back_layer_switch_y_find_zone(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u:
    case 4u: back_layer_switch_y_release(g); break;
    case 2u: back_layer_switch_y_lock(g); break;
    case 6u: back_layer_switch_y_idle(g); break;
    default: break;
    }
}
