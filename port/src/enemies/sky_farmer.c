#include "helpers.h"

#define FARMER_PALETTE 0x33u
#define FARMER_TOP 0x34u
#define FARMER_SEED 0x36u
#define FARMER_PATROL_TIMER 0x38u
#define FARMER_HAS_SEED 0x3Au
#define FARMER_AIM 0x3Bu
#define FARMER_TARGET_Y 0x3Cu
#define FARMER_WAIT 0x3Eu
#define FARMER_HEALTH 0x3Fu
#define TOP_HITBOX 0xC913u
#define GARDEN (WRAM_SCENE_VARS + 0u)

static void set_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(update_sky_farmer) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sky_farmer_start(g); break;
    case 2u: sky_farmer_run(g); break;
    case 4u: sky_farmer_removed(g); break;
    case 6u: sky_farmer_crash(g); break;
    default: break;
    }
}

ROUTINE(sky_farmer_start) {
    if (ram8(g, GARDEN) == 2u) {
        remove_and_respawn(g);
        return;
    }
    init_object(g);
    set_obj8(g, FARMER_PALETTE, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, FARMER_HEALTH, 4u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 4u);
    find_effect_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj16(g, FARMER_TOP, g->x);
    set_ram8(g, g->x + OBJ_TYPE, 0x1Eu);
    sky_farmer_set_up_part(g);
    set_obj8(g, FARMER_HAS_SEED, 0u);
    find_enemy_slot(g);
    if (g->z) {
        uint16_t seed = g->x;
        set_obj16(g, FARMER_SEED, seed);
        add_obj8(g, FARMER_HAS_SEED, 1);
        set_ram8(g, seed + OBJ_TYPE, 0x24u);
        set_ram8(g, seed + OBJ_PARAM, 0u);
        if (ram8(g, GARDEN) != 3u) {
            add_ram8(g, seed + OBJ_PARAM, 1);
        }
        sky_farmer_set_up_part(g);
    }
    set_obj16(g, FARMER_PATROL_TIMER, 0x012Cu);
    g->x = 0x2Cu;
    set_phase(g, 0u);
}

static void carry_parts(Game *g) {
    uint16_t top;
    if (obj8(g, FARMER_HAS_SEED) != 0u) {
        uint16_t seed = obj16(g, FARMER_SEED);
        set_ram16(g, (uint16_t)(seed + OBJ_X), obj16(g, OBJ_X));
        g->y = obj16(g, OBJ_FRAME_FLAGS) & 0x000Fu;
        set_ram16(g, (uint16_t)(seed + OBJ_Y),
                  (uint16_t)(rom8(g, SKY_FARMER_RUN_DATA + g->y) + obj16(g, OBJ_Y)));
    }
    top = obj16(g, FARMER_TOP);
    set_ram16(g, (uint16_t)(top + OBJ_X), obj16(g, OBJ_X));
    set_ram16(g, (uint16_t)(top + OBJ_Y), obj16(g, OBJ_Y));
    g->x = top & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sky_farmer_run) {
    check_far_off_screen(g);
    if (!g->c) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, FARMER_PALETTE)));
        sky_farmer_check_seed(g);
        set_obj16(g, OBJ_HITBOX, TOP_HITBOX);
        set_obj8(g, OBJ_HEALTH, obj8(g, FARMER_HEALTH));
        g->x = obj8(g, OBJ_SUB_STATE);
        switch (g->x) {
        case 0u: sky_farmer_patrol(g); break;
        case 2u: sky_farmer_drop_seed(g); break;
        case 4u: sky_farmer_rise(g); break;
        case 6u: sky_farmer_attack(g); break;
        default: break;
        }
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (g->z || !g->n) {
            if (!g->z) {
                set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
            }
            carry_parts(g);
            set_obj8(g, FARMER_HEALTH, obj8(g, OBJ_HEALTH));
            sky_farmer_top_take_hits(g);
            draw_on_screen(g);
            return;
        }
        sky_farmer_release_seed(g);
        spawn_explosion(g);
        set_a8(g, 2u);
        drop_random_item(g);
    }
    g->x &= 0xFFu;
    set_obj8(g, OBJ_STATE, 4u);
}

static void turn_back(Game *g) {
    set_obj16(g, OBJ_X_SPEED, (uint16_t)-obj16(g, OBJ_X_SPEED));
}

