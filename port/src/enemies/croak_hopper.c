#include "helpers.h"

#define HOPPER_TIMER 0x34u
#define HOPPER_COUNT 0x35u
#define HOPPER_ATTR 0x33u
#define HOPPER_BABY 0x37u
#define HOPPER_HOME_X 0x39u
#define HOPPER_ODDS 0x3Bu
#define HOPPER_SCENE 0x3Eu
#define HOPPER_GUARDED 0x3Fu
#define BABY_REPORT 0x3Au
#define BABY_ORDER 0x3Bu
#define BABY_HIDDEN 0x3Cu
#define MIRRORED 0x40u
#define GONE 0xFFu

static uint8_t baby8(Game *g, uint32_t field) {
    return mem8(g, 0x060000u + g->x + field);
}

static void set_baby8(Game *g, uint32_t field, uint8_t value) {
    uint16_t at = (uint16_t)(g->x + field);
    if (at < 0x2000u) {
        set_ram8(g, at, value);
    }
}

static uint16_t hold_baby(Game *g) {
    g->x = obj16(g, HOPPER_BABY);
    return g->x;
}

static void forget_baby(Game *g) {
    set_obj8(g, HOPPER_BABY, 0u);
    set_obj8(g, HOPPER_BABY + 1u, 0u);
}

static void next_choice(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

static void destroyed_next(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(update_croak_hopper) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: croak_hopper_start(g); break;
    case 2u: croak_hopper_run(g); break;
    case 4u: croak_hopper_destroyed(g); break;
    default: break;
    }
}

ROUTINE(croak_hopper_start) {
    if (ram8(g, WRAM_SCENE_VARS) == 2u) {
        remove_and_respawn(g);
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_HEALTH, 0x0Cu);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, HOPPER_ATTR, obj8(g, OBJ_ATTR));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, HOPPER_HOME_X, obj16(g, OBJ_X));
    set_obj16(g, HOPPER_ODDS, (uint16_t)CROAK_HOPPER_START_DATA);
    set_obj16(g, HOPPER_BABY, 0u);
    start_anim(g, 0u);
    set_obj8(g, HOPPER_GUARDED, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

static void act(Game *g) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: croak_hopper_spawn_baby(g); break;
    case 0x02u: croak_hopper_choose(g); break;
    case 0x04u: croak_hopper_rest(g); break;
    case 0x06u: croak_hopper_baby_hop(g); break;
    case 0x08u: croak_hopper_hop(g); break;
    case 0x0Au: croak_hopper_spit(g); break;
    case 0x0Cu: croak_hopper_lunge(g); break;
    case 0x0Eu: croak_hopper_overheat(g); break;
    default: break;
    }
}

static void burst(Game *g) {
    spawn_explosion(g);
    set_a8(g, 0u);
    drop_random_item(g);
    if (hold_baby(g) != 0u && baby8(g, OBJ_STATE) == 2u && baby8(g, OBJ_SUB_STATE) == 0u) {
        set_baby8(g, BABY_ORDER, 4u);
        forget_baby(g);
    }
}

ROUTINE(croak_hopper_run) {
    check_far_off_screen(g);
    if (g->c) {
        destroyed_next(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, HOPPER_ATTR)));
    act(g);
    step_anim(g);
    croak_hopper_take_hits(g);
    if (!g->z) {
        if (g->n) {
            burst(g);
            destroyed_next(g);
            return;
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

ROUTINE(croak_hopper_spawn_baby) {
    find_enemy_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        return;
    }
    set_obj16(g, HOPPER_BABY, g->x);
    add_ram8(g, (uint16_t)(g->x + OBJ_ACTIVE), 1);
    set_ram8(g, (uint16_t)(g->x + OBJ_TYPE), 0x18u);
    set_ram8(g, (uint16_t)(g->x + OBJ_PARAM), 0u);
    set_ram8(g, (uint16_t)(g->x + BABY_HIDDEN), 0xFFu);
    set_ram8(g, (uint16_t)(g->x + OBJ_STATE), 0u);
    set_ram16(g, (uint16_t)(g->x + OBJ_SUB_STATE), 0u);
    set_ram16(g, (uint16_t)(g->x + OBJ_X), obj16(g, OBJ_X));
    set_ram16(g, (uint16_t)(g->x + OBJ_Y), obj16(g, OBJ_Y));
    set_ram16(g, (uint16_t)(g->x + HOPPER_BABY), g->dp);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

static uint16_t distance(uint16_t difference) {
    return (difference & 0x8000u) ? (uint16_t)-difference : difference;
}

static void pick_at_random(Game *g) {
    for (;;) {
        random(g);
        g->y = (uint8_t)((g->a >> 4) & 0x0Fu);
        uint8_t pick = mem8(g, 0x060000u + obj16(g, HOPPER_ODDS) + g->y);
        set_obj8(g, OBJ_SUB_STATE, pick);
        if (obj16(g, HOPPER_BABY) != 0u || pick >= 8u) {
            return;
        }
    }
}

static void choose_next(Game *g) {
    uint8_t scene = ram8(g, WRAM_SCENE_VARS);
    if (obj8(g, OBJ_PARAM) == 0u || scene == 1u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        return;
    }
    if (scene == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
        return;
    }
    if (distance((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X))) < 0x40u && distance((uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y))) < 0x30u) {
        bool astray = distance((uint16_t)(obj16(g, HOPPER_HOME_X) - obj16(g, OBJ_X))) >= 0x80u;
        set_obj8(g, OBJ_SUB_STATE, astray ? 0x08u : 0x0Cu);
        return;
    }
    pick_at_random(g);
}

