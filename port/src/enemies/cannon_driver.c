#include "helpers.h"

#define CANNON_ATTR 0x33u
#define CANNON_BODY 0x34u
#define CANNON_MORTAR 0x35u
#define CANNON_LEGS 0x36u
#define MORTARS_OUT 0x37u
#define MORTAR_TIMER 0x38u
#define DIE_PHASE 0x38u
#define CANNON_UNUSED_39 0x39u
#define CANNON_UNUSED_3A 0x3Au
#define GUN_SHOTS 0x3Bu
#define GUN_TIMER 0x3Cu
#define DIE_STEP 0x3Cu
#define GUN_STEP 0x3Du
#define CANNON_UNUSED_3E 0x3Eu
#define AMBUSH_COUNT OBJ_X_ACCEL
#define NEW_SHOT 0x0000u
#define SHOT_PARENT 0x37u

static void set_gun_step(Game *g, uint8_t step) {
    set_obj8(g, GUN_STEP, step);
}

static void restore_attr(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, CANNON_ATTR)));
}

static bool fire_shot(Game *g, uint8_t type) {
    set_a8(g, type);
    spawn_cannon_driver_shot(g);
    return g->z;
}

static void place_shot(Game *g, uint16_t shot, int x_offset, int y_offset) {
    set_ram16(g, shot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + x_offset));
    set_ram16(g, shot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + y_offset));
}

ROUTINE(update_cannon_driver) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: cannon_driver_start(g); break;
    case 2u: cannon_driver_run(g); break;
    case 4u: cannon_driver_die(g); break;
    default: break;
    }
}

ROUTINE(cannon_driver_start) {
    init_object(g);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 3u);
    set_obj8(g, CANNON_BODY, rom8(g, CANNON_DRIVER_START_DATA + g->x));
    set_obj8(g, CANNON_MORTAR, rom8(g, CANNON_DRIVER_START_DATA_2 + g->x));
    set_obj8(g, CANNON_LEGS, rom8(g, CANNON_DRIVER_START_DATA_3 + g->x));
    set_obj8(g, MORTARS_OUT, 0u);
    set_obj8(g, GUN_SHOTS, 0u);
    set_obj8(g, MORTAR_TIMER, 1u);
    set_obj8(g, GUN_TIMER, 1u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, CANNON_ATTR, obj8(g, OBJ_ATTR));
    start_anim(g, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CANNON_DRIVER_START_HITBOX);
    set_obj8(g, CANNON_UNUSED_39, 0u);
    set_obj8(g, CANNON_UNUSED_3A, 0u);
    set_obj8(g, GUN_STEP, 0u);
    set_obj8(g, CANNON_UNUSED_3E, 0u);
}

static void run_parts(Game *g) {
    g->x = obj8(g, CANNON_BODY);
    switch (g->x) {
    case 0u: cannon_driver_ambush(g); break;
    case 2u: cannon_driver_guns(g); break;
    case 4u: cannon_driver_no_guns(g); break;
    case 6u: cannon_driver_no_guns_2(g); break;
    default: break;
    }
    g->x = obj8(g, CANNON_MORTAR);
    switch (g->x) {
    case 0u: cannon_driver_no_mortar(g); break;
    case 2u: cannon_driver_no_mortar_2(g); break;
    case 4u: cannon_driver_mortar(g); break;
    case 6u: cannon_driver_no_mortar_3(g); break;
    default: break;
    }
    g->x = obj8(g, CANNON_LEGS);
    switch (g->x) {
    case 0u: cannon_driver_stay(g); break;
    case 2u: cannon_driver_walk(g); break;
    default: break;
    }
}

