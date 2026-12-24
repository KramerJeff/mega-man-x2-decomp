#include "helpers.h"

#define FLYER_HOME_X OBJ_TILE_SET
#define FLYER_ATTR 0x33u
#define FLYER_DRIFT_TIME 0x34u
#define FLYER_STOP_Y 0x35u
#define FLYER_HIT_PLAYER 0x37u
#define FLYER_COUNTER 0x38u
#define FLYER_ARMS_OPEN 0x39u
#define FLYER_BOB_CENTRE 0x3Au
#define FLYER_BOB_STATE 0x3Cu
#define FLYER_TOP 0x3Du
#define FLYERS_ALIVE (WRAM_SCENE_VARS + 14u)

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static void next_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static void set_low_ram(Game *g, uint16_t at, uint8_t value) {
    if (at < 0x2000u) {
        set_ram8(g, at, value);
    }
}

ROUTINE(update_claw_flyer) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: claw_flyer_start(g); break;
    case 2u: claw_flyer_run(g); break;
    case 4u: claw_flyer_destroyed(g); break;
    case 6u: claw_flyer_draw_only(g); break;
    default: break;
    }
}

ROUTINE(claw_flyer_start) {
    uint8_t alive;
    if (obj8(g, OBJ_PARAM) == 0u) {
        alive = ram8(g, FLYERS_ALIVE);
        if (alive >= 3u) {
            remove_and_respawn(g);
            return;
        }
        set_ram8(g, FLYERS_ALIVE, (uint8_t)(alive + 1u));
    }
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, FLYER_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    start_anim(g, 0u);
    set_obj16(g, FLYER_HOME_X, obj16(g, OBJ_X));
    set_obj16(g, FLYER_TOP, 0u);
    set_obj8(g, FLYER_HIT_PLAYER, 0u);
    set_obj8(g, FLYER_ARMS_OPEN, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_phase(g, 0u);
    draw_on_screen(g);
}

static void be_destroyed(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(claw_flyer_run) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, FLYER_ATTR)));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: claw_flyer_spawn_top(g); break;
    case 2u: claw_flyer_descend(g); break;
    case 4u: claw_flyer_dive(g); break;
    case 6u: claw_flyer_after_hit(g); break;
    case 8u: claw_flyer_drift(g); break;
    default: break;
    }
    step_anim(g);
    draw_on_screen(g);
    check_far_off_screen(g);
    if (g->c) {
        be_destroyed(g, 2u);
        return;
    }
    claw_flyer_take_hits(g);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, FLYER_COUNTER, 6u);
            be_destroyed(g, 0u);
            return;
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    claw_flyer_hurt_player(g);
    if (!g->z) {
        set_obj8(g, FLYER_HIT_PLAYER, 1u);
    }
}

ROUTINE(claw_flyer_pause_unused) {
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(claw_flyer_spawn_top) {
    uint16_t top;
    find_effect_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        return;
    }
    top = g->x;
    set_obj16(g, FLYER_TOP, top);
    set_ram16(g, top + OBJ_X_SPEED, g->dp);
    set_ram16(g, top + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, top + OBJ_Y, obj16(g, OBJ_Y));
    set_ram8(g, top + OBJ_TYPE, 8u);
    set_ram8(g, top + OBJ_ACTIVE, 1u);
    set_ram8(g, top + OBJ_STATE, 0u);
    set_ram8(g, top + OBJ_SUB_STATE, 0u);
    set_ram8(g, top + OBJ_STEP, 0u);
    set_ram8(g, top + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_ram8(g, top + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    g->x &= 0xFFu;
    set_phase(g, 2u);
}

ROUTINE(claw_flyer_descend) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: claw_flyer_descend_begin(g); break;
    case 2u: claw_flyer_descend_wait(g); break;
    case 4u: claw_flyer_descend_step(g); break;
    default: break;
    }
}

ROUTINE(claw_flyer_descend_begin) {
    set_obj16(g, FLYER_STOP_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) - 0x40u));
    set_obj16(g, OBJ_Y_SPEED, 0x0100u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, FLYER_ARMS_OPEN, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    start_anim(g, 0u);
    next_step(g, 2u);
}

ROUTINE(claw_flyer_descend_wait) {
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        set_obj8(g, FLYER_BOB_STATE, 0u);
        next_step(g, 4u);
    }
}

ROUTINE(claw_flyer_descend_step) {
    if (obj16(g, OBJ_Y) >= obj16(g, FLYER_STOP_Y)) {
        move_object_y(g);
        claw_flyer_collide(g);
        if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u)) {
            return;
        }
    }
    set_phase(g, 4u);
}

ROUTINE(claw_flyer_dive) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: claw_flyer_dive_begin(g); break;
    case 2u: claw_flyer_dive_aim(g); break;
    case 4u: claw_flyer_dive_step(g); break;
    default: break;
    }
}