ROUTINE(croak_hopper_choose) {
    choose_next(g);
    hold_baby(g);
    set_baby8(g, BABY_HIDDEN, 0u);
    g->x &= 0xFFu;
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(croak_hopper_rest) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        set_obj8(g, HOPPER_GUARDED, 1u);
        hold_baby(g);
        set_baby8(g, BABY_HIDDEN, 0xFFu);
        set_baby8(g, BABY_ORDER, 1u);
        g->x &= 0xFFu;
        random(g);
        set_obj8(g, HOPPER_COUNT, (uint8_t)((ram8(g, WRAM_RANDOM_SEED) & 3u) + 1u));
        start_anim(g, 0u);
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        return;
    }
    add_obj8(g, HOPPER_COUNT, -1);
    if (obj8(g, HOPPER_COUNT) != 0u) {
        start_anim(g, 0u);
        return;
    }
    set_obj16(g, HOPPER_ODDS, 0xC4CBu);
    next_choice(g);
}

ROUTINE(croak_hopper_baby_hop) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: croak_hopper_baby_hop_begin(g); break;
    case 2u: croak_hopper_wait_baby_drop(g); break;
    case 4u: croak_hopper_wait_baby_land(g); break;
    case 6u: croak_hopper_baby_hop_end(g); break;
    default: break;
    }
}

ROUTINE(croak_hopper_baby_hop_begin) {
    set_obj8(g, HOPPER_GUARDED, 0u);
    hold_baby(g);
    set_baby8(g, BABY_ORDER, 2u);
    g->x &= 0xFFu;
    croak_hopper_face_player(g);
    start_anim(g, 4u);
    set_obj8(g, OBJ_STEP, 2u);
}

static void lose_baby(Game *g) {
    forget_baby(g);
    next_choice(g);
}

ROUTINE(croak_hopper_wait_baby_drop) {
    hold_baby(g);
    uint8_t report = baby8(g, BABY_REPORT);
    if (report == GONE) {
        lose_baby(g);
    } else if (report == 6u) {
        start_anim(g, 5u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(croak_hopper_wait_baby_land) {
    hold_baby(g);
    uint8_t report = baby8(g, BABY_REPORT);
    if (report == 8u) {
        set_obj8(g, HOPPER_GUARDED, 1u);
        set_obj8(g, OBJ_STEP, 6u);
    } else if (report == GONE) {
        lose_baby(g);
    }
}

static void rest_after_frames(Game *g) {
    set_obj16(g, HOPPER_ODDS, (uint16_t)CROAK_HOPPER_START_DATA);
    next_choice(g);
}

ROUTINE(croak_hopper_baby_hop_end) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        rest_after_frames(g);
    }
}

ROUTINE(croak_hopper_hop) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: croak_hopper_hop_begin(g); break;
    case 2u: croak_hopper_wait_frame(g); break;
    case 4u: croak_hopper_hop_air(g); break;
    case 6u: croak_hopper_hop_land(g); break;
    default: break;
    }
}

static void take_baby_along(Game *g) {
    set_obj8(g, HOPPER_GUARDED, 0u);
    if (hold_baby(g) != 0u) {
        set_baby8(g, BABY_ORDER, 1u);
        set_obj8(g, HOPPER_GUARDED, 1u);
    }
}

