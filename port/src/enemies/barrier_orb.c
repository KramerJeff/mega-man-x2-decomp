#include "helpers.h"

#define ORB_ATTR 0x33u
#define ORB_SAVED_HEALTH 0x34u
#define ORB_BARRIER 0x35u
#define ORB_TIMER 0x36u
#define ORB_SAFE_TIME 0x37u
#define ORB_LEFT_EDGE 0x38u
#define ORB_RIGHT_EDGE 0x3Au
#define ORB_BOXES 0x3Cu
#define ORB_BOX 0x3Du

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static void next_step(Game *g) {
    set_obj8(g, OBJ_STEP, 2u);
}

static void restore_attr(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, ORB_ATTR)));
}

static void leave(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
}

static void burst(Game *g) {
    int piece;
    spawn_explosion(g);
    for (piece = 9; piece >= 0; piece--) {
        g->x = (uint16_t)piece;
        set_a8(g, rom8(g, BARRIER_ORB_RUN_DATA + (uint32_t)piece));
        spawn_fragment_2b(g);
    }
    g->x = 0xFFu;
    set_a8(g, 5u);
    drop_random_item(g);
    leave(g);
}

static void touch_box(Game *g, uint32_t table) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)(g->a + table));
    hurt_player_on_touch(g);
    take_shot_hits(g);
}

ROUTINE(update_barrier_orb) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: barrier_orb_start(g); break;
    case 2u: barrier_orb_run(g); break;
    case 4u: barrier_orb_leave(g); break;
    case 6u: barrier_orb_held(g); break;
    default: break;
    }
}

ROUTINE(barrier_orb_start) {
    uint16_t range;
    uint16_t far_edge;
    bool mirrored;
    uint8_t attr;
    init_object(g);
    attr = (uint8_t)((obj8(g, OBJ_ATTR) & 0xBFu) | 0x30u);
    set_obj8(g, ORB_ATTR, attr);
    set_obj8(g, OBJ_ATTR, (uint8_t)(attr | (obj8(g, OBJ_PARAM) & 0x40u)));
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, ORB_BARRIER, 0u);
    set_obj8(g, ORB_SAFE_TIME, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    g->x = (uint8_t)((obj8(g, OBJ_PARAM) & 0x0Fu) * 2u);
    range = rom16(g, BARRIER_ORB_START_DATA + g->x);
    mirrored = (obj8(g, OBJ_ATTR) & 0x40u) != 0u;
    if (!mirrored) {
        range = (uint16_t)-range;
    }
    far_edge = (uint16_t)(range + obj16(g, OBJ_X));
    set_obj16(g, ORB_LEFT_EDGE, far_edge);
    set_obj16(g, ORB_RIGHT_EDGE, far_edge);
    set_obj16(g, mirrored ? ORB_LEFT_EDGE : ORB_RIGHT_EDGE, obj16(g, OBJ_X));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(barrier_orb_run) {
    check_far_off_screen(g);
    if (g->c) {
        leave(g);
        return;
    }
    restore_attr(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: barrier_orb_raise_barrier(g); break;
    case 2u: barrier_orb_patrol(g); break;
    case 4u: barrier_orb_turn(g); break;
    case 6u: barrier_orb_stunned(g); break;
    default: break;
    }
    barrier_orb_check_hits(g);
    set_obj8(g, OBJ_HEALTH, obj8(g, ORB_SAVED_HEALTH));
    set_obj8(g, OBJ_WEAKNESS, 1u);
    if (obj8(g, ORB_SAFE_TIME) != 0u) {
        add_obj8(g, ORB_SAFE_TIME, -1);
    } else {
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (!g->z) {
            if (g->n) {
                burst(g);
                return;
            }
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        }
    }
    draw_on_screen(g);
}

ROUTINE(barrier_orb_raise_barrier) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: barrier_orb_raise_start(g); break;
    case 2u: barrier_orb_raise_wait(g); break;
    default: break;
    }
}

ROUTINE(barrier_orb_raise_start) {
    start_anim(g, 1u);
    set_obj8(g, ORB_BARRIER, 2u);
    next_step(g);
}

ROUTINE(barrier_orb_raise_wait) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_phase(g, 2u);
    }
}

