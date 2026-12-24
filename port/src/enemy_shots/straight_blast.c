#include "common.h"

#define BLAST_LIFE 0x37u

ROUTINE(update_straight_blast) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: straight_blast_start(g); break;
    case 2u: straight_blast_fly(g); break;
    default: break;
    }
}

ROUTINE(straight_blast_start) {
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_SPRITE_SET, 0x15u);
    g->x = obj8(g, OBJ_PARAM);
    set_obj8(g, OBJ_DAMAGE, rom8(g, STRAIGHT_BLAST_START_DAMAGE + g->x));
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    start_anim(g, rom8(g, STRAIGHT_BLAST_START_DATA + g->x));
    g->x = obj8(g, OBJ_PARAM);
    set_obj16(g, OBJ_HITBOX, rom16(g, STRAIGHT_BLAST_START_HITBOX + g->x));
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, BLAST_LIFE, 0x60u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(straight_blast_fly) {
    if (!far_off_screen(g)) {
        move_object_x(g);
        hurt_player_on_touch(g);
        step_anim(g);
        add_obj8(g, BLAST_LIFE, -1);
        if (obj8(g, BLAST_LIFE) != 0u) {
            if (obj8(g, BLAST_LIFE) >= 0x10u || (ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
                draw_on_screen(g);
            }
            return;
        }
    }
    remove_enemy(g);
}
