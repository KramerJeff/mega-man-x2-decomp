#include "common.h"

ROUTINE(update_beam_hit_area) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: beam_hit_area_start(g); break;
    case 2u: beam_hit_area_run(g); break;
    default: break;
    }
}

ROUTINE(beam_hit_area_start) {
    set_obj8(g, OBJ_VISIBLE, 1u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_DAMAGE, 6u);
    set_obj8(g, OBJ_HITBOX, 0x0Eu);
    set_obj8(g, OBJ_HITBOX + 1u, 0xE2u);
    add_obj8(g, OBJ_STATE, 2);
}

ROUTINE(beam_hit_area_run) {
    hurt_player_on_touch(g);
}
