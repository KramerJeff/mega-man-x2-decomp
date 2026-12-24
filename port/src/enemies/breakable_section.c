#include "helpers.h"

#define WIDE_SECTION 0x1Eu

ROUTINE(update_breakable_section) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_HEALTH, 2u);
        set_obj8(g, OBJ_VISIBLE, 2u);
        set_obj8(g, OBJ_WEAKNESS, 0x19u);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)UPDATE_BREAKABLE_SECTION_HITBOX);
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
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X));
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y));
    g->x = obj8(g, OBJ_PARAM);
    set_a8(g, g->x == WIDE_SECTION ? 0x0Bu : 0x09u);
    change_blocks_at(g);
    remove_object(g);
}