ROUTINE(cannon_driver_run) {
    restore_attr(g);
    run_parts(g);
    step_anim(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    hurt_player_on_touch(g);
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    draw_near_screen(g);
}

ROUTINE(cannon_driver_ambush) {
    g->x = obj8(g, GUN_STEP);
    switch (g->x) {
    case 0x0u: cannon_driver_ambush_start(g); break;
    case 0x2u: cannon_driver_ambush_wait(g); break;
    case 0x4u: cannon_driver_ambush_break_out(g); break;
    case 0x6u: cannon_driver_ambush_fall(g); break;
    case 0x8u: cannon_driver_ambush_pause(g); break;
    case 0xAu: cannon_driver_ambush_fire(g); break;
    default: break;
    }
}

ROUTINE(cannon_driver_ambush_start) {
    set_obj8(g, OBJ_HITBOX, 0xB0u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xC2u);
    set_obj8(g, OBJ_HEALTH, 0x0Au);
    set_gun_step(g, 2u);
}

ROUTINE(cannon_driver_ambush_wait) {
    if (ram8(g, WRAM_SCENE_VARS) != 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        set_obj8(g, AMBUSH_COUNT, 0u);
        set_gun_step(g, 4u);
    }
}

static void spawn_cannon_debris(Game *g) {
    uint16_t debris;
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    debris = g->x;
    set_ram8(g, debris + OBJ_ACTIVE, 1u);
    set_ram8(g, debris + OBJ_TYPE, 0x2Bu);
    set_ram8(g, debris + OBJ_PARAM, (uint8_t)((uint8_t)(obj8(g, AMBUSH_COUNT) + 0x0Bu) | 0x80u));
    set_ram8(g, debris + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    place_shot(g, debris, 0, 0);
    set_ram16(g, debris + OBJ_SPAWN_FLAG, 0u);
}

ROUTINE(cannon_driver_ambush_break_out) {
    do {
        spawn_cannon_debris(g);
        add_obj8(g, AMBUSH_COUNT, 1);
    } while (obj8(g, AMBUSH_COUNT) < 8u);
    set_obj16(g, OBJ_X_SPEED, 0x0200u);
    set_obj16(g, OBJ_Y_SPEED, 0x0200u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CANNON_DRIVER_AMBUSH_BREAK_OUT_HITBOX);
    g->x &= 0xFFu;
    set_obj8(g, AMBUSH_COUNT, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    start_anim(g, 1u);
    set_gun_step(g, 6u);
}

ROUTINE(cannon_driver_ambush_fall) {
    spawn_cannon_driver_smoke(g);
    spawn_cannon_driver_explosions(g);
    move_fall(g);
    collide_terrain(g);
    if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u)) {
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_a8(g, 0x1Eu);
    start_shake_y(g);
    set_obj8(g, AMBUSH_COUNT, 0x78u);
    set_gun_step(g, 8u);
}

ROUTINE(cannon_driver_ambush_pause) {
    spawn_cannon_driver_smoke(g);
    add_obj8(g, AMBUSH_COUNT, -1);
    if (obj8(g, AMBUSH_COUNT) == 0u) {
        set_obj8(g, GUN_TIMER, 0x2Du);
        set_gun_step(g, 0x0Au);
    }
}

ROUTINE(cannon_driver_ambush_fire) {
    uint16_t shot;
    spawn_cannon_driver_smoke(g);
    if (obj8(g, GUN_SHOTS) != 1u) {
        add_obj8(g, GUN_TIMER, -1);
        if (obj8(g, GUN_TIMER) == 0u && fire_shot(g, 1u)) {
            add_obj8(g, GUN_SHOTS, 1);
            set_obj8(g, GUN_TIMER, 0x2Du);
            shot = ram16(g, NEW_SHOT);
            set_ram16(g, shot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) - 0x20u));
            set_ram16(g, shot + OBJ_X_SPEED, 0xFD80u);
            set_ram16(g, shot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) - 0x0Fu));
            g->x = (uint8_t)shot;
            start_anim(g, 2u);
            play_sound_here(g, 0x24u);
            return;
        }
    }
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        start_anim(g, 1u);
    }
}

ROUTINE(cannon_driver_guns) {
    g->x = obj8(g, GUN_STEP);
    switch (g->x) {
    case 0u: cannon_driver_guns_start(g); break;
    case 2u: cannon_driver_guns_aim(g); break;
    case 4u: cannon_driver_guns_fire(g); break;
    default: break;
    }
}

ROUTINE(cannon_driver_guns_start) {
    set_obj8(g, OBJ_HEALTH, 0x28u);
    set_obj8(g, OBJ_CONTACT, 0u);
    set_obj8(g, GUN_SHOTS, 0u);
    set_obj8(g, GUN_TIMER, 0x14u);
    start_anim(g, 0u);
    set_gun_step(g, 2u);
}

ROUTINE(cannon_driver_guns_aim) {
    if (obj8(g, GUN_SHOTS) < 6u) {
        start_anim(g, 0x0Eu);
        set_gun_step(g, 4u);
    }
}

ROUTINE(cannon_driver_guns_fire) {
    uint16_t shot;
    bool low;
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x40u)) {
        return;
    }
    if (obj8(g, GUN_SHOTS) >= 6u || !fire_shot(g, 1u)) {
        start_anim(g, 0u);
        set_gun_step(g, 2u);
        return;
    }
    shot = ram16(g, NEW_SHOT);
    add_obj8(g, GUN_SHOTS, 1);
    low = (obj8(g, OBJ_FRAME_FLAGS) & 1u) != 0u;
    set_ram16(g, shot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) - (low ? 0x09u : 0x15u)));
    if (obj8(g, OBJ_Y_ACCEL) == 0u) {
        set_ram16(g, shot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) - 0x1Eu));
        set_ram16(g, shot + OBJ_X_SPEED, 0xFD80u);
    } else {
        set_ram16(g, shot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + 0x1Eu));
        set_ram16(g, shot + OBJ_X_SPEED, 0x0280u);
    }
    g->x = (uint8_t)shot;
    play_sound_here(g, 0x24u);
}

ROUTINE(cannon_driver_no_guns) {
    set_obj8(g, OBJ_HEALTH, 0x28u);
}

