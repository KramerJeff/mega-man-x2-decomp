#include "helpers.h"

#define BONE_ATTR 0x33u
#define BONE_TIMER 0x34u
#define BONE_HEALTH_BEFORE 0x35u
#define BONE_HEALTH_AFTER 0x36u
#define BONE_CHASE_TIME 0x37u
#define BONE_HOME_X 0x39u
#define BONE_HOME_Y 0x3Bu

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static void restore_attr(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, BONE_ATTR)));
}

static void fly(Game *g) {
    step_anim(g);
    move_object(g);
}

static uint16_t distance(uint16_t a, uint16_t b) {
    uint16_t difference = (uint16_t)(a - b);
    return (difference & 0x8000u) ? (uint16_t)-difference : difference;
}

static uint8_t player_health(const Game *g) {
    return ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu;
}

ROUTINE(batton_bone_home_in) {
    add_obj8(g, BONE_TIMER, -1);
    if (obj8(g, BONE_TIMER) & 0x80u) {
        set_obj8(g, BONE_TIMER, 4u);
        direction_to_player(g);
        g->x = (uint8_t)(g->a * 4u);
        g->a = rom16(g, SINE_TABLE + g->x);
        batton_bone_half_speed(g);
        set_obj16(g, OBJ_X_SPEED, g->a);
        g->a = rom16(g, COSINE_TABLE + g->x);
        batton_bone_half_speed(g);
        set_obj16(g, OBJ_Y_SPEED, g->a);
    }
    move_object(g);
}

ROUTINE(update_batton_bone) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: batton_bone_start(g); break;
    case 2u: batton_bone_run(g); break;
    case 4u: batton_bone_remove(g); break;
    case 6u: batton_bone_draw(g); break;
    default: break;
    }
}

ROUTINE(batton_bone_start) {
    init_object(g);
    set_obj8(g, BONE_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_HEALTH, 3u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj16(g, BONE_HOME_X, obj16(g, OBJ_X));
    set_obj16(g, BONE_HOME_Y, obj16(g, OBJ_Y));
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_phase(g, 0u);
}

ROUTINE(batton_bone_run) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    restore_attr(g);
    set_obj8(g, BONE_HEALTH_BEFORE, player_health(g));
    hurt_player_on_touch(g);
    set_obj8(g, BONE_HEALTH_AFTER, player_health(g));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: batton_bone_hang(g); break;
    case 2u: batton_bone_chase(g); break;
    case 4u: batton_bone_return(g); break;
    case 6u: batton_bone_fly_away(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            spawn_explosion(g);
            set_a8(g, 5u);
            drop_random_item(g);
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    draw_on_screen(g);
}

ROUTINE(batton_bone_hang) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: batton_bone_hang_start(g); break;
    case 2u: batton_bone_hang_wait(g); break;
    default: break;
    }
}

ROUTINE(batton_bone_hang_start) {
    start_anim(g, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BATTON_BONE_HANG_START_HITBOX);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(batton_bone_hang_wait) {
    step_anim(g);
    if (distance(ram16(g, WRAM_PLAYER_X), obj16(g, OBJ_X)) < 0x60u && obj8(g, BONE_HEALTH_AFTER) != 0u) {
        start_anim(g, 1u);
        set_phase(g, 2u);
    }
}

ROUTINE(batton_bone_chase) {
    uint8_t before;
    uint8_t after;
    uint8_t phase;
    if (obj8(g, OBJ_STEP) == 0u) {
        step_anim(g);
        if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
            start_anim(g, 2u);
            set_obj16(g, OBJ_HITBOX, (uint16_t)BATTON_BONE_CHASE_HITBOX);
            set_obj16(g, BONE_CHASE_TIME, 0x0258u);
            set_obj8(g, BONE_TIMER, 0u);
            add_obj8(g, OBJ_STEP, 1);
        }
        return;
    }
    step_anim(g);
    set_ram16(g, 0x0000u, 0x0100u);
    set_ram16(g, 0x0002u, 0x00A0u);
    set_ram16(g, 0x0004u, obj16(g, BONE_HOME_X));
    set_ram16(g, 0x0006u, obj16(g, BONE_HOME_Y));
    check_in_range(g);
    if (g->c) {
        phase = 6u;
    } else {
        add_obj16(g, BONE_CHASE_TIME, -1);
        before = obj8(g, BONE_HEALTH_BEFORE);
        after = obj8(g, BONE_HEALTH_AFTER);
        if (obj16(g, BONE_CHASE_TIME) != 0u && (before == 0u || before <= after)) {
            batton_bone_home_in(g);
            return;
        }
        phase = 4u;
    }
    set_phase(g, phase);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0200u);
}

ROUTINE(batton_bone_return) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: batton_bone_return_rise(g); break;
    case 2u: batton_bone_return_land(g); break;
    case 4u: batton_bone_return_wait(g); break;
    default: break;
    }
}

static bool ceiling_at(Game *g, uint8_t probe_y) {
    set_obj8(g, OBJ_PROBE_Y, probe_y);
    probe_terrain_long(g);
    return (uint8_t)g->a >= 0x33u;
}

ROUTINE(batton_bone_return_rise) {
    fly(g);
    set_obj8(g, OBJ_PROBE_X, 0u);
    if (ceiling_at(g, 0xD8u) && ceiling_at(g, 0xE8u)) {
        start_anim(g, 1u);
        set_obj8(g, OBJ_STEP, 2u);
    }
}

ROUTINE(batton_bone_return_land) {
    fly(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u) {
        start_anim(g, 0u);
        set_obj8(g, BONE_TIMER, 0x3Cu);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(batton_bone_return_wait) {
    add_obj8(g, BONE_TIMER, -1);
    if (obj8(g, BONE_TIMER) == 0u) {
        set_phase(g, 0u);
    }
}

ROUTINE(batton_bone_fly_away) {
    fly(g);
}

ROUTINE(batton_bone_remove) {
    remove_and_respawn(g);
}

ROUTINE(batton_bone_draw) {
    restore_attr(g);
    draw_on_screen(g);
}

ROUTINE(batton_bone_half_speed) {
    uint16_t sign = g->a & 0x8000u;
    set_ram16(g, 0x0000u, g->a);
    set_ram16(g, 0x0002u, sign);
    g->a = (uint16_t)((g->a >> 1) | sign);
}

ROUTINE(check_in_range) {
    g->c = distance(obj16(g, OBJ_X), ram16(g, 0x0004u)) >= ram16(g, 0x0000u)
        || distance(obj16(g, OBJ_Y), ram16(g, 0x0006u)) >= ram16(g, 0x0002u);
}
