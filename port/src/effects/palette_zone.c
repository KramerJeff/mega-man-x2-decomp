#include "common.h"

ROUTINE(palette_zone_start) {
    for (uint16_t slot = 0x1818u; slot < 0x1D18u; slot = (uint16_t)(slot + 0x20u)) {
        if (ram16(g, slot + OBJ_ACTIVE) == 0u) {
            continue;
        }
        set_ram16(g, 0x0000u, g->dp);
        if (slot != g->dp && ram16(g, slot + OBJ_TYPE) == obj16(g, OBJ_TYPE)) {
            g->x = slot;
            remove_and_respawn(g);
            return;
        }
    }
    g->x = 0x18u;
    g->y &= 0xFFu;
    set_obj_bits(g, OBJ_ACTIVE, 0x80u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(check_player_in_palette_zone) {
    g->c = false;
    if (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) {
        uint16_t at = (uint16_t)(obj8(g, OBJ_PARAM) * 8u);
        uint16_t x = ram16(g, WRAM_PLAYER_X);
        uint16_t y = ram16(g, WRAM_PLAYER_Y);
        g->c = x >= table16(g, CHECK_PLAYER_IN_PALETTE_ZONE_DATA, at)
            && x < table16(g, CHECK_PLAYER_IN_PALETTE_ZONE_DATA_2, at)
            && y >= table16(g, CHECK_PLAYER_IN_PALETTE_ZONE_DATA_3, at)
            && y < table16(g, CHECK_PLAYER_IN_PALETTE_ZONE_DATA_4, at);
        g->x = at;
    }
    narrow_index(g);
}

ROUTINE(palette_zone_wait) {
    check_player_in_palette_zone(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        set_a8(g, obj8(g, OBJ_PARAM));
        set_palette_script(g);
    }
}

ROUTINE(palette_zone_run) {
    if (ram8(g, WRAM_STAGE) == 8u && ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        return;
    }
    check_player_in_palette_zone(g);
    if (g->c) {
        step_palette_script(g);
    }
}

ROUTINE(palette_zone_remove) {
    remove_and_respawn(g);
}

ROUTINE(update_palette_zone) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: palette_zone_start(g); break;
    case 2u: palette_zone_wait(g); break;
    case 4u: palette_zone_run(g); break;
    default: break;
    }
}
