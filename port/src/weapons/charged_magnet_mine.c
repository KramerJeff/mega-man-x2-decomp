#include "common.h"

#define OBJ_EATEN 0x37u
#define ENEMY_SHOT_LIST 0x1318u
#define ENEMY_SHOT_SIZE 0x40u
#define ENEMY_SHOT_LIST_END 0x1518u
#define BODY_ARMOUR 0x04u
#define GIGA_MASK 0x3FFFu
#define GIGA_FULL 0x1C00u
#define GIGA_CHANGED 0xC000u
#define PAD_UP 0x08u
#define PAD_DOWN 0x04u

static bool is_below(uint16_t value, uint16_t limit) {
    return (uint16_t)(value - limit) >= 0x8000u;
}

ROUTINE(pull_enemy_shots) {
    for (g->x = ENEMY_SHOT_LIST; g->x < ENEMY_SHOT_LIST_END; g->x = (uint16_t)(g->x + ENEMY_SHOT_SIZE)) {
        if (ram8(g, g->x) == 0u || ram8(g, g->x + OBJ_WEAKNESS) == 0u) {
            continue;
        }
        g->y = ram16(g, g->x + OBJ_X);
        add_ram16(g, g->x + OBJ_X, is_below(g->y, obj16(g, OBJ_X)) ? 5 : -5);
        g->y = ram16(g, g->x + OBJ_Y);
        add_ram16(g, g->x + OBJ_Y, is_below(g->y, obj16(g, OBJ_Y)) ? 3 : -3);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(steer_shot_up_down) {
    if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & PAD_UP) != 0u) {
        uint16_t speed = (uint16_t)(obj16(g, OBJ_Y_SPEED) + 0x0080u);
        set_obj16(g, OBJ_Y_SPEED, is_below(speed, 0x0400u) ? speed : 0x0400u);
    }
    if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & PAD_DOWN) != 0u) {
        uint16_t speed = (uint16_t)(obj16(g, OBJ_Y_SPEED) + 0xFF80u);
        set_obj16(g, OBJ_Y_SPEED, is_below(speed, 0xFC00u) ? 0xFC00u : speed);
    }
}

ROUTINE(charged_magnet_mine_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_EATEN, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    set_speed_by_facing(g, 0x0080u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_hitbox(g, CHARGED_MAGNET_MINE_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)CHARGED_MAGNET_MINE_START_TILE_SET);
    move_shot_to_muzzle_long(g);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_SPRITE_SET, 0x13u);
    start_anim(g, 0x00u);
    load_frame_tiles(g);
    draw_on_screen(g);
}

static void grow(Game *g, uint8_t anim, uint32_t hitbox) {
    start_anim(g, anim);
    set_hitbox(g, hitbox);
}

static void eat_shot(Game *g) {
    if ((ram8(g, WRAM_ARMOUR) & BODY_ARMOUR) != 0u) {
        uint16_t energy = (uint16_t)((ram16(g, WRAM_GIGA_ENERGY) & GIGA_MASK) + 0x0100u);
        if (energy >= GIGA_FULL) {
            energy = GIGA_FULL;
        }
        set_ram16(g, WRAM_GIGA_ENERGY, (uint16_t)(energy | GIGA_CHANGED));
    }
    add_obj8(g, OBJ_EATEN, 1);
    if (obj8(g, OBJ_EATEN) == 0x10u) {
        grow(g, 0x01u, CHARGED_MAGNET_MINE_FLY_HITBOX);
    } else if (obj8(g, OBJ_EATEN) == 0x20u) {
        grow(g, 0x02u, CHARGED_MAGNET_MINE_FLY_HITBOX_2);
    }
}

ROUTINE(charged_magnet_mine_fly) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    set_obj8(g, OBJ_INVULNERABLE, obj8(g, OBJ_INVULNERABLE) ^ 1u);
    pull_enemy_shots(g);
    touch_enemy_shots(g);
    if (!g->z && !g->n) {
        eat_shot(g);
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        play_sound_here(g, 0x55u);
    }
    steer_shot_up_down(g);
    move_object(g);
    step_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(charged_magnet_mine_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    charged_magnet_mine_fly(g);
}

ROUTINE(charged_magnet_mine_end) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(update_charged_magnet_mine) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: charged_magnet_mine_start(g); break;
    case 0x02u: charged_magnet_mine_fly(g); break;
    case 0x04u:
    case 0x06u:
    case 0x08u: charged_magnet_mine_resume(g); break;
    case 0x0Au: charged_magnet_mine_end(g); break;
    default: break;
    }
}
