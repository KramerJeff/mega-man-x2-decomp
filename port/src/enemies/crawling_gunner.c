#include "helpers.h"

#define GUNNER_PALETTE 0x33u
#define GUNNER_SAVED_ATTR 0x34u
#define GUNNER_FIRE_STEP 0x36u
#define GUNNER_BURST 0x37u
#define GUNNER_SAVED_SPEED 0x38u
#define GUNNER_SHOTS 0x3Au
#define GUNNER_COLOURS 0x3Bu
#define GUNNER_LIFETIME OBJ_TILE_SET
#define MIRRORED 0x40u

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static void set_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static void restore_attr(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, GUNNER_PALETTE)));
}

static void turn_round(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) ^ MIRRORED));
}

static void stop_vertical(Game *g) {
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
}

static uint16_t gap(uint16_t a, uint16_t b) {
    uint16_t difference = (uint16_t)(a - b);
    return (difference & 0x8000u) ? (uint16_t)-difference : difference;
}

static bool shot_down(Game *g) {
    take_shot_hits(g);
    if (g->z) {
        return false;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    return (obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u;
}

ROUTINE(update_crawling_gunner) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: crawling_gunner_enter(g); break;
    case 2u: crawling_gunner_run(g); break;
    case 4u: crawling_gunner_die(g); break;
    case 6u: crawling_gunner_held(g); break;
    default: break;
    }
}

ROUTINE(crawling_gunner_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: crawling_gunner_start(g); break;
    case 2u: crawling_gunner_drop_in(g); break;
    default: break;
    }
}

ROUTINE(crawling_gunner_start) {
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, GUNNER_PALETTE, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | (obj8(g, OBJ_PARAM) & 0xC0u)));
    set_obj8(g, OBJ_HEALTH, 0x0Au);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, GUNNER_SHOTS, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CRAWLING_GUNNER_START_HITBOX);
    if (ram8(g, WRAM_CLEAR_ENEMIES) != 0u) {
        crawling_gunner_load_palette(g);
    }
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    crawling_gunner_drop_in(g);
}

ROUTINE(crawling_gunner_drop_in) {
    restore_attr(g);
    move_fall(g);
    if ((uint16_t)(0x0800u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0800u);
    }
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        stop_vertical(g);
        set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_ATTR) & MIRRORED) ? 0x0180u : 0xFE80u);
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    }
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
    } else {
        hurt_player_on_touch(g);
        if (shot_down(g)) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(crawling_gunner_run) {
    uint16_t clearing;
    bool patrolling;
    bool widened;
    restore_attr(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    patrolling = g->x == 0u;
    switch (g->x) {
    case 0u: crawling_gunner_patrol(g); break;
    case 2u: crawling_gunner_turn(g); break;
    case 4u: crawling_gunner_attack(g); break;
    default: break;
    }
    widened = patrolling && obj8(g, OBJ_SUB_STATE) == 4u;
    clearing = widened ? ram16(g, WRAM_CLEAR_ENEMIES) : ram8(g, WRAM_CLEAR_ENEMIES);
    if (clearing != 0u) {
        if (clearing & (widened ? 0x8000u : 0x80u)) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        add_obj16(g, GUNNER_LIFETIME, -1);
        if (obj16(g, GUNNER_LIFETIME) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
    }
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
    } else {
        hurt_player_on_touch(g);
        if (shot_down(g)) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
    }
    draw_on_screen(g);
}

static void start_turning(Game *g) {
    set_phase(g, 2u);
    start_anim(g, 1u);
    stop_vertical(g);
}

ROUTINE(crawling_gunner_patrol) {
    move_object(g);
    if ((uint16_t)(gap(ram16(g, WRAM_PLAYER_X), obj16(g, OBJ_X)) - 0x40u) & 0x8000u) {
        set_obj16(g, OBJ_SUB_STATE, 0x0004u);
        set_obj16(g, OBJ_STEP, 0u);
    } else {
        set_obj8(g, OBJ_PROBE_X, (obj8(g, OBJ_ATTR) & MIRRORED) ? 0x08u : 0xF8u);
        set_obj8(g, OBJ_PROBE_Y, 0x18u);
        probe_terrain_long(g);
        if ((uint8_t)g->a == 0u) {
            start_turning(g);
        } else {
            collide_terrain(g);
            if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) {
                start_turning(g);
            }
        }
    }
    step_anim(g);
}

ROUTINE(crawling_gunner_turn) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_phase(g, 0u);
        turn_round(g);
        start_anim(g, 0u);
        set_obj16(g, OBJ_X_SPEED, (uint16_t)-obj16(g, OBJ_X_SPEED));
    }
    step_anim(g);
}

