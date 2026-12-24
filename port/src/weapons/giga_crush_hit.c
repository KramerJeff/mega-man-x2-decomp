#include "common.h"

#define OBJ_LIFE 0x37u

ROUTINE(giga_crush_hit_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LIFE, 0x78u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0080u));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x0070u));
    set_hitbox(g, GIGA_CRUSH_HIT_START_HITBOX);
}

ROUTINE(giga_crush_hit_run) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        set_obj8(g, OBJ_INVULNERABLE, obj8(g, OBJ_INVULNERABLE) ^ 1u);
        add_obj8(g, OBJ_LIFE, -1);
        if (obj8(g, OBJ_LIFE) != 0u) {
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj8(g, OBJ_INVULNERABLE, 0x0Au);
}

ROUTINE(giga_crush_hit_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(update_giga_crush_hit) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: giga_crush_hit_start(g); break;
    case 0x02u:
    case 0x04u:
    case 0x06u:
    case 0x08u: giga_crush_hit_run(g); break;
    case 0x0Au: giga_crush_hit_remove(g); break;
    default: break;
    }
}