ROUTINE(sky_farmer_patrol) {
    if (obj8(g, OBJ_STEP) == 0u) {
        uint16_t speed;
        direction_to_player(g);
        speed = (g->a & 0x10u) ? 0xFD00u : 0x0300u;
        set_obj16(g, OBJ_X_SPEED, speed);
        g->x = speed & 0xFFu;
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        add_obj8(g, OBJ_STEP, 1);
        start_anim(g, 0u);
        return;
    }
    add_obj16(g, FARMER_PATROL_TIMER, -1);
    if (obj16(g, FARMER_PATROL_TIMER) == 0u) {
        set_phase(g, 4u);
        return;
    }
    g->x = obj8(g, FARMER_HAS_SEED);
    if (g->x != 0u) {
        sky_farmer_check_drop(g);
    }
    move_object_x(g);
    step_anim(g);
    sky_farmer_check_garden_edge(g);
    if (!g->c) {
        collide_terrain(g);
        if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 7u)) {
            return;
        }
    }
    turn_back(g);
}

ROUTINE(sky_farmer_drop_seed) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_phase(g, 6u);
    } else if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        sky_farmer_release_seed(g);
    }
}

ROUTINE(sky_farmer_rise) {
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0180u);
        set_obj8(g, OBJ_Y_ACCEL, 0x18u);
        add_obj8(g, OBJ_STEP, 1);
    }
    move_speed_y_brake_x(g);
}

ROUTINE(sky_farmer_attack) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sky_farmer_attack_aim(g); break;
    case 2u: sky_farmer_attack_fly(g); break;
    case 4u: sky_farmer_attack_wait(g); break;
    case 6u: sky_farmer_attack_turn_away(g); break;
    case 8u: sky_farmer_attack_fly_away(g); break;
    default: break;
    }
}

ROUTINE(sky_farmer_attack_aim) {
    direction_to_player(g);
    set_obj8(g, FARMER_AIM, (uint8_t)g->a);
    g->x = (uint8_t)((uint8_t)g->a * 4u);
    set_obj16(g, FARMER_TARGET_Y, ram16(g, WRAM_PLAYER_Y));
    set_obj16(g, OBJ_X_SPEED, rom16(g, SINE_TABLE + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, COSINE_TABLE + g->x));
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    start_anim(g, 0u);
    set_step(g, 2u);
}

ROUTINE(sky_farmer_attack_fly) {
    move_object(g);
    step_anim(g);
    collide_terrain(g);
    if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 7u)) {
        uint16_t gap = (uint16_t)(obj16(g, FARMER_TARGET_Y) - obj16(g, OBJ_Y));
        if (gap & 0x8000u) {
            gap = (uint16_t)-gap;
        }
        if (gap >= 0x0010u) {
            return;
        }
    }
    set_obj8(g, FARMER_WAIT, 0x1Eu);
    set_step(g, 4u);
}

ROUTINE(sky_farmer_attack_wait) {
    add_obj8(g, FARMER_WAIT, -1);
    if (obj8(g, FARMER_WAIT) == 0u) {
        set_step(g, 6u);
    }
}

ROUTINE(sky_farmer_attack_turn_away) {
    g->x = (obj8(g, FARMER_AIM) & 0x10u) ? 0x70u : 0x10u;
    set_obj16(g, OBJ_X_SPEED, (uint16_t)(rom16(g, SINE_TABLE + g->x) << 1));
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)(rom16(g, COSINE_TABLE + g->x) << 1));
    set_step(g, 8u);
}

ROUTINE(sky_farmer_attack_fly_away) {
    move_object(g);
}

ROUTINE(sky_farmer_removed) {
    uint16_t top = obj16(g, FARMER_TOP);
    set_ram8(g, (uint16_t)(top + OBJ_STATE), 4u);
    set_ram8(g, (uint16_t)(top + OBJ_SUB_STATE), 0u);
    g->x = top & 0xFFu;
    remove_and_respawn(g);
}

ROUTINE(sky_farmer_crash) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)SKY_FARMER_CRASH_HITBOX);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        add_obj8(g, OBJ_SUB_STATE, 1);
    } else {
        move_fall(g);
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
            spawn_explosion(g);
            remove_and_respawn(g);
            return;
        }
    }
    draw_on_screen(g);
}