ROUTINE(crawling_gunner_attack) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: crawling_gunner_attack_start(g); break;
    case 0x2u: crawling_gunner_aim(g); break;
    case 0x4u: crawling_gunner_aim_turn(g); break;
    case 0x6u: crawling_gunner_fire(g); break;
    case 0x8u: crawling_gunner_attack_end(g); break;
    case 0xAu: crawling_gunner_fall(g); break;
    default: break;
    }
}

ROUTINE(crawling_gunner_attack_start) {
    set_step(g, 2u);
    set_obj8(g, GUNNER_SAVED_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, GUNNER_SAVED_SPEED, obj8(g, OBJ_X_SPEED));
    set_obj8(g, GUNNER_SAVED_SPEED + 1u, obj8(g, OBJ_X_SPEED + 1u));
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    start_anim(g, 5u);
    crawling_gunner_aim(g);
}

static void choose_attack(Game *g) {
    if (!((uint16_t)(gap(ram16(g, WRAM_PLAYER_X), obj16(g, OBJ_X)) - 0x40u) & 0x8000u)) {
        if ((obj8(g, GUNNER_SAVED_ATTR) ^ obj8(g, OBJ_ATTR)) & MIRRORED) {
            g->a = 1u;
            set_anim(g);
        }
        set_obj16(g, OBJ_STEP, 0x0008u);
    } else if ((uint16_t)(gap(ram16(g, WRAM_PLAYER_Y), obj16(g, OBJ_Y)) - 0x16u) & 0x8000u) {
        set_obj16(g, GUNNER_FIRE_STEP, 0u);
        set_obj16(g, OBJ_STEP, 0x0006u);
    }
}

ROUTINE(crawling_gunner_aim) {
    is_facing_player(g);
    if (!g->c) {
        set_step(g, 4u);
        start_anim(g, 1u);
    } else {
        choose_attack(g);
    }
    set_obj8(g, OBJ_PROBE_X, (obj8(g, OBJ_ATTR) & MIRRORED) ? 0x06u : 0xFAu);
    set_obj8(g, OBJ_PROBE_Y, 0x18u);
    probe_terrain_long(g);
    if ((uint8_t)g->a == 0u) {
        set_step(g, 0x0Au);
    }
    step_anim(g);
}

ROUTINE(crawling_gunner_aim_turn) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_step(g, 2u);
        turn_round(g);
        start_anim(g, 5u);
    }
    step_anim(g);
}

ROUTINE(crawling_gunner_fire) {
    g->x = obj8(g, GUNNER_FIRE_STEP);
    switch (g->x) {
    case 0u: crawling_gunner_fire_start(g); break;
    case 2u: crawling_gunner_fire_wait(g); break;
    default: break;
    }
}

ROUTINE(crawling_gunner_fire_start) {
    set_obj8(g, GUNNER_FIRE_STEP, 2u);
    set_obj8(g, GUNNER_BURST, 4u);
    start_anim(g, 3u);
    crawling_gunner_fire_wait(g);
}

