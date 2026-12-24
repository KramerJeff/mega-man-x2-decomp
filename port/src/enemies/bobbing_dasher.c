#include "helpers.h"

#define DASHER_SAFE 0x33u
#define DASHER_TURN_TIMER 0x34u
#define DASHER_PALETTE 0x35u
#define DASHER_MIDDLE 0x36u
#define DASHER_SAVED_STEP 0x38u
#define DASHER_SAVED_PHASE 0x39u
#define DASHER_TIMER 0x3Au
#define FACING_RIGHT 0x40u

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static void next_step(Game *g) {
    set_obj8(g, OBJ_STEP, 2u);
}

static void next_phase(Game *g, uint8_t anim, uint8_t phase) {
    start_anim(g, anim);
    set_phase(g, phase);
}

static void set_speed_by_facing(Game *g, uint16_t right, uint16_t left) {
    set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_ATTR) & FACING_RIGHT) ? right : left);
}

ROUTINE(update_bobbing_dasher) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, DASHER_PALETTE)));
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: bobbing_dasher_start(g); break;
    case 2u: bobbing_dasher_bob(g); break;
    case 4u: bobbing_dasher_dash(g); break;
    case 6u: bobbing_dasher_nothing(g); break;
    default: break;
    }
    if (obj8(g, OBJ_STATE) != 6u) {
        check_far_off_screen(g);
        if (g->c) {
            remove_and_respawn(g);
            return;
        }
        take_shot_hits(g);
        if (!g->z) {
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
            if ((obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
                spawn_explosion(g);
                set_a8(g, 5u);
                drop_random_item(g);
                remove_and_respawn(g);
                return;
            }
        }
        if (obj8(g, DASHER_SAFE) == 0u) {
            hurt_player_on_touch(g);
        }
    }
    draw_on_screen(g);
}

ROUTINE(bobbing_dasher_start) {
    uint8_t attr;
    init_object(g);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_Y_ACCEL, 0x80u);
    attr = (uint8_t)(obj8(g, OBJ_PARAM) | obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, DASHER_PALETTE, attr & 0x0Eu);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, DASHER_SAFE, 0u);
    set_obj8(g, DASHER_TURN_TIMER, 1u);
    set_obj8(g, DASHER_TIMER, 1u);
    set_obj8(g, OBJ_Y_SUB, 0u);
    set_speed_by_facing(g, 0x0080u, 0xFF80u);
    set_obj16(g, DASHER_MIDDLE, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_Y_SPEED, 0xFD80u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BOBBING_DASHER_START_HITBOX);
    start_anim(g, 0x0Bu);
    set_phase(g, 0u);
    bobbing_dasher_bob(g);
}

static void turn_dasher_to_player(Game *g) {
    uint16_t offset = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~FACING_RIGHT));
    g->c = ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X);
    if (!(offset & 0x8000u)) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | FACING_RIGHT));
    }
    set_obj16(g, OBJ_X_SPEED, (offset & 0x8000u) ? 0xFF80u : 0x0080u);
}

static bool player_in_reach(Game *g) {
    uint16_t height = (uint16_t)(obj16(g, OBJ_Y) + 6u + (g->c ? 1u : 0u) - ram16(g, WRAM_PLAYER_Y));
    uint8_t ahead;
    if (height & 0x8000u) {
        height = (uint16_t)-height;
    }
    g->c = height >= 0x18u;
    if (!((uint16_t)(height - 0x18u) & 0x8000u)) {
        return false;
    }
    ahead = (uint8_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    if (obj8(g, OBJ_ATTR) & FACING_RIGHT) {
        g->c = ahead >= 0x38u;
        return !g->c;
    }
    g->c = ahead >= 0xC8u;
    return g->c;
}

ROUTINE(bobbing_dasher_bob) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: bobbing_dasher_sink(g); break;
    case 2u: bobbing_dasher_rise(g); break;
    case 4u: bobbing_dasher_crest(g); break;
    case 6u: bobbing_dasher_drop(g); break;
    default: break;
    }
    add_obj8(g, DASHER_TURN_TIMER, -1);
    if (obj8(g, DASHER_TURN_TIMER) == 0u) {
        set_obj8(g, DASHER_TURN_TIMER, 0x15u);
        turn_dasher_to_player(g);
    }
    add_obj8(g, DASHER_TIMER, -1);
    if (obj8(g, DASHER_TIMER) == 0u) {
        set_obj8(g, DASHER_TIMER, 0x0Au);
        if (player_in_reach(g)) {
            set_obj8(g, DASHER_SAVED_STEP, obj8(g, OBJ_STEP));
            set_obj8(g, DASHER_SAVED_PHASE, obj8(g, OBJ_SUB_STATE));
            set_obj8(g, OBJ_STATE, 4u);
            set_phase(g, 0u);
        }
    }
    step_anim(g);
}