ROUTINE(barrier_orb_patrol) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: barrier_orb_patrol_start(g); break;
    case 2u: barrier_orb_patrol_move(g); break;
    default: break;
    }
    if (obj8(g, ORB_BARRIER) == 0u) {
        set_phase(g, 6u);
    }
}

ROUTINE(barrier_orb_patrol_start) {
    start_anim(g, 2u);
    set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_ATTR) & 0x40u) ? 0x0200u : 0xFE00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    next_step(g);
}

ROUTINE(barrier_orb_patrol_move) {
    bool turn;
    step_anim(g);
    move_object_x(g);
    if (obj8(g, OBJ_ATTR) & 0x40u) {
        turn = obj16(g, OBJ_X) >= obj16(g, ORB_RIGHT_EDGE);
    } else {
        turn = obj16(g, OBJ_X) < obj16(g, ORB_LEFT_EDGE);
    }
    if (turn) {
        set_phase(g, 4u);
    }
}

ROUTINE(barrier_orb_turn) {
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, ORB_TIMER, 4u);
        start_anim(g, 4u);
        next_step(g);
        return;
    }
    step_anim(g);
    add_obj8(g, ORB_TIMER, -1);
    if (obj8(g, ORB_TIMER) == 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) ^ 0x40u));
        set_phase(g, 2u);
    }
}

ROUTINE(barrier_orb_stunned) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: barrier_orb_stunned_start(g); break;
    case 2u: barrier_orb_stunned_wait(g); break;
    case 4u: barrier_orb_recover(g); break;
    default: break;
    }
}

ROUTINE(barrier_orb_stunned_start) {
    start_anim(g, 3u);
    set_obj8(g, ORB_TIMER, 0x1Eu);
    next_step(g);
}

ROUTINE(barrier_orb_stunned_wait) {
    add_obj8(g, ORB_TIMER, -1);
    if (obj8(g, ORB_TIMER) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(barrier_orb_recover) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_phase(g, 0u);
    }
}

ROUTINE(barrier_orb_leave) {
    remove_and_respawn(g);
}

ROUTINE(barrier_orb_held) {
    start_anim(g, 0u);
    restore_attr(g);
    draw_on_screen(g);
}

ROUTINE(barrier_orb_check_hits) {
    set_obj8(g, ORB_SAVED_HEALTH, obj8(g, OBJ_HEALTH));
    set_obj8(g, OBJ_HEALTH, 1u);
    g->x = obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu;
    set_a8(g, rom8(g, BARRIER_ORB_CHECK_HITS_DATA + g->x));
    set_obj8(g, ORB_BOXES, (uint8_t)g->a);
    barrier_orb_box_offset(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)(g->a + BARRIER_ORB_CHECK_HITS_DATA_3));
    set_obj8(g, OBJ_WEAKNESS, 0u);
    hurt_player_on_touch(g);
    take_shot_hits(g);
    barrier_orb_next_box(g);
    touch_box(g, BARRIER_ORB_CHECK_HITS_DATA_2);
    set_obj8(g, ORB_BOXES, (uint8_t)(obj8(g, ORB_BOXES) >> 2));
    if (obj8(g, ORB_BARRIER) != 0u) {
        set_a8(g, obj8(g, ORB_BOXES));
        barrier_orb_box_offset(g);
        if (!g->z) {
            set_obj16(g, OBJ_HITBOX, (uint16_t)(g->a + BARRIER_ORB_CHECK_HITS_DATA_5));
            set_obj8(g, OBJ_WEAKNESS, 0x0Cu);
            hurt_player_on_touch(g);
            take_shot_hits(g);
            if (!g->z) {
                play_sound_here(g, 0x2Cu);
                set_obj8(g, ORB_BARRIER, 0u);
                set_obj8(g, ORB_SAFE_TIME, 0x10u);
                return;
            }
        }
    }
    barrier_orb_next_box(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)(g->a + BARRIER_ORB_CHECK_HITS_DATA_4));
}

ROUTINE(barrier_orb_next_box) {
    set_a8(g, (uint8_t)(obj8(g, ORB_BOXES) >> 2));
    set_obj8(g, ORB_BOXES, (uint8_t)g->a);
    barrier_orb_box_offset(g);
}

ROUTINE(barrier_orb_box_offset) {
    uint8_t box = (uint8_t)g->a & 3u;
    set_obj8(g, ORB_BOX, box);
    g->a = (uint16_t)(box * 5u);
    g->z = g->a == 0u;
}