static void muzzle_flash(Game *g) {
    uint16_t flash;
    uint16_t offset;
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    flash = g->x;
    add_ram8(g, flash + OBJ_ACTIVE, 1);
    set_ram8(g, flash + OBJ_TYPE, 0x22u);
    set_ram8(g, flash + OBJ_PARAM, 0u);
    set_ram8(g, flash + OBJ_ATTR, 0u);
    offset = (obj16(g, OBJ_GROUP) & 0x4000u) ? 0x0018u : 0xFFE8u;
    set_ram16(g, flash + OBJ_X, (uint16_t)(offset + obj16(g, OBJ_X)));
    set_ram16(g, flash + OBJ_Y, obj16(g, OBJ_Y));
}

static void shoot(Game *g) {
    uint16_t shot;
    start_anim(g, 2u);
    find_enemy_shot_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        return;
    }
    shot = g->x;
    add_ram8(g, shot + OBJ_ACTIVE, 1);
    set_ram8(g, shot + OBJ_TYPE, 0x1Cu);
    set_ram8(g, shot + OBJ_PARAM, 0u);
    set_ram8(g, shot + OBJ_ATTR, obj8(g, OBJ_ATTR));
    add_obj8(g, GUNNER_SHOTS, 1);
    set_ram16(g, shot + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, shot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 2u));
    set_ram16(g, shot + 0x37u, g->dp);
    play_sound_here(g, 0x13u);
    muzzle_flash(g);
    g->x &= 0xFFu;
    collide_terrain(g);
    g->x &= 0xFFu;
}

ROUTINE(crawling_gunner_fire_wait) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) && obj8(g, GUNNER_SHOTS) != 3u) {
        add_obj8(g, GUNNER_BURST, -1);
        if (obj8(g, GUNNER_BURST) == 0u) {
            set_step(g, 2u);
            start_anim(g, 5u);
            return;
        }
        shoot(g);
    }
    step_anim(g);
}

ROUTINE(crawling_gunner_fall) {
    move_fall(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        stop_vertical(g);
        set_step(g, 8u);
    }
    step_anim(g);
}

ROUTINE(crawling_gunner_attack_end) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_phase(g, 0u);
        set_obj8(g, OBJ_X_SPEED, obj8(g, GUNNER_SAVED_SPEED));
        set_obj8(g, OBJ_X_SPEED + 1u, obj8(g, GUNNER_SAVED_SPEED + 1u));
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRRORED));
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | (obj8(g, GUNNER_SAVED_ATTR) & MIRRORED)));
        start_anim(g, 0u);
    }
    step_anim(g);
}

ROUTINE(crawling_gunner_die) {
    spawn_explosion(g);
    set_a8(g, 3u);
    drop_random_item(g);
    remove_and_respawn(g);
}

ROUTINE(crawling_gunner_held) {
    restore_attr(g);
    draw_on_screen(g);
}

ROUTINE(crawling_gunner_load_palette) {
    uint16_t source;
    uint16_t target;
    uint32_t colours;
    set_obj16(g, GUNNER_COLOURS, 0xC1A0u);
    set_obj8(g, GUNNER_COLOURS + 2u, 5u);
    set_ram16(g, 0x0000u, 0x0010u);
    source = (uint16_t)((obj8(g, OBJ_PARAM) & 0x0Fu) * 32u);
    target = (uint16_t)((((obj8(g, OBJ_ATTR) >> 1) & 7u) + 8u) * 32u);
    colours = ((uint32_t)obj8(g, GUNNER_COLOURS + 2u) << 16) | obj16(g, GUNNER_COLOURS);
    do {
        set_ram16(g, WRAM_PALETTE + target, mem16(g, colours + source));
        target = (uint16_t)(target + 2u);
        source = (uint16_t)(source + 2u);
        add_ram16(g, 0x0000u, -1);
    } while (ram16(g, 0x0000u) != 0u);
    g->x = (uint8_t)target;
    g->y = (uint8_t)source;
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
}