ROUTINE(bobbing_dasher_sink) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bobbing_dasher_sink_begin(g); break;
    case 2u: bobbing_dasher_sink_move(g); break;
    default: break;
    }
}

ROUTINE(bobbing_dasher_sink_begin) {
    next_step(g);
    set_obj8(g, OBJ_Y_ACCEL, 0x80u);
    bobbing_dasher_sink_move(g);
}

ROUTINE(bobbing_dasher_sink_move) {
    move_rise(g);
    if (!(obj16(g, OBJ_Y_SPEED) & 0x8000u)) {
        next_phase(g, 0x0Au, 2u);
    }
}

ROUTINE(bobbing_dasher_rise) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bobbing_dasher_rise_begin(g); break;
    case 2u: bobbing_dasher_rise_move(g); break;
    default: break;
    }
}

ROUTINE(bobbing_dasher_rise_begin) {
    next_step(g);
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    bobbing_dasher_rise_move(g);
}

static uint16_t compare_middle(Game *g) {
    g->c = obj16(g, DASHER_MIDDLE) >= obj16(g, OBJ_Y);
    return (uint16_t)(obj16(g, DASHER_MIDDLE) - obj16(g, OBJ_Y));
}

ROUTINE(bobbing_dasher_rise_move) {
    move_rise(g);
    if (!(compare_middle(g) & 0x8000u)) {
        next_phase(g, 0x0Au, 4u);
    }
}

ROUTINE(bobbing_dasher_crest) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bobbing_dasher_crest_begin(g); break;
    case 2u: bobbing_dasher_crest_move(g); break;
    default: break;
    }
}

ROUTINE(bobbing_dasher_crest_begin) {
    next_step(g);
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    set_obj16(g, OBJ_Y_SPEED, 0x0280u);
    bobbing_dasher_crest_move(g);
}

ROUTINE(bobbing_dasher_crest_move) {
    move_fall(g);
    if (obj16(g, OBJ_Y_SPEED) & 0x8000u) {
        next_phase(g, 0x0Bu, 6u);
    }
}

ROUTINE(bobbing_dasher_drop) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bobbing_dasher_drop_begin(g); break;
    case 2u: bobbing_dasher_drop_move(g); break;
    default: break;
    }
}

ROUTINE(bobbing_dasher_drop_begin) {
    next_step(g);
    set_obj8(g, OBJ_Y_ACCEL, 0x80u);
    bobbing_dasher_drop_move(g);
}

ROUTINE(bobbing_dasher_drop_move) {
    move_fall(g);
    if (compare_middle(g) & 0x8000u) {
        next_phase(g, 0x0Bu, 0u);
    }
}

ROUTINE(bobbing_dasher_dash) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: bobbing_dasher_dash_begin(g); break;
    case 2u: bobbing_dasher_dash_move(g); break;
    default: break;
    }
}

ROUTINE(bobbing_dasher_dash_begin) {
    next_step(g);
    set_obj8(g, DASHER_TIMER, 0x19u);
    set_speed_by_facing(g, 0x0500u, 0xFB00u);
    start_anim(g, 0x0Cu);
    bobbing_dasher_dash_move(g);
}

ROUTINE(bobbing_dasher_dash_move) {
    move_object_x(g);
    add_obj8(g, DASHER_TIMER, -1);
    if (obj8(g, DASHER_TIMER) == 0u) {
        set_speed_by_facing(g, 0x0080u, 0xFF80u);
        set_obj8(g, DASHER_TIMER, 0x0Au);
        set_obj8(g, OBJ_STEP, obj8(g, DASHER_SAVED_STEP));
        set_obj8(g, OBJ_SUB_STATE, obj8(g, DASHER_SAVED_PHASE));
        set_obj8(g, OBJ_STATE, 2u);
    }
    step_anim(g);
}

ROUTINE(bobbing_dasher_nothing) {
    (void)g;
}
