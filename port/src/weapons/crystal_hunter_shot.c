#include "common.h"

#define OBJ_CAUGHT 0x38u
#define OBJ_LIFE 0x3Au
#define PAD_UP 0x0008u
#define ENEMY_BANK 0x00000u
#define PLAYER_OBJECT 0x09D8u
#define NOT_HELD 0x35u
#define FALL_LIMIT 0xFBu
#define ON_FLOOR 0x04u

static void limit_fall(Game *g) {
    if ((uint8_t)(FALL_LIMIT - obj8(g, OBJ_Y_SPEED + 1u)) < 0x80u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, FALL_LIMIT);
    }
}

static void crystal_remove(Game *g) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_CRYSTAL_SHOT_COUNT, -1);
    remove_enemy(g);
}

static void fly_on(Game *g) {
    move_brake_both(g);
    limit_fall(g);
    step_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

static void block_solid_to_player(Game *g) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    switch (ram8(g, WRAM_PLAYER_SUB_STATE)) {
    case 0x24u:
    case 0x26u:
    case 0x28u:
    case 0x2Au:
        break;
    default:
        push_player_out(g);
        touch_player(g);
        if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
            carry_player(g);
        }
        break;
    }
}

ROUTINE(crystal_hunter_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    add_ram8(g, WRAM_PLAYER_CRYSTAL_SHOT_COUNT, 1);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    move_shot_to_muzzle_long(g);
    g->x = (ram16(g, WRAM_PLAYER_PAD_HELD + 1u) & PAD_UP) != 0u ? 4u : 0u;
    set_speed_by_facing(g, rom16(g, CRYSTAL_HUNTER_SHOT_START_DATA + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, CRYSTAL_HUNTER_SHOT_START_Y_SPEED + g->x));
    set_obj16(g, OBJ_Y_ACCEL, 0x0010u);
    set_hitbox(g, CRYSTAL_HUNTER_SHOT_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)CRYSTAL_HUNTER_SHOT_START_TILE_SET);
    set_obj8(g, OBJ_SPRITE_SET, 0x10u);
    start_anim(g, 0x01u);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(crystal_hunter_shot_fly) {
    if (obj8(g, OBJ_INVULNERABLE) != 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        crystal_remove(g);
    } else {
        fly_on(g);
    }
}

ROUTINE(crystal_hunter_shot_deflected) {
    negate_obj16(g, OBJ_X_SPEED);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0x1Eu);
    crystal_hunter_shot_fly(g);
}

ROUTINE(crystal_hunter_shot_break) {
    spawn_hit_spark(g);
    crystal_remove(g);
}

ROUTINE(crystal_hunter_shot_remove) {
    crystal_remove(g);
}

ROUTINE(crystal_hunter_block_hold_enemy) {
    uint16_t enemy = obj16(g, OBJ_CAUGHT);
    set_ram16(g, enemy + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, enemy + OBJ_Y, obj16(g, OBJ_Y));
    g->x = enemy & 0xFFu;
}

ROUTINE(crystal_hunter_block_check_ram) {
    set_hitbox(g, CRYSTAL_HUNTER_BLOCK_CHECK_RAM_HITBOX);
    g->x = PLAYER_OBJECT;
    check_overlap(g);
    if (g->c) {
        uint8_t speed = ram8(g, WRAM_PLAYER_X_SPEED + 1u);
        if (speed >= 0x80u) {
            speed = (uint8_t)(0u - speed);
        }
        if ((uint8_t)(speed - 3u) < 0x80u) {
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            set_obj8(g, OBJ_STEP, 0u);
        }
    }
    set_hitbox(g, CRYSTAL_HUNTER_BLOCK_CATCH_HITBOX);
    g->x &= 0xFFu;
}

ROUTINE(crystal_hunter_block_catch) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    uint16_t enemy = obj16(g, OBJ_CAUGHT);
    g->x = enemy & 0xFFu;
    if (ram8(g, enemy + OBJ_TYPE) == NOT_HELD) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        spawn_hit_spark(g);
        return;
    }
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1);
    set_obj16(g, OBJ_X, ram16(g, enemy + OBJ_X));
    set_obj16(g, OBJ_Y, ram16(g, enemy + OBJ_Y));
    set_ram16(g, enemy + OBJ_STATE, 0x0006u);
    set_hitbox(g, CRYSTAL_HUNTER_BLOCK_CATCH_HITBOX);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_LIFE, 0u);
    if (ram8(g, WRAM_CLEAR_ENEMIES) != 0u) {
        set_obj8(g, OBJ_LIFE, 0xF0u);
    }
    start_anim(g, 0x02u);
}

