#include "common.h"

#define CRYSTAL_LANDED 0x37u
#define CRYSTAL_STRUGGLE 0x38u
#define CRYSTAL_LIFE 0x39u
#define CRYSTAL_HOLDING (WRAM_SCENE_VARS + 2u)

static void leave(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
}

static void land(Game *g, uint8_t how) {
    set_a8(g, how);
    set_obj8(g, OBJ_SUB_STATE, how);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_HEALTH, 0u);
    add_obj8(g, CRYSTAL_LANDED, 1);
}

static void let_go(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    set_ram8(g, CRYSTAL_HOLDING, 0u);
}

static void break_apart(Game *g) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        leave(g);
    }
    step_anim(g);
}

static void stick_to_wall(Game *g, bool mirrored, int shift) {
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, OBJ_ATTR, (uint8_t)(mirrored ? obj8(g, OBJ_ATTR) | 0x40u : obj8(g, OBJ_ATTR) & ~0x40u));
    add_obj8(g, OBJ_X, shift);
    start_anim(g, 3u);
}

ROUTINE(update_snail_crystal) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: snail_crystal_start(g); break;
    case 2u: snail_crystal_run(g); break;
    case 4u: snail_crystal_remove(g); break;
    default: break;
    }
}

ROUTINE(snail_crystal_start) {
    uint16_t speed;
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    if ((uint8_t)g->a >= 0x33u) {
        remove_enemy(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 48u));
    set_obj8(g, OBJ_ATTR, (uint8_t)(ram8(g, WRAM_SPRITE_SET_ATTR + 48u) | obj8(g, OBJ_ATTR)));
    set_obj8(g, OBJ_LAYER, 0u);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 4u);
    speed = rom16(g, SNAIL_CRYSTAL_START_DATA + g->x);
    set_obj16(g, OBJ_X_SPEED, facing_right(g) ? speed : negate16(speed));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, SNAIL_CRYSTAL_START_Y_SPEED + g->x));
    set_obj16(g, OBJ_HITBOX, (uint16_t)SNAIL_CRYSTAL_START_HITBOX);
    g->x = obj8(g, OBJ_PARAM);
    set_obj8(g, OBJ_Y_ACCEL, rom8(g, SNAIL_CRYSTAL_START_Y_ACCEL + g->x));
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    set_obj8(g, CRYSTAL_LANDED, 0u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, CRYSTAL_LIFE, 0xF0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x30u);
    set_obj8(g, OBJ_WEAKNESS, 0x30u);
    start_anim(g, 0u);
    draw_on_screen(g);
}

ROUTINE(snail_crystal_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: snail_crystal_fly(g); break;
    case 2u: snail_crystal_hit_floor(g); break;
    case 4u: snail_crystal_hit_wall_a(g); break;
    case 6u: snail_crystal_hit_wall_b(g); break;
    case 8u: snail_crystal_trap_player(g); break;
    case 10u: snail_crystal_shatter(g); break;
    default: break;
    }
    if (ram8(g, CRYSTAL_HOLDING) == 0u) {
        hurt_player_on_touch(g);
        if (!g->z) {
            set_obj8(g, OBJ_SUB_STATE, 8u);
            set_obj8(g, OBJ_STEP, 0u);
            set_ram8(g, CRYSTAL_HOLDING, 8u);
            set_obj8(g, OBJ_WEAKNESS, 0u);
            set_obj8(g, OBJ_HEALTH, 0u);
            player_freeze(g);
        }
    }
    if (obj8(g, CRYSTAL_LANDED) == 0u) {
        collide_terrain(g);
    }
    draw_on_screen(g);
}

ROUTINE(snail_crystal_fly) {
    uint8_t touch = obj8(g, OBJ_TERRAIN_TOUCH);
    if (touch & 0x04u) {
        land(g, 2u);
    } else if (touch & 0x01u) {
        land(g, 4u);
    } else if (touch & 0x02u) {
        land(g, 6u);
    } else {
        move_brake_both(g);
        step_anim(g);
        add_obj8(g, CRYSTAL_LIFE, -1);
        if (obj8(g, CRYSTAL_LIFE) == 0u) {
            leave(g);
        }
    }
}

