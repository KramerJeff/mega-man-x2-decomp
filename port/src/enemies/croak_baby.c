#include "helpers.h"

#define BABY_ATTR 0x33u
#define BABY_MOTHER 0x37u
#define BABY_END 0x39u
#define BABY_REPORT 0x3Au
#define BABY_ORDER 0x3Bu
#define BABY_HIDDEN 0x3Cu
#define MIRRORED 0x40u
#define CAUGHT 0x40u
#define CRUSHED 0xFFu

static uint8_t mother8(Game *g, uint32_t field) {
    return mem8(g, 0x060000u + obj16(g, BABY_MOTHER) + field);
}

static uint16_t mother16(Game *g, uint32_t field) {
    return mem16(g, 0x060000u + obj16(g, BABY_MOTHER) + field);
}

static void set_destroyed(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, phase);
}

static bool wall_ahead(Game *g) {
    set_obj16(g, OBJ_PROBE_X, 0x0004u);
    set_obj16(g, OBJ_PROBE_Y, 0u);
    if (obj8(g, OBJ_ATTR) & MIRRORED) {
        set_obj16(g, OBJ_PROBE_X, 0xFFFCu);
    }
    probe_terrain_long(g);
    return (uint8_t)g->a != 0u;
}

ROUTINE(update_croak_baby) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: croak_baby_start(g); break;
    case 2u: croak_baby_run(g); break;
    case 4u: croak_baby_destroyed(g); break;
    default: break;
    }
}

ROUTINE(croak_baby_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_HEALTH, 3u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, BABY_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, BABY_END, 0u);
    set_obj8(g, BABY_ORDER, 0u);
    start_anim(g, 1u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CROAK_BABY_START_HITBOX);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, BABY_REPORT, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(croak_baby_run) {
    uint8_t order;
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, BABY_ATTR)));
    order = obj8(g, BABY_ORDER);
    if (order != 0u) {
        set_obj8(g, OBJ_SUB_STATE, (uint8_t)((order - 1u) * 2u));
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, BABY_ORDER, 0u);
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: croak_baby_ride(g); break;
    case 2u: croak_baby_hop_up(g); break;
    case 4u: croak_baby_hop_at_player(g); break;
    case 6u: croak_baby_orphan_fall(g); break;
    case 8u: croak_baby_thrown(g); break;
    default: break;
    }
    if (obj8(g, BABY_END) != 0u) {
        set_destroyed(g, (obj8(g, BABY_END) & 0x80u) ? 0u : 4u);
        return;
    }
    if (obj8(g, BABY_HIDDEN) != 0u) {
        return;
    }
    step_anim(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_destroyed(g, 0u);
            return;
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    hurt_player_on_touch(g);
    if (!g->z) {
        set_destroyed(g, 0u);
        return;
    }
    draw_on_screen(g);
}

ROUTINE(croak_baby_ride) {
    g->x = obj16(g, BABY_MOTHER);
    set_obj16(g, OBJ_X, mother16(g, OBJ_X));
    set_obj16(g, OBJ_Y, mother16(g, OBJ_Y));
    set_obj8(g, OBJ_ATTR, mother8(g, OBJ_ATTR));
    g->x &= 0xFFu;
}

ROUTINE(croak_baby_hop_up) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: croak_baby_hop_up_begin(g); break;
    case 2u: croak_baby_wait_jump(g); break;
    case 4u: croak_baby_air(g); break;
    case 6u: croak_baby_nothing(g); break;
    default: break;
    }
}

ROUTINE(croak_baby_hop_at_player) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: croak_baby_hop_at_player_begin(g); break;
    case 2u: croak_baby_wait_jump(g); break;
    case 4u: croak_baby_air(g); break;
    case 6u: croak_baby_nothing(g); break;
    default: break;
    }
}

static void take_off(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRRORED));
    g->c = ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X);
    if (g->c) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | MIRRORED));
    }
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(croak_baby_hop_up_begin) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x04A0u);
    take_off(g);
}

ROUTINE(croak_baby_hop_at_player_begin) {
    set_ram16(g, 0x0000u, 0x0180u);
    set_obj16(g, OBJ_X_SPEED, ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X) ? 0x0180u : 0xFE80u);
    set_obj16(g, OBJ_Y_SPEED, 0x0680u);
    take_off(g);
}

ROUTINE(croak_baby_wait_jump) {
    g->x = obj16(g, BABY_MOTHER);
    if ((mother8(g, OBJ_FRAME_FLAGS) & 0x7Fu) != 0u) {
        start_anim(g, 2u);
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
    }
}

ROUTINE(croak_baby_air) {
    if (wall_ahead(g)) {
        spawn_explosion(g);
        set_obj8(g, BABY_END, CRUSHED);
        set_obj8(g, BABY_REPORT, CRUSHED);
        return;
    }
    croak_baby_apply_gravity(g);
    if (obj8(g, BABY_END) != 0u) {
        return;
    }
    if (obj16(g, OBJ_Y_SPEED) & 0x8000u) {
        g->x = obj16(g, BABY_MOTHER);
        if ((uint16_t)(mother16(g, OBJ_Y) - obj16(g, OBJ_Y)) < 0x18u) {
            check_overlap(g);
            if (!g->c) {
                set_obj8(g, BABY_REPORT, 6u);
                return;
            }
            set_obj8(g, BABY_REPORT, 8u);
            start_anim(g, 3u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
    }
    set_obj8(g, BABY_REPORT, 2u);
}

ROUTINE(croak_baby_nothing) {
    (void)g;
}

ROUTINE(croak_baby_orphan_fall) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, BABY_END, CAUGHT);
        return;
    }
    if (!wall_ahead(g)) {
        croak_baby_apply_gravity(g);
        return;
    }
    set_obj8(g, BABY_END, CRUSHED);
}

static uint16_t random_ten_bits(Game *g) {
    random(g);
    return ram16(g, WRAM_RANDOM_SEED) & 0x03FFu;
}

ROUTINE(croak_baby_thrown) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        set_obj16(g, OBJ_X_SPEED, (uint16_t)(random_ten_bits(g) - 0x0200u));
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(random_ten_bits(g) + 0x0300u));
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, BABY_END, 0u);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    check_far_off_screen(g);
    if (g->c) {
        set_destroyed(g, 4u);
        return;
    }
    move_brake_both(g);
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    if ((uint8_t)g->a >= 0x33u) {
        set_destroyed(g, 0u);
    }
}

ROUTINE(croak_baby_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        set_obj8(g, BABY_REPORT, CRUSHED);
        spawn_explosion(g);
        add_obj8(g, OBJ_SUB_STATE, 1);
        return;
    }
    remove_object(g);
}

ROUTINE(croak_baby_apply_gravity) {
    uint16_t speed;
    move_brake_both(g);
    speed = obj16(g, OBJ_Y_SPEED);
    if ((speed & 0x8000u) && speed < 0xFA00u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA00u);
    }
}