ROUTINE(cannon_driver_no_guns_2) {
    set_obj8(g, OBJ_HEALTH, 0x28u);
}

ROUTINE(cannon_driver_no_mortar) {
    (void)g;
}

ROUTINE(cannon_driver_mortar) {
    uint16_t shot;
    if (obj8(g, MORTARS_OUT) >= 3u) {
        return;
    }
    if (obj8(g, CANNON_BODY) == 0u && obj8(g, GUN_STEP) < 8u) {
        return;
    }
    add_obj8(g, MORTAR_TIMER, -1);
    if (obj8(g, MORTAR_TIMER) != 0u || !fire_shot(g, 2u)) {
        return;
    }
    add_obj8(g, MORTARS_OUT, 1);
    set_obj8(g, MORTAR_TIMER, 0x0Au);
    shot = ram16(g, NEW_SHOT);
    place_shot(g, shot, -0x08, -0x28);
    g->x = (uint8_t)shot;
    play_sound_here(g, 1u);
}

ROUTINE(cannon_driver_no_mortar_2) {
    (void)g;
}

ROUTINE(cannon_driver_no_mortar_3) {
    (void)g;
}

ROUTINE(cannon_driver_stay) {
    (void)g;
}

ROUTINE(cannon_driver_walk) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x3Fu) == 0u) {
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
        set_obj16(g, OBJ_X_SPEED, 0xFF00u);
        if (obj16(g, OBJ_X) < ram16(g, WRAM_PLAYER_X)) {
            set_obj8(g, OBJ_Y_ACCEL, 1u);
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x40u));
            set_obj8(g, OBJ_X_SPEED, 0u);
            set_obj8(g, OBJ_X_SPEED + 1u, 1u);
        }
    }
    move_object_x(g);
}

ROUTINE(cannon_driver_die) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: cannon_driver_die_start(g); break;
    case 2u: cannon_driver_die_burn(g); break;
    case 4u: cannon_driver_die_drop_item(g); break;
    default: break;
    }
}

ROUTINE(cannon_driver_die_start) {
    set_obj8(g, AMBUSH_COUNT, 0xAFu);
    set_obj8(g, DIE_STEP, 0x10u);
    set_obj8(g, DIE_PHASE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(cannon_driver_die_burn) {
    unsigned sum;
    spawn_cannon_driver_explosions(g);
    add_obj8(g, AMBUSH_COUNT, -1);
    if (obj8(g, AMBUSH_COUNT) == 0u) {
        cannon_driver_die_drop_item(g);
        return;
    }
    sum = (unsigned)obj8(g, DIE_PHASE) + obj8(g, DIE_STEP);
    set_obj8(g, DIE_PHASE, (uint8_t)sum);
    if (sum > 0xFFu) {
        set_obj8(g, DIE_STEP, (uint8_t)(obj8(g, DIE_STEP) + 4u));
    } else {
        draw_near_screen(g);
    }
}

ROUTINE(cannon_driver_die_drop_item) {
    set_a8(g, 4u);
    drop_random_item(g);
    if (obj8(g, OBJ_PARAM) == 0u) {
        remove_object(g);
    } else {
        remove_and_respawn(g);
    }
}

ROUTINE(spawn_cannon_driver_explosions) {
    set_ram16(g, 0x0000u, 0xFFE1u);
    set_ram16(g, 0x0002u, 0xFFE1u);
    set_ram16(g, 0x0004u, 0x001Fu);
    set_ram16(g, 0x0006u, 0x001Fu);
    set_ram16(g, 0x0008u, 0x0007u);
    spawn_random_explosions(g);
}

ROUTINE(spawn_cannon_driver_shot) {
    uint8_t type = (uint8_t)g->a;
    uint16_t shot;
    find_enemy_shot_slot(g);
    if (!g->z) {
        set_a8(g, type);
        return;
    }
    shot = g->x;
    set_ram8(g, shot + OBJ_ACTIVE, 1u);
    set_ram8(g, shot + OBJ_TYPE, type);
    set_ram8(g, shot + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_ram8(g, shot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, shot + OBJ_STATE, 0u);
    set_ram16(g, shot + SHOT_PARENT, g->dp);
    set_ram16(g, NEW_SHOT, shot);
    g->z = true;
}

ROUTINE(spawn_cannon_driver_smoke) {
    set_ram8(g, 0x0000u, 3u);
    set_ram8(g, 0x0002u, 0x1Cu);
    set_ram8(g, 0x0004u, 0x1Cu);
    set_ram8(g, 0x0006u, 0x1Au);
    set_ram8(g, 0x0008u, 0x20u);
    set_ram8(g, 0x0001u, 0u);
    set_ram8(g, 0x0003u, 0u);
    set_ram8(g, 0x0005u, 0u);
    set_ram8(g, 0x0007u, 0u);
    set_ram8(g, 0x0009u, 0u);
    spawn_random_smoke(g);
}