ROUTINE(claw_flyer_dive_begin) {
    set_obj8(g, FLYER_HIT_PLAYER, 0u);
    start_anim(g, 1u);
    set_obj8(g, FLYER_BOB_STATE, 0u);
    next_step(g, 2u);
}

ROUTINE(claw_flyer_dive_aim) {
    claw_flyer_bob(g);
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        return;
    }
    set_ram16(g, 0x0000u, ram16(g, WRAM_PLAYER_X));
    set_ram16(g, 0x0002u, ram16(g, WRAM_PLAYER_Y));
    set_ram16(g, 0x0004u, obj16(g, OBJ_X));
    set_ram16(g, 0x0006u, obj16(g, OBJ_Y));
    set_ram16(g, 0x0008u, 0x0680u);
    aim_lob(g);
    set_obj16(g, OBJ_X_SPEED, ram16(g, 0x0000u));
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)-ram16(g, 0x0002u));
    claw_flyer_turn_to_home(g);
    add_obj8(g, FLYER_ARMS_OPEN, 1);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    next_step(g, 4u);
}

static bool dive_over(Game *g) {
    uint16_t below;
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u) {
        return true;
    }
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    }
    if (obj16(g, OBJ_Y_SPEED) & 0x8000u) {
        return false;
    }
    below = (uint16_t)(ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y) - 1u);
    return !(below & 0x8000u) && below >= 0x40u;
}

ROUTINE(claw_flyer_dive_step) {
    move_rise(g);
    claw_flyer_collide(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
    if (dive_over(g)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        if (obj8(g, FLYER_HIT_PLAYER) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 8u);
        }
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(claw_flyer_after_hit) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        set_obj8(g, FLYER_COUNTER, 2u);
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, FLYER_BOB_STATE, 0u);
        start_anim(g, 3u);
        return;
    }
    claw_flyer_bob(g);
    claw_flyer_collide(g);
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        return;
    }
    add_obj8(g, FLYER_COUNTER, -1);
    if (obj8(g, FLYER_COUNTER) == 0u) {
        set_phase(g, 8u);
    }
}

ROUTINE(claw_flyer_drift) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: claw_flyer_drift_begin(g); break;
    case 2u: claw_flyer_drift_choose_side(g); break;
    case 4u: claw_flyer_drift_step(g); break;
    default: break;
    }
}

ROUTINE(claw_flyer_drift_begin) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)CLAW_FLYER_DRIFT_BEGIN_HITBOX);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    start_anim(g, 2u);
    set_obj8(g, FLYER_BOB_STATE, 0u);
    next_step(g, 2u);
}

ROUTINE(claw_flyer_drift_choose_side) {
    uint16_t from_home;
    bool right;
    claw_flyer_bob(g);
    claw_flyer_collide(g);
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        return;
    }
    set_obj8(g, FLYER_ARMS_OPEN, 0u);
    random(g);
    g->a &= 0x0010u;
    from_home = (uint16_t)(obj16(g, OBJ_X) - obj16(g, FLYER_HOME_X));
    if (g->a != 0u) {
        right = (from_home & 0x8000u) || from_home < 0x0180u;
    } else {
        right = (from_home & 0x8000u) && from_home < 0xFE80u;
    }
    set_obj16(g, OBJ_X_SPEED, right ? 0x0040u : 0xFFC0u);
    start_anim(g, 0u);
    set_obj8(g, FLYER_DRIFT_TIME, (uint8_t)((ram8(g, WRAM_RANDOM_SEED) & 0x7Fu) + 0x10u));
    next_step(g, 4u);
}

ROUTINE(claw_flyer_drift_step) {
    claw_flyer_bob(g);
    claw_flyer_collide(g);
    add_obj8(g, FLYER_DRIFT_TIME, -1);
    if (obj8(g, FLYER_DRIFT_TIME) == 0u) {
        set_phase(g, 4u);
    }
}

static void throw_piece(Game *g) {
    uint16_t piece;
    uint8_t number;
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    piece = g->x;
    add_ram8(g, piece + OBJ_ACTIVE, 1);
    set_ram8(g, piece + OBJ_TYPE, 0x2Bu);
    number = obj8(g, FLYER_COUNTER);
    set_ram8(g, piece + OBJ_PARAM, (uint8_t)((number >> 1) | 0x80u));
    set_ram16(g, piece + OBJ_SPAWN_FLAG, 0u);
    set_ram16(g, piece + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, piece + OBJ_Y, obj16(g, OBJ_Y));
    set_ram8(g, piece + OBJ_ATTR, (uint8_t)((rom8(g, CLAW_FLYER_DESTROYED_DATA + number) | obj8(g, OBJ_ATTR)) & 0xF1u));
    g->y = piece;
}