ROUTINE(croak_hopper_hop_begin) {
    take_baby_along(g);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    g->x &= 0xFFu;
    croak_hopper_face_player(g);
    uint16_t edge = (uint16_t)(obj16(g, HOPPER_HOME_X) - 0x80u);
    if (edge >= obj16(g, OBJ_X)) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | MIRRORED));
    } else if ((uint16_t)(edge + 0x100u) < obj16(g, OBJ_X)) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRRORED));
    }
    set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_ATTR) & MIRRORED) ? 0x0180u : 0xFE80u);
    set_obj16(g, OBJ_Y_SPEED, 0x0300u);
    start_anim(g, 6u);
    set_obj8(g, OBJ_STEP, 2u);
}

static uint8_t fly(Game *g) {
    move_brake_both(g);
    collide_terrain(g);
    uint8_t touch = obj8(g, OBJ_TERRAIN_TOUCH);
    if (touch & 3u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
    return touch;
}

ROUTINE(croak_hopper_hop_air) {
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    if (fly(g) & 4u) {
        start_anim(g, 7u);
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(croak_hopper_hop_land) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        rest_after_frames(g);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(croak_hopper_spit) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: croak_hopper_spit_begin(g); break;
    case 2u: croak_hopper_spit_wait(g); break;
    case 4u: croak_hopper_spit_fire(g); break;
    case 6u: croak_hopper_spit_end(g); break;
    default: break;
    }
}

ROUTINE(croak_hopper_spit_begin) {
    take_baby_along(g);
    g->x &= 0xFFu;
    croak_hopper_face_player(g);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    uint8_t animation = 8u;
    if (hold_baby(g) != 0u) {
        set_baby8(g, BABY_HIDDEN, 1u);
        animation = 0x0Au;
    }
    g->x &= 0xFFu;
    start_anim(g, animation);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(croak_hopper_spit_wait) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu) {
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(croak_hopper_spit_fire) {
    for (int shot = 8; shot >= 0; shot -= 4) {
        g->y = (uint16_t)shot;
        find_enemy_shot_slot(g);
        if (!g->z) {
            continue;
        }
        uint16_t slot = g->x;
        uint16_t speed = mem16(g, CROAK_HOPPER_SPIT_FIRE_X_SPEED + (uint32_t)shot);
        set_ram16(g, (uint16_t)(slot + OBJ_X), obj16(g, OBJ_X));
        set_ram16(g, (uint16_t)(slot + OBJ_Y), (uint16_t)(obj16(g, OBJ_Y) - 0x0Au));
        set_ram16(g, (uint16_t)(slot + OBJ_X_SPEED), speed);
        if (!(obj8(g, OBJ_ATTR) & MIRRORED)) {
            set_ram16(g, (uint16_t)(slot + OBJ_X_SPEED), (uint16_t)-speed);
        }
        set_ram16(g, (uint16_t)(slot + OBJ_Y_SPEED), mem16(g, CROAK_HOPPER_SPIT_FIRE_Y_SPEED + (uint32_t)shot));
        set_ram16(g, (uint16_t)(slot + OBJ_SUB_STATE), 0u);
        add_ram8(g, (uint16_t)(slot + OBJ_ACTIVE), 1);
        set_ram8(g, (uint16_t)(slot + OBJ_TYPE), 5u);
        set_ram8(g, (uint16_t)(slot + OBJ_STATE), 0u);
        set_ram8(g, (uint16_t)(slot + OBJ_ATTR), obj8(g, OBJ_ATTR));
        set_ram8(g, (uint16_t)(slot + OBJ_TILE_BASE), obj8(g, OBJ_TILE_BASE));
    }
    g->y = 0xFCu;
    g->x &= 0xFFu;
    play_sound_here(g, 0x2Eu);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(croak_hopper_spit_end) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        rest_after_frames(g);
    }
}

ROUTINE(croak_hopper_lunge) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x00u: croak_hopper_lunge_begin(g); break;
    case 0x02u: croak_hopper_lunge_wait(g); break;
    case 0x04u: croak_hopper_wait_frame(g); break;
    case 0x06u: croak_hopper_lunge_air(g); break;
    case 0x08u: croak_hopper_lunge_land(g); break;
    case 0x0Au: croak_hopper_lunge_wait_baby(g); break;
    default: break;
    }
}

