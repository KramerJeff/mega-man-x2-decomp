#include "common.h"

ROUTINE(ride_chaser_ram_hit_follow) {
    uint16_t owner = obj16(g, OBJ_SPAWN_FLAG);
    g->x = owner;
    if (ram8(g, owner) == 0u) {
        remove_enemy(g);
        return;
    }
    set_obj16(g, OBJ_X, ram16(g, owner + OBJ_X));
    set_obj16(g, OBJ_Y, ram16(g, owner + OBJ_Y));
    g->x &= 0xFFu;
}

ROUTINE(ride_chaser_ram_hit_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_hitbox(g, RIDE_CHASER_RAM_HIT_START_HITBOX);
    ride_chaser_ram_hit_follow(g);
}

ROUTINE(update_ride_chaser_ram_hit) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: ride_chaser_ram_hit_start(g); break;
    case 2u:
    case 4u:
    case 6u:
    case 8u: ride_chaser_ram_hit_follow(g); break;
    default: break;
    }
}