ROUTINE(claw_flyer_destroyed) {
    uint16_t top;
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        for (;;) {
            add_obj8(g, FLYER_COUNTER, -1);
            if (obj8(g, FLYER_COUNTER) == 0u) {
                break;
            }
            throw_piece(g);
        }
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_a8(g, 2u);
        drop_random_item(g);
        spawn_explosion(g);
        play_sound_here(g, 0x23u);
        return;
    }
    top = obj16(g, FLYER_TOP);
    if (top != 0u) {
        set_low_ram(g, (uint16_t)(top + OBJ_SUB_STATE), 2u);
        set_low_ram(g, (uint16_t)(top + OBJ_STEP), 0u);
    }
    g->x = top & 0xFFu;
    if (ram8(g, FLYERS_ALIVE) != 0u) {
        add_ram8(g, FLYERS_ALIVE, -1);
    }
    if (obj8(g, OBJ_PARAM) == 0u) {
        remove_and_respawn(g);
    } else {
        remove_object(g);
    }
}

ROUTINE(claw_flyer_draw_only) {
    set_obj8(g, OBJ_ATTR, obj8(g, FLYER_ATTR));
    draw_on_screen(g);
}

ROUTINE(claw_flyer_take_hits) {
    g->a = obj8(g, FLYER_ARMS_OPEN);
    if (g->a == 0u) {
        g->a = (uint16_t)CLAW_FLYER_DRIFT_BEGIN_HITBOX;
        claw_flyer_take_hits_box(g);
        return;
    }
    g->a = (uint16_t)CLAW_FLYER_TAKE_HITS_DATA;
    claw_flyer_take_hits_box(g);
    if (g->z) {
        g->a = (uint16_t)CLAW_FLYER_TAKE_HITS_DATA_2;
        claw_flyer_take_hits_box(g);
    }
}

ROUTINE(claw_flyer_take_hits_box) {
    set_obj16(g, OBJ_HITBOX, g->a);
    take_shot_hits(g);
}

ROUTINE(claw_flyer_hurt_player) {
    g->a = obj8(g, FLYER_ARMS_OPEN);
    if (g->a == 0u) {
        g->a = (uint16_t)CLAW_FLYER_DRIFT_BEGIN_HITBOX;
        claw_flyer_hurt_player_box(g);
        return;
    }
    g->a = (uint16_t)CLAW_FLYER_TAKE_HITS_DATA;
    claw_flyer_hurt_player_box(g);
    if (g->z) {
        g->a = (uint16_t)CLAW_FLYER_TAKE_HITS_DATA_2;
        claw_flyer_hurt_player_box(g);
    }
}

ROUTINE(claw_flyer_hurt_player_box) {
    set_obj16(g, OBJ_HITBOX, g->a);
    hurt_player_on_touch(g);
}

ROUTINE(claw_flyer_collide) {
    g->a = obj8(g, FLYER_ARMS_OPEN);
    g->a = (uint16_t)(g->a == 0u ? CLAW_FLYER_DRIFT_BEGIN_HITBOX : CLAW_FLYER_TAKE_HITS_DATA_2);
    claw_flyer_collide_box(g);
}

ROUTINE(claw_flyer_collide_box) {
    set_obj16(g, OBJ_HITBOX, g->a);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    collide_terrain(g);
}

ROUTINE(claw_flyer_bob) {
    g->x = obj8(g, FLYER_BOB_STATE);
    switch (g->x) {
    case 0u: claw_flyer_bob_begin(g); break;
    case 2u: claw_flyer_bob_step(g); break;
    default: break;
    }
}

ROUTINE(claw_flyer_bob_begin) {
    set_obj16(g, FLYER_BOB_CENTRE, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_Y_SPEED, 0x0180u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, FLYER_BOB_STATE, 2u);
}

ROUTINE(claw_flyer_bob_step) {
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u) {
        add_obj16(g, FLYER_BOB_CENTRE, 1);
    } else if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        add_obj16(g, FLYER_BOB_CENTRE, -1);
    }
    add_obj16(g, OBJ_Y_SPEED, ((uint16_t)(obj16(g, FLYER_BOB_CENTRE) - obj16(g, OBJ_Y)) & 0x8000u) ? 0x20 : -0x20);
    move_object(g);
}

ROUTINE(claw_flyer_turn_to_home) {
    uint16_t from_home = (uint16_t)(obj16(g, OBJ_X) - obj16(g, FLYER_HOME_X));
    bool heading_left = (obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u;
    bool turn;
    if (from_home & 0x8000u) {
        turn = from_home < 0xFE80u && heading_left;
    } else {
        turn = from_home >= 0x0180u && !heading_left;
    }
    if (turn) {
        set_obj16(g, OBJ_X_SPEED, (uint16_t)-obj16(g, OBJ_X_SPEED));
    }
}