ROUTINE(crystal_hunter_block_form) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
        play_sound_here(g, 0x43u);
        start_anim(g, 0x03u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & ON_FLOOR) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 4u);
        }
    }
    collide_terrain(g);
    step_anim(g);
}

static void fall_as_block(Game *g) {
    move_brake_both(g);
    limit_fall(g);
    crystal_hunter_block_hold_enemy(g);
    crystal_hunter_block_check_ram(g);
    block_solid_to_player(g);
}

ROUTINE(crystal_hunter_block_fall) {
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & ON_FLOOR) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_a8(g, 0x1Eu);
        start_shake_y(g);
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)((uint16_t)(0u - obj16(g, OBJ_Y_SPEED)) >> 1));
        return;
    }
    fall_as_block(g);
}

ROUTINE(crystal_hunter_block_bounce) {
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & ON_FLOOR) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        return;
    }
    fall_as_block(g);
}

ROUTINE(crystal_hunter_block_rest) {
    if (obj8(g, OBJ_LIFE) != 0u) {
        add_obj8(g, OBJ_LIFE, -1);
        if (obj8(g, OBJ_LIFE) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            set_obj8(g, OBJ_STEP, 0u);
        }
    }
    step_anim(g);
    crystal_hunter_block_check_ram(g);
    block_solid_to_player(g);
}

static void spawn_shards(Game *g) {
    for (g->y = 7u; g->y < 0x8000u; g->y--) {
        find_shot_effect_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t shard = g->x;
        add_ram8(g, shard + OBJ_ACTIVE, 1);
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
        set_ram8(g, shard + OBJ_TYPE, 8u);
        set_ram8(g, shard + OBJ_PARAM, (uint8_t)(((random8(g) & 1u) + 0x25u) | 0x80u));
        set_ram8(g, shard + OBJ_ATTR, (uint8_t)((random8(g) & 0x40u) | obj8(g, OBJ_ATTR)));
        set_ram16(g, shard + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, shard + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(crystal_hunter_block_shatter) {
    set_obj8(g, OBJ_STEP, 2u);
    spawn_explosion(g);
    spawn_shards(g);
    play_sound_here(g, 0x2Cu);
    set_a8(g, 0x08u);
    drop_random_item(g);
    set_obj8(g, OBJ_VISIBLE, 0u);
}

static void release_block(Game *g) {
    uint16_t enemy = obj16(g, OBJ_CAUGHT);
    set_ram16(g, enemy + OBJ_ACTIVE, 0u);
    set_ram16(g, enemy + OBJ_SUB_STATE, 0u);
    set_ram16(g, enemy + OBJ_VISIBLE, 0u);
    g->x = ram16(g, enemy + OBJ_SPAWN_FLAG);
    if (g->x != 0u) {
        set_ram8(g, ENEMY_BANK + g->x, 0u);
    }
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, -1);
    add_ram8(g, WRAM_PLAYER_CRYSTAL_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(crystal_hunter_block) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: crystal_hunter_block_catch(g); break;
    case 0x02u: crystal_hunter_block_form(g); break;
    case 0x04u: crystal_hunter_block_fall(g); break;
    case 0x06u: crystal_hunter_block_bounce(g); break;
    case 0x08u: crystal_hunter_block_rest(g); break;
    case 0x0Au: crystal_hunter_block_shatter(g); break;
    default: break;
    }
    if (obj8(g, OBJ_SUB_STATE) >= 4u && obj8(g, OBJ_VISIBLE) == 0u) {
        release_block(g);
        return;
    }
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(update_crystal_hunter_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: crystal_hunter_shot_start(g); break;
    case 0x02u: crystal_hunter_shot_fly(g); break;
    case 0x04u: crystal_hunter_shot_deflected(g); break;
    case 0x06u: crystal_hunter_shot_break(g); break;
    case 0x08u: crystal_hunter_block(g); break;
    case 0x0Au: crystal_hunter_shot_remove(g); break;
    default: break;
    }
}