ROUTINE(croak_hopper_lunge_begin) {
    start_anim(g, 4u);
    croak_hopper_face_player(g);
    if (hold_baby(g) != 0u) {
        set_baby8(g, BABY_ORDER, 3u);
        set_baby8(g, BABY_HIDDEN, 0u);
        set_obj8(g, HOPPER_GUARDED, 0u);
    }
    g->x &= 0xFFu;
    set_obj8(g, HOPPER_TIMER, 4u);
    set_obj8(g, HOPPER_COUNT, 2u);
    set_obj8(g, HOPPER_SCENE, ram8(g, WRAM_SCENE_VARS));
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(croak_hopper_lunge_wait) {
    add_obj8(g, HOPPER_TIMER, -1);
    if (obj8(g, HOPPER_TIMER) != 0u) {
        return;
    }
    set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_ATTR) & MIRRORED) ? 0x02A0u : 0xFD60u);
    set_obj16(g, OBJ_Y_SPEED, 0x0200u);
    start_anim(g, 6u);
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(croak_hopper_lunge_air) {
    if (fly(g) & 4u) {
        start_anim(g, 7u);
        set_obj8(g, OBJ_STEP, 8u);
    }
}

ROUTINE(croak_hopper_lunge_land) {
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        return;
    }
    add_obj8(g, HOPPER_COUNT, -1);
    if (obj8(g, HOPPER_COUNT) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0200u);
        start_anim(g, 6u);
        set_obj8(g, OBJ_STEP, 4u);
        return;
    }
    set_obj8(g, OBJ_STEP, 0x0Au);
}

ROUTINE(croak_hopper_lunge_wait_baby) {
    uint8_t report = hold_baby(g) != 0u ? baby8(g, BABY_REPORT) : 8u;
    if (report == GONE) {
        set_obj8(g, HOPPER_GUARDED, 0u);
        forget_baby(g);
    } else if (report == 8u) {
        set_obj8(g, HOPPER_GUARDED, 1u);
    } else {
        return;
    }
    g->x = (uint16_t)CROAK_HOPPER_START_DATA;
    rest_after_frames(g);
}

ROUTINE(croak_hopper_wait_frame) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 1u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
    }
}

static void smoke(Game *g) {
    if (ram8(g, WRAM_FRAME_COUNTER) & 7u) {
        return;
    }
    find_effect_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        return;
    }
    uint16_t slot = g->x;
    add_ram8(g, (uint16_t)(slot + OBJ_ACTIVE), 1);
    set_ram8(g, (uint16_t)(slot + OBJ_TYPE), 0x10u);
    set_ram8(g, (uint16_t)(slot + OBJ_STATE), 0u);
    set_ram8(g, (uint16_t)(slot + OBJ_SUB_STATE), 0x10u);
    set_ram8(g, (uint16_t)(slot + OBJ_STEP), 0u);
    set_ram8(g, (uint16_t)(slot + OBJ_PARAM), 0x14u);
    set_ram8(g, (uint16_t)(slot + OBJ_ATTR), 0x34u);
    random(g);
    set_ram16(g, (uint16_t)(slot + OBJ_X), (uint16_t)((ram16(g, WRAM_RANDOM_SEED) & 0x0Fu) - 8u + obj16(g, OBJ_X)));
    random(g);
    set_ram16(g, (uint16_t)(slot + OBJ_Y), (uint16_t)((g->a & 0x1Fu) - 0x10u + obj16(g, OBJ_Y)));
    set_ram16(g, (uint16_t)(slot + OBJ_X_SPEED), 0u);
    set_ram16(g, (uint16_t)(slot + OBJ_Y_SPEED), 0x0100u);
}

ROUTINE(croak_hopper_overheat) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        set_obj8(g, HOPPER_TIMER, 0xB4u);
        set_obj8(g, HOPPER_GUARDED, 0u);
        uint8_t animation = 0x0Bu;
        if (obj16(g, HOPPER_BABY) != 0u) {
            set_obj8(g, HOPPER_GUARDED, 1u);
            animation = 0x0Cu;
        }
        start_anim(g, animation);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    add_obj8(g, HOPPER_TIMER, -1);
    if (obj8(g, HOPPER_TIMER) != 0u) {
        smoke(g);
        return;
    }
    spawn_explosion(g);
    destroyed_next(g);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(croak_hopper_destroyed) {
    if (hold_baby(g) != 0u) {
        set_baby8(g, BABY_ORDER, 4u);
    }
    g->x &= 0xFFu;
    remove_and_respawn(g);
}

ROUTINE(croak_hopper_take_hits) {
    uint32_t box = obj8(g, HOPPER_GUARDED) != 0u ? CROAK_HOPPER_TAKE_HITS_HITBOX : CROAK_HOPPER_TAKE_HITS_DATA;
    set_obj16(g, OBJ_HITBOX, (uint16_t)box);
    take_shot_hits(g);
}

ROUTINE(croak_hopper_face_player) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRRORED));
    if (ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X)) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | MIRRORED));
    }
}
