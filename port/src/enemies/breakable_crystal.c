#include "helpers.h"

#define CRYSTAL_PIECES_LEFT 0x33u
#define CRYSTAL_ATTR 0x34u
#define CRYSTAL_HOME_X 0x35u
#define CRYSTAL_HOME_Y 0x37u
#define CRYSTAL_CRACKS (WRAM_BOSS_VARS + 64u)
#define CRYSTAL_HEIGHTS (WRAM_BOSS_VARS + 96u)
#define CRYSTAL_GONE 0xFFu

static uint8_t cracks(Game *g) {
    g->x = obj8(g, OBJ_PARAM);
    return ram8(g, CRYSTAL_CRACKS + g->x);
}

static void draw_cracks(Game *g, uint8_t stage) {
    set_a8(g, stage);
    breakable_crystal_draw_tiles(g);
}

static void shatter(Game *g) {
    play_sound_here(g, 0x2Cu);
    spawn_breakable_crystal_shards(g);
    set_obj8(g, OBJ_HEALTH, 8u);
}

static uint8_t add_crack(Game *g) {
    uint8_t count = (uint8_t)(cracks(g) + 1u);
    set_ram8(g, CRYSTAL_CRACKS + g->x, count);
    return count;
}

static void use_up(Game *g) {
    set_ram8(g, CRYSTAL_CRACKS + g->x, CRYSTAL_GONE);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(update_breakable_crystal) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: breakable_crystal_start(g); break;
    case 2u: breakable_crystal_run(g); break;
    case 4u: breakable_crystal_break(g); break;
    case 6u: breakable_crystal_leave(g); break;
    default: break;
    }
}

ROUTINE(breakable_crystal_start) {
    breakable_crystal_check_duplicate(g);
    if (!g->z) {
        remove_and_respawn(g);
        return;
    }
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    set_obj16(g, CRYSTAL_HOME_X, obj16(g, OBJ_X));
    set_obj16(g, CRYSTAL_HOME_Y, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_X, rom16(g, BREAKABLE_CRYSTAL_START_X + g->x));
    set_obj16(g, OBJ_Y, ram16(g, CRYSTAL_HEIGHTS + g->x));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    if (cracks(g) & 0x80u) {
        remove_and_respawn(g);
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_WEAKNESS, 0x15u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_DAMAGE, 0xFFu);
    set_obj8(g, CRYSTAL_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BREAKABLE_CRYSTAL_START_HITBOX);
    draw_cracks(g, cracks(g));
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    start_anim(g, 0u);
}

ROUTINE(breakable_crystal_run) {
    breakable_crystal_check_player_near(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 6u);
        return;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, CRYSTAL_ATTR)));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: breakable_crystal_rest(g); break;
    case 2u: breakable_crystal_fall(g); break;
    default: break;
    }
}

ROUTINE(breakable_crystal_rest) {
    uint8_t count;
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    move_brake_both(g);
    collide_terrain(g);
    if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u)) {
        draw_cracks(g, 2u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        draw_near_screen(g);
        return;
    }
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    take_shot_hits(g);
    if (g->z || !g->n) {
        return;
    }
    shatter(g);
    draw_cracks(g, add_crack(g));
    count = cracks(g);
    if (count == 2u) {
        use_up(g);
        return;
    }
    start_anim(g, count);
}

ROUTINE(breakable_crystal_fall) {
    uint16_t speed;
    uint8_t count;
    bool hit;
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    move_brake_both(g);
    speed = obj16(g, OBJ_Y_SPEED);
    if ((speed & 0x8000u) && speed < 0xFC00u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
    }
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        set_ram16(g, CRYSTAL_HEIGHTS + (uint8_t)(obj8(g, OBJ_PARAM) * 2u), obj16(g, OBJ_Y));
        draw_cracks(g, cracks(g));
        play_sound_here(g, 0x22u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        draw_near_screen(g);
        return;
    }
    g->x = 0x0CC8u;
    check_overlap(g);
    g->x &= 0xFFu;
    hit = g->c;
    if (!hit) {
        take_shot_hits(g);
        hit = !g->z && g->n;
    }
    if (hit) {
        shatter(g);
        count = add_crack(g);
        if (count == 2u) {
            use_up(g);
            return;
        }
        start_anim(g, count);
    }
    draw_near_screen(g);
}

ROUTINE(breakable_crystal_break) {
    draw_cracks(g, 2u);
    spawn_explosion(g);
    breakable_crystal_leave(g);
}

ROUTINE(breakable_crystal_leave) {
    remove_and_respawn(g);
}

ROUTINE(spawn_breakable_crystal_shards) {
    uint16_t shard;
    uint8_t number;
    set_obj8(g, CRYSTAL_PIECES_LEFT, 5u);
    do {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        shard = g->x;
        add_ram8(g, shard + OBJ_ACTIVE, 1);
        set_ram8(g, shard + OBJ_TYPE, 0x2Bu);
        number = obj8(g, CRYSTAL_PIECES_LEFT);
        if (number >= 3u) {
            number = (uint8_t)(number - 3u);
        }
        set_ram8(g, shard + OBJ_PARAM, (uint8_t)(number + 0xEFu));
        set_ram8(g, shard + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        set_ram16(g, shard + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, shard + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + (obj8(g, CRYSTAL_PIECES_LEFT) >= 3u ? 0x10 : -0x10)));
        set_ram16(g, shard + OBJ_SPAWN_FLAG, 0u);
        add_obj8(g, CRYSTAL_PIECES_LEFT, -1);
    } while (!(obj8(g, CRYSTAL_PIECES_LEFT) & 0x80u));
    g->x &= 0xFFu;
}

ROUTINE(breakable_crystal_draw_tiles) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X));
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y));
    change_blocks_at(g);
}

static uint16_t gap(uint16_t a, uint16_t b) {
    uint16_t difference = (uint16_t)(a - b);
    return (difference & 0x8000u) ? (uint16_t)-difference : difference;
}

ROUTINE(breakable_crystal_check_player_near) {
    g->c = gap(ram16(g, WRAM_PLAYER_X), obj16(g, CRYSTAL_HOME_X)) >= 0x0100u
        || gap(ram16(g, WRAM_PLAYER_Y), obj16(g, CRYSTAL_HOME_Y)) >= 0x0100u;
}

ROUTINE(breakable_crystal_check_duplicate) {
    uint16_t other = 0x0D18u;
    int left;
    set_ram16(g, 0x0000u, g->dp);
    g->z = true;
    for (left = 15; left > 0; left--) {
        if (other != g->dp && ram16(g, other + OBJ_ACTIVE) != 0u && obj16(g, OBJ_TYPE) == ram16(g, other + OBJ_TYPE)) {
            g->z = false;
            break;
        }
        other = (uint16_t)(other + 0x40u);
    }
    g->x = (uint8_t)other;
    g->y = (uint8_t)left;
}
