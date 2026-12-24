#include "helpers.h"

#define SOLDIER_PALETTE 0x33u
#define SOLDIER_CHOICE 0x34u
#define SOLDIER_TIMER 0x35u
#define SOLDIER_HAS_SHIELD 0x36u
#define SOLDIER_SHIELD_UP 0x37u
#define SOLDIER_THREW 0x38u
#define SHIELD_OWNER 0x37u
#define FRAGMENT_COUNT 9

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static void set_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static bool animation_done(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static void restore_palette(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, SOLDIER_PALETTE)));
}

ROUTINE(update_shield_soldier) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: shield_soldier_start(g); break;
    case 2u: shield_soldier_run(g); break;
    case 4u: shield_soldier_destroyed(g); break;
    case 6u: shield_soldier_stand_still(g); break;
    default: break;
    }
}

ROUTINE(shield_soldier_start) {
    init_object(g);
    set_obj8(g, SOLDIER_PALETTE, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_HEALTH, 0x10u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SHIELD_SOLDIER_START_HITBOX);
    find_enemy_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_a8(g, 0x4Au);
    shield_soldier_set_up_part(g);
    set_obj8(g, SOLDIER_HAS_SHIELD, 1u);
    set_obj8(g, SOLDIER_SHIELD_UP, 1u);
    set_obj8(g, SOLDIER_THREW, 0u);
    start_anim(g, 0u);
    face_player(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

static void shatter(Game *g) {
    spawn_explosion(g);
    for (int i = FRAGMENT_COUNT - 1; i >= 0; i--) {
        g->x = (uint8_t)i;
        set_a8(g, rom8(g, SHIELD_SOLDIER_RUN_DATA + (uint32_t)i));
        spawn_fragment_2b(g);
    }
    set_a8(g, 4u);
    drop_random_item(g);
}

ROUTINE(shield_soldier_run) {
    check_far_off_screen(g);
    if (!g->c) {
        restore_palette(g);
        do {
            g->x = obj8(g, OBJ_SUB_STATE);
            switch (g->x) {
            case 0u: shield_soldier_choose(g); break;
            case 2u: shield_soldier_guard(g); break;
            case 4u: shield_soldier_throw(g); break;
            case 6u: shield_soldier_jump(g); break;
            default: return;
            }
        } while (obj8(g, OBJ_STEP) == 0u);
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (g->z || !g->n) {
            if (!g->z) {
                set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
            }
            draw_on_screen(g);
            return;
        }
        shatter(g);
    }
    g->x &= 0xFFu;
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(shield_soldier_choose) {
    uint16_t distance = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    set_obj8(g, SOLDIER_CHOICE, 0u);
    if (distance & 0x8000u) {
        distance = (uint16_t)-distance;
    }
    if (distance < 0x0080u) {
        add_obj8(g, SOLDIER_CHOICE, 1);
        if (ram8(g, WRAM_RIDE_ARMOUR_PUNCHING) == 0u) {
            add_obj8(g, SOLDIER_CHOICE, 1);
            if (ram8(g, WRAM_PLAYER_FLOOR_SNAP_OFF) == 0u) {
                add_obj8(g, SOLDIER_CHOICE, 1);
            }
        }
    }
    set_step(g, 0u);
    g->x = (uint8_t)(obj8(g, SOLDIER_CHOICE) * 2u);
    switch (g->x) {
    case 0u: shield_soldier_choose_far(g); break;
    case 2u: shield_soldier_choose_near_punch(g); break;
    case 4u: shield_soldier_choose_near_air(g); break;
    case 6u: shield_soldier_choose_near_ground(g); break;
    default: break;
    }
}

static void take_action(Game *g, uint8_t phase) {
    g->x = phase;
    set_obj8(g, OBJ_SUB_STATE, phase);
}

ROUTINE(shield_soldier_choose_far) {
    take_action(g, 2u);
}

ROUTINE(shield_soldier_choose_near_punch) {
    uint8_t roll = random8(g) & 0x0Fu;
    take_action(g, roll < 0x0Au ? 2u : roll < 0x0Cu ? 4u : 6u);
}

ROUTINE(shield_soldier_choose_near_air) {
    uint8_t roll = random8(g) & 0x0Fu;
    take_action(g, roll < 2u ? 2u : roll < 6u ? 4u : 6u);
}

ROUTINE(shield_soldier_choose_near_ground) {
    uint8_t roll = random8(g) & 0x0Fu;
    take_action(g, roll < 0x0Cu ? 4u : 6u);
}

ROUTINE(shield_soldier_guard) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: shield_soldier_guard_start(g); break;
    case 2u: shield_soldier_guard_wait(g); break;
    case 4u: shield_soldier_shield_lost(g); break;
    case 6u: shield_soldier_wait_shield(g); break;
    case 8u: shield_soldier_catch_shield(g); break;
    default: break;
    }
}

ROUTINE(shield_soldier_guard_start) {
    set_obj8(g, SOLDIER_HAS_SHIELD, 1u);
    set_obj8(g, SOLDIER_SHIELD_UP, 1u);
    g->x &= 0xFFu;
    start_anim(g, 8u);
    set_obj8(g, SOLDIER_TIMER, 0x3Cu);
    set_step(g, 2u);
    shield_soldier_guard_wait(g);
}

ROUTINE(shield_soldier_guard_wait) {
    if (obj8(g, SOLDIER_HAS_SHIELD) != 0u) {
        add_obj8(g, SOLDIER_TIMER, -1);
        if (obj8(g, SOLDIER_TIMER) == 0u) {
            set_phase(g, 0u);
        }
        return;
    }
    start_anim(g, 4u);
    set_step(g, 4u);
}

ROUTINE(shield_soldier_shield_lost) {
    step_anim(g);
    if (animation_done(g)) {
        start_anim(g, 5u);
        set_step(g, 6u);
    }
    shield_soldier_wait_shield(g);
}

ROUTINE(shield_soldier_wait_shield) {
    if (obj8(g, SOLDIER_HAS_SHIELD) != 0u) {
        start_anim(g, 7u);
        set_step(g, 8u);
        shield_soldier_catch_shield(g);
    }
}

ROUTINE(shield_soldier_catch_shield) {
    step_anim(g);
    if (animation_done(g)) {
        set_obj8(g, SOLDIER_HAS_SHIELD, 1u);
        set_phase(g, 0u);
    }
}

ROUTINE(shield_soldier_throw) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: shield_soldier_throw_start(g); break;
    case 2u: shield_soldier_throw_step(g); break;
    default: break;
    }
}

