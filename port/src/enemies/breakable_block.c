#include "helpers.h"

ROUTINE(update_breakable_block) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_HEALTH, 2u);
        set_obj8(g, OBJ_VISIBLE, 2u);
        set_obj8(g, OBJ_WEAKNESS, 0x19u);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)UPDATE_BREAKABLE_BLOCK_HITBOX);
    }
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    take_shot_hits(g);
    if (g->z) {
        return;
    }
    if (!g->n) {
        play_sound_here(g, 0x20u);
        return;
    }
    spawn_breakable_block_pieces(g);
    set_ram16(g, 0x0000u, obj16(g, OBJ_X));
    set_ram16(g, 0x0002u, obj16(g, OBJ_Y));
    next_block_long(g);
    redraw_front_block_long(g);
    remove_object(g);
}

ROUTINE(spawn_breakable_block_pieces) {
    uint16_t piece;
    uint8_t variant;
    for (g->y = 3u; !(g->y & 0x8000u); g->y--) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        piece = g->x;
        add_ram8(g, piece + OBJ_ACTIVE, 1);
        set_ram8(g, piece + OBJ_TYPE, 0x37u);
        set_ram8(g, piece + OBJ_ATTR, 0x30u);
        set_ram8(g, 0x0000u, random8(g) & 1u);
        variant = (uint8_t)((random8(g) & 1u) + ram8(g, 0x0000u));
        set_ram8(g, piece + OBJ_PARAM, (uint8_t)((uint8_t)(variant + obj8(g, OBJ_PARAM)) | 0x80u));
        g->x = piece;
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
