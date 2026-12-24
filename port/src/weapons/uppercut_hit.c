#include "common.h"

#define UPPERCUT_STATE 0x42u

ROUTINE(spawn_uppercut_spark) {
    find_shot_effect_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 9u);
        copy_look(g);
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(uppercut_hit_follow) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u || ram8(g, WRAM_PLAYER_SUB_STATE) != UPPERCUT_STATE || ram8(g, WRAM_PLAYER_Y_SPEED + 1u) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_INVULNERABLE, 0x0Au);
        return;
    }
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    uint8_t odd = ram8(g, WRAM_FRAME_COUNTER) & 1u;
    set_obj8(g, OBJ_INVULNERABLE, odd);
    if (odd != 0u) {
        spawn_uppercut_spark(g);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(uppercut_hit_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    set_hitbox(g, UPPERCUT_HIT_START_HITBOX);
    set_obj8(g, OBJ_SPRITE_SET, 0x40u);
    start_anim(g, 0x00u);
    uppercut_hit_follow(g);
}

ROUTINE(uppercut_hit_remove) {
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(update_uppercut_hit) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: uppercut_hit_start(g); break;
    case 0x02u:
    case 0x04u:
    case 0x06u:
    case 0x08u: uppercut_hit_follow(g); break;
    case 0x0Au: uppercut_hit_remove(g); break;
    default: break;
    }
}