ROUTINE(shield_soldier_throw_start) {
    start_anim(g, 1u);
    set_obj8(g, SOLDIER_SHIELD_UP, 0u);
    set_step(g, 2u);
}

ROUTINE(shield_soldier_throw_step) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        return;
    }
    if (animation_done(g)) {
        set_phase(g, 2u);
        return;
    }
    play_sound_here(g, 0x3Bu);
    find_enemy_shot_slot(g);
    if (g->z) {
        set_a8(g, 0x20u);
        shield_soldier_set_up_part(g);
        set_obj8(g, SOLDIER_THREW, 1u);
    }
    g->x &= 0xFFu;
}

ROUTINE(shield_soldier_jump) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: shield_soldier_jump_start(g); break;
    case 2u: shield_soldier_jump_rise(g); break;
    case 4u: shield_soldier_jump_fall(g); break;
    case 6u: shield_soldier_jump_land(g); break;
    default: break;
    }
}

ROUTINE(shield_soldier_jump_start) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0507u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, SOLDIER_SHIELD_UP, 0u);
    start_anim(g, 3u);
    set_step(g, 2u);
}

ROUTINE(shield_soldier_jump_rise) {
    move_fall(g);
    if (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) {
        set_step(g, 4u);
    }
}

ROUTINE(shield_soldier_jump_fall) {
    move_fall(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        play_sound_here(g, 9u);
        start_anim(g, 2u);
        set_step(g, 6u);
    }
}

ROUTINE(shield_soldier_jump_land) {
    step_anim(g);
    if (animation_done(g)) {
        set_phase(g, 2u);
    }
}

ROUTINE(shield_soldier_destroyed) {
    remove_and_respawn(g);
}

ROUTINE(shield_soldier_stand_still) {
    restore_palette(g);
    start_anim(g, 4u);
    draw_on_screen(g);
}

ROUTINE(shield_soldier_set_up_part) {
    uint16_t part = g->x;
    set_ram8(g, part + OBJ_TYPE, (uint8_t)g->a);
    add_ram8(g, part + OBJ_ACTIVE, 1);
    set_ram8(g, part + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, part + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_ram8(g, part + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_ram16(g, part + SHIELD_OWNER, g->dp);
    g->x &= 0xFFu;
}
