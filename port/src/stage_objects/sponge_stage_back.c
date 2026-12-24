#include "common.h"

ROUTINE(sponge_back_show_normal) {
    if (start_back_fade(g)) {
        add_ram8(g, 0x1E98u, 1);
    }
}

ROUTINE(sponge_back_nothing) {
    (void)g;
}

ROUTINE(sponge_back_load_first) {
    redraw_back_from(g, 0x0500u);
}

ROUTINE(sponge_back_load_second) {
    redraw_back_second(g);
}

ROUTINE(sponge_back_load_done) {
    show_redrawn_back(g, 6u);
}

ROUTINE(sponge_back_load_picture) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sponge_back_load_first(g); break;
    case 2u: sponge_back_load_second(g); break;
    case 4u: sponge_back_load_done(g); break;
    default: break;
    }
}

ROUTINE(sponge_back_find_section) {
    find_back_zone(g, SPONGE_BACK_FIND_SECTION_DATA, 2u, ram16(g, WRAM_PLAYER_X));
    set_obj8(g, OBJ_X_SUB, (uint8_t)g->x);
    if (g->x == obj8(g, OBJ_X) || (g->x != 0u && ram16(g, WRAM_PLAYER_Y) >= 0x0400u)) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->x);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(update_sponge_stage_back) {
    if (!set_up_back_switch(g, 6u)) {
        return;
    }
    if (ram16(g, WRAM_PLAYER_Y) < 0x0400u && ram16(g, WRAM_PLAYER_X) >= 0x0BC0u) {
        remove_object(g);
        return;
    }
    if (ram16(g, WRAM_PLAYER_X) < 0x06C0u) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_X, obj8(g, OBJ_X_SUB));
    sponge_back_find_section(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u:
    case 4u: sponge_back_show_normal(g); break;
    case 2u: sponge_back_load_picture(g); break;
    case 6u: sponge_back_nothing(g); break;
    default: break;
    }
}
