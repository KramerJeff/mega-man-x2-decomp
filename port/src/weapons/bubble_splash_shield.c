#include "common.h"

#define OBJ_COUNT 0x37u
#define OBJ_SLOT_BIT 0x38u
#define OBJ_MOVES 0x39u
#define OBJ_MOVE_TIMER 0x3Bu
#define SCRATCH_BIT 0x0000u
#define LIFTING_TILE 0x0Du
#define JUMPING 0x06u

static uint8_t move_byte(Game *g, uint32_t offset) {
    return mem8(g, ((uint32_t)g->db << 16) + obj16(g, OBJ_MOVES) + offset);
}

ROUTINE(shield_bubble_next_move) {
    uint8_t time = move_byte(g, 0u);
    g->z = time == 0u;
    if (g->z) {
        return;
    }
    set_obj8(g, OBJ_MOVE_TIMER, time);
    set_obj8(g, OBJ_LAYER, move_byte(g, 1u));
    set_obj16(g, OBJ_X_SPEED, (uint16_t)(move_byte(g, 2u) | (move_byte(g, 3u) << 8)));
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)(move_byte(g, 4u) | (move_byte(g, 5u) << 8)));
    add_obj16(g, OBJ_MOVES, 6);
    g->z = obj16(g, OBJ_MOVES) == 0u;
}

ROUTINE(bubble_splash_shield_follow_player) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
}

ROUTINE(bubble_splash_shield_lift_player) {
    probe_terrain_long(g);
    if ((uint8_t)g->a == LIFTING_TILE && ram8(g, WRAM_PLAYER_SUB_STATE) == JUMPING) {
        add_ram16(g, WRAM_PLAYER_Y, -3);
    }
}

static void launch_bubble(Game *g) {
    uint16_t bubble = g->x;
    add_ram8(g, bubble + OBJ_ACTIVE, 1);
    add_obj8(g, OBJ_COUNT, 1);
    set_ram8(g, bubble + OBJ_TYPE, 0x11u);
    find_free_bubble(g);
    set_ram8(g, bubble + OBJ_PARAM, (uint8_t)g->y);
    set_ram8(g, bubble + OBJ_TILE_BASE, (uint8_t)(g->y * 2u));
    set_ram8(g, bubble + OBJ_SLOT_BIT, ram8(g, SCRATCH_BIT));
    set_ram8(g, WRAM_SHOT_SLOTS_USED, (uint8_t)(ram8(g, WRAM_SHOT_SLOTS_USED) | ram8(g, SCRATCH_BIT)));
    set_ram8(g, bubble + OBJ_COUNT, random8(g) & 0x3Fu);
    set_ram16(g, bubble + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x10u));
    set_ram16(g, bubble + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + 0x08u));
    set_ram16(g, bubble + OBJ_SPAWN_FLAG, g->dp);
    uint16_t energy = ram16(g, WRAM_WEAPON_ENERGY + 1u) & 0x3FFFu;
    if (energy >= 0x20u) {
        energy = (uint16_t)(energy - 0x20u);
    } else {
        set_obj16(g, OBJ_STATE, 0x0004u);
        energy = 0u;
    }
    set_ram16(g, WRAM_WEAPON_ENERGY + 1u, (uint16_t)(energy | 0xC000u));
}

ROUTINE(bubble_splash_shield_add_bubble) {
    if (ram8(g, WRAM_SHOT_SLOTS_USED) == 0xFEu || obj8(g, OBJ_COUNT) >= 7u) {
        return;
    }
    find_shot_slot(g);
    if (g->z) {
        launch_bubble(g);
    }
    g->x &= 0xFFu;
}

ROUTINE(bubble_splash_shield_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 2u);
    set_obj8(g, OBJ_COUNT, 0u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    bubble_splash_shield_follow_player(g);
    set_obj16(g, OBJ_PROBE_X, 0u);
    bubble_splash_shield_run(g);
}

ROUTINE(bubble_splash_shield_run) {
    if (ram8(g, WRAM_STAGE_END) != 0u || (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
        remove_enemy(g);
        return;
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        play_sound_centred(g, 0x40u);
    }
    bubble_splash_shield_lift_player(g);
    bubble_splash_shield_follow_player(g);
    bubble_splash_shield_add_bubble(g);
}

ROUTINE(bubble_splash_shield_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(shield_bubble_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    set_hitbox(g, SHIELD_BUBBLE_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)BUBBLE_SPLASH_START_TILE_SET);
    g->x = (uint8_t)((obj8(g, OBJ_PARAM) - 1u) * 2u);
    set_obj16(g, OBJ_MOVES, rom16(g, SHIELD_BUBBLE_START_DATA_2 + g->x));
    shield_bubble_next_move(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x44u);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) - 1u);
    start_anim(g, rom8(g, SHIELD_BUBBLE_START_DATA + g->x));
}

ROUTINE(shield_bubble_wait) {
    add_obj8(g, OBJ_COUNT, -1);
    if (obj8(g, OBJ_COUNT) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(shield_bubble_orbit) {
    add_obj8(g, OBJ_MOVE_TIMER, -1);
    if (obj8(g, OBJ_MOVE_TIMER) == 0u) {
        shield_bubble_next_move(g);
        if (g->z) {
            set_obj8(g, OBJ_STATE, 0x0Au);
        }
    }
    move_object(g);
    step_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(shield_bubble_run) {
    uint16_t owner = obj16(g, OBJ_SPAWN_FLAG);
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, owner + OBJ_X) - ram16(g, owner + OBJ_LAST_X) + obj16(g, OBJ_X)));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, owner + OBJ_Y) - ram16(g, owner + OBJ_LAST_Y) + obj16(g, OBJ_Y)));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: shield_bubble_wait(g); break;
    case 2u: shield_bubble_orbit(g); break;
    default: break;
    }
}

ROUTINE(shield_bubble_pop_begin) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) - 1u);
    start_anim(g, rom8(g, SHIELD_BUBBLE_POP_BEGIN_DATA + g->x));
}

ROUTINE(shield_bubble_pop_end) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    step_anim(g);
}

ROUTINE(shield_bubble_pop) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: shield_bubble_pop_begin(g); break;
    case 2u: shield_bubble_pop_end(g); break;
    default: break;
    }
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(shield_bubble_hit) {
    set_obj8(g, OBJ_STATE, 8u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    shield_bubble_pop(g);
}

ROUTINE(shield_bubble_remove) {
    add_ram8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_COUNT, -1);
    set_ram8(g, WRAM_SHOT_SLOTS_USED, (uint8_t)(ram8(g, WRAM_SHOT_SLOTS_USED) & ~obj8(g, OBJ_SLOT_BIT)));
    remove_enemy(g);
}

ROUTINE(update_bubble_splash_shield) {
    g->x = obj8(g, OBJ_PARAM);
    if (g->x == 0u) {
        g->x = obj8(g, OBJ_STATE);
        switch (g->x) {
        case 0u: bubble_splash_shield_start(g); break;
        case 2u: bubble_splash_shield_run(g); break;
        case 4u: bubble_splash_shield_remove(g); break;
        default: break;
        }
        return;
    }
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: shield_bubble_start(g); break;
    case 0x02u: shield_bubble_run(g); break;
    case 0x04u:
    case 0x06u: shield_bubble_hit(g); break;
    case 0x08u: shield_bubble_pop(g); break;
    case 0x0Au: shield_bubble_remove(g); break;
    default: break;
    }
}