ROUTINE(snail_crystal_hit_floor) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_Y, 8);
        start_anim(g, 2u);
        return;
    }
    break_apart(g);
}

ROUTINE(snail_crystal_hit_wall_a) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        stick_to_wall(g, true, 8);
        return;
    }
    break_apart(g);
}

ROUTINE(snail_crystal_hit_wall_b) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        stick_to_wall(g, false, -8);
        return;
    }
    break_apart(g);
}

ROUTINE(snail_crystal_trap_player) {
    if (ram8(g, WRAM_STAGE_END) != 0u || (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u
        || ram8(g, WRAM_PLAYER_SUB_STATE) == 0x0Eu) {
        set_a8(g, 0x0Au);
        let_go(g);
        return;
    }
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: snail_crystal_trap_begin(g); break;
    case 2u: snail_crystal_trap_close(g); break;
    case 4u: snail_crystal_trap_fall(g); break;
    case 6u: snail_crystal_trap_struggle(g); break;
    default: break;
    }
}

ROUTINE(snail_crystal_trap_begin) {
    uint8_t mirror;
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, CRYSTAL_LANDED, 0u);
    mirror = ram8(g, WRAM_PLAYER_ATTR) & 0x40u;
    set_ram8(g, 0x0000u, mirror);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | mirror));
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)PLAYER_HITBOX_LOW);
    start_anim(g, 1u);
}

ROUTINE(snail_crystal_trap_close) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        uint8_t next = 6u;
        play_sound_centred(g, 0x1Du);
        set_obj8(g, CRYSTAL_STRUGGLE, 0x32u);
        set_obj8(g, CRYSTAL_LANDED, 0x32u);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) == 0u) {
            set_obj16(g, OBJ_X_SPEED, 0u);
            set_obj16(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, CRYSTAL_STRUGGLE, 2u);
            set_obj8(g, CRYSTAL_LANDED, 0u);
            next = 4u;
        }
        g->x = next;
        set_obj8(g, OBJ_STEP, next);
    }
    step_anim(g);
}

static void cap_fall(Game *g) {
    if ((uint8_t)(0xFBu - obj8(g, OBJ_Y_SPEED + 1u)) & 0x80u) {
        return;
    }
    set_obj8(g, OBJ_Y_SPEED + 1u, 0xFBu);
}

ROUTINE(snail_crystal_trap_fall) {
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        set_a8(g, 0x1Eu);
        start_shake_y(g);
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(negate16(obj16(g, OBJ_Y_SPEED)) >> 1));
        add_obj8(g, CRYSTAL_STRUGGLE, -1);
        if (obj8(g, CRYSTAL_STRUGGLE) == 0u) {
            set_obj8(g, OBJ_STEP, 6u);
            set_obj8(g, CRYSTAL_STRUGGLE, 0x32u);
            set_obj8(g, CRYSTAL_LANDED, 0x32u);
        }
    }
    set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y));
    move_brake_both(g);
    set_a8(g, 0xFBu);
    cap_fall(g);
}

ROUTINE(snail_crystal_trap_struggle) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    g->a = ram16(g, WRAM_PLAYER_PAD_PRESSED);
    if (g->a == 0u) {
        return;
    }
    add_obj8(g, OBJ_X, 1);
    add_obj8(g, CRYSTAL_STRUGGLE, -1);
    if (obj8(g, CRYSTAL_STRUGGLE) == 0u) {
        set_a8(g, 0x0Au);
        let_go(g);
        player_start_fall(g);
    }
}

ROUTINE(snail_crystal_shatter) {
    int shard;
    for (shard = 8; shard >= 0; shard--) {
        g->y = (uint16_t)shard;
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        set_ram8(g, g->x + OBJ_ACTIVE, (uint8_t)(ram8(g, g->x + OBJ_ACTIVE) + 1u));
        set_ram8(g, g->x + OBJ_TYPE, 0x2Bu);
        random(g);
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)(((g->a & 1u) + 0x34u) | 0x80u));
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        g->y = (uint16_t)(shard - 1);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    leave(g);
}

ROUTINE(snail_crystal_remove) {
    remove_enemy(g);
}
