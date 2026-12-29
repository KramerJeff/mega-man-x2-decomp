#include "helpers.h"

#define SCRIVER_STAND_TIME 0x33u
#define SCRIVER_MAY_TURN 0x34u
#define SCRIVER_PALETTE 0x35u
#define SCRIVER_DRILL_TIMER 0x36u
#define SCRIVER_DRILL_TOUCHED 0x37u
#define SCRIVER_HOME_X 0x38u
#define PLAYER_OBJECT 0x09D8u
#define DRILL_START_HITBOX_LOW 0x57u

static void set_state(Game *g, uint8_t state) {
    set_obj8(g, OBJ_STATE, state);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

static bool animation_done(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static void remove_if_far(Game *g) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
    }
}

static uint16_t distance(uint16_t a, uint16_t b) {
    uint16_t difference = (uint16_t)(a - b);
    return (difference & 0x8000u) ? (uint16_t)-difference : difference;
}

static bool player_alive(const Game *g) {
    return (ram8(g, PLAYER_OBJECT + OBJ_HEALTH) & 0x7Fu) != 0u;
}

static bool reaches_player(Game *g, uint32_t hitbox) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)hitbox);
    g->x = PLAYER_OBJECT;
    check_overlap(g);
    return g->c;
}

static void burst(Game *g) {
    static const uint8_t pieces[] = {8u, 8u, 8u, 9u, 10u};
    spawn_explosion(g);
    for (uint32_t i = 0u; i < 5u; i++) {
        g->y = pieces[i];
        spawn_debris(g);
    }
    set_a8(g, 4u);
    drop_random_item(g);
    remove_and_respawn(g);
}

static bool must_burst(Game *g) {
    uint8_t clearing = ram8(g, WRAM_CLEAR_ENEMIES);
    if (clearing != 0u) {
        if (clearing & 0x80u) {
            return true;
        }
        add_obj16(g, OBJ_TILE_SET, -1);
        if (obj16(g, OBJ_TILE_SET) == 0u) {
            return true;
        }
    }
    return obj8(g, OBJ_STATE) == 4u;
}

static void face_player_when_rested(Game *g) {
    add_obj8(g, SCRIVER_STAND_TIME, 1);
    if (obj8(g, SCRIVER_STAND_TIME) < 0x96u) {
        return;
    }
    add_obj8(g, SCRIVER_STAND_TIME, -1);
    if (obj8(g, SCRIVER_MAY_TURN) == 0u) {
        return;
    }
    set_obj8(g, SCRIVER_STAND_TIME, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x40u));
    if (!((uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) & 0x8000u)) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x40u));
    }
}

ROUTINE(update_scriver) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, SCRIVER_PALETTE)));
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: scriver_start(g); break;
    case 0x02u: scriver_asleep(g); break;
    case 0x04u: scriver_nothing(g); break;
    case 0x06u: scriver_nothing(g); break;
    case 0x08u: scriver_stand(g); break;
    case 0x0Au: scriver_drill_begin(g); break;
    case 0x0Cu: scriver_drill(g); break;
    case 0x0Eu: scriver_drill_end(g); break;
    case 0x10u: scriver_hop(g); break;
    case 0x12u: scriver_land(g); break;
    case 0x14u: scriver_turn(g); break;
    case 0x16u: scriver_fall(g); break;
    default: break;
    }
    if (obj8(g, OBJ_ACTIVE) == 0u) {
        return;
    }
    if (must_burst(g)) {
        burst(g);
        return;
    }
    if (obj8(g, OBJ_STATE) != 6u) {
        face_player_when_rested(g);
        take_shot_hits(g);
        if (!g->z) {
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
            if ((obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
                burst(g);
                return;
            }
        }
        hurt_player_on_touch(g);
    }
    draw_on_screen(g);
}

ROUTINE(scriver_start) {
    init_object(g);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, SCRIVER_PALETTE, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, OBJ_PARAM)));
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, SCRIVER_DRILL_TIMER, 0u);
    set_obj8(g, SCRIVER_MAY_TURN, 0u);
    set_obj8(g, SCRIVER_DRILL_TOUCHED, 0u);
    set_obj8(g, SCRIVER_STAND_TIME, 0x95u);
    set_obj8(g, OBJ_X_SUB, 0u);
    set_obj8(g, OBJ_Y_SUB, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SCRIVER_START_HITBOX);
    set_obj16(g, SCRIVER_HOME_X, obj16(g, OBJ_X));
    start_anim(g, 0u);
    set_state(g, 2u);
    if (obj8(g, OBJ_PARAM) & 0x0Fu) {
        scriver_asleep(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x10u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(scriver_asleep) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: scriver_wait_player(g); break;
    case 2u: scriver_wake(g); break;
    default: break;
    }
}

ROUTINE(scriver_wait_player) {
    if (distance(ram16(g, WRAM_PLAYER_X), obj16(g, OBJ_X)) < 0x0060u &&
        distance(ram16(g, WRAM_PLAYER_Y), obj16(g, OBJ_Y)) < 0x0020u) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)SCRIVER_START_HITBOX);
        start_anim(g, 4u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    step_anim(g);
    remove_if_far(g);
}

ROUTINE(scriver_wake) {
    step_anim(g);
    if (animation_done(g)) {
        set_state(g, 0x10u);
        add_obj8(g, SCRIVER_MAY_TURN, 1);
        start_anim(g, 5u);
    }
}

ROUTINE(scriver_turn) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: scriver_turn_begin(g); break;
    case 2u: scriver_turn_wait(g); break;
    default: break;
    }
}

ROUTINE(scriver_turn_begin) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    start_anim(g, 1u);
    scriver_turn_wait(g);
}

ROUTINE(scriver_turn_wait) {
    step_anim(g);
    if (animation_done(g)) {
        set_state(g, 8u);
        add_obj8(g, SCRIVER_MAY_TURN, 1);
        start_anim(g, 0u);
    }
}

ROUTINE(scriver_fall) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    move_fall(g);
    collide_terrain(g);
    if (!((uint16_t)(0xFA00u - obj16(g, OBJ_Y_SPEED)) & 0x8000u)) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA00u);
    }
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        set_obj8(g, OBJ_STATE, 0x12u);
        start_anim(g, 6u);
        return;
    }
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
    step_anim(g);
    remove_if_far(g);
}

static void settle(Game *g) {
    set_obj8(g, SCRIVER_DRILL_TOUCHED, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    step_anim(g);
    if (animation_done(g)) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, SCRIVER_MAY_TURN, 8u);
        start_anim(g, 0u);
    }
}

ROUTINE(scriver_drill_end) {
    settle(g);
}

ROUTINE(scriver_land) {
    settle(g);
}

ROUTINE(scriver_stand) {
    add_obj8(g, SCRIVER_DRILL_TIMER, 1);
    if (obj8(g, SCRIVER_DRILL_TIMER) == 0x1Eu) {
        set_obj8(g, SCRIVER_DRILL_TIMER, 0u);
        start_anim(g, 5u);
        set_obj8(g, OBJ_STATE, 0x10u);
    } else {
        if (player_alive(g) && reaches_player(g, SCRIVER_STAND_HITBOX)) {
            g->x &= 0xFFu;
            start_anim(g, 2u);
            set_obj8(g, OBJ_STATE, 0x0Au);
        }
        set_obj16(g, OBJ_HITBOX, (uint16_t)SCRIVER_START_HITBOX);
        g->x = (uint8_t)SCRIVER_START_HITBOX;
    }
    step_anim(g);
}

ROUTINE(scriver_drill_begin) {
    step_anim(g);
    if (animation_done(g)) {
        set_obj8(g, OBJ_STATE, 0x0Cu);
        set_obj8(g, SCRIVER_MAY_TURN, 0u);
        start_anim(g, 3u);
        g->x = DRILL_START_HITBOX_LOW;
        set_obj8(g, OBJ_HITBOX, DRILL_START_HITBOX_LOW);
    }
}

ROUTINE(scriver_drill) {
    bool still_near = false;
    set_obj8(g, SCRIVER_DRILL_TOUCHED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SCRIVER_DRILL_HITBOX);
    g->x = PLAYER_OBJECT;
    if (player_alive(g)) {
        check_overlap(g);
        if (g->c) {
            add_obj8(g, SCRIVER_DRILL_TOUCHED, 1);
        }
        still_near = reaches_player(g, SCRIVER_STAND_HITBOX);
        if (!still_near) {
            set_obj16(g, OBJ_HITBOX, (uint16_t)SCRIVER_START_HITBOX);
        }
    }
    g->x &= 0xFFu;
    if (still_near) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)SCRIVER_DRILL_BEGIN_HITBOX);
    } else {
        start_anim(g, 4u);
        set_obj8(g, OBJ_STATE, 0x0Eu);
    }
    step_anim(g);
}

ROUTINE(scriver_hop) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: scriver_hop_begin(g); break;
    case 2u: scriver_hop_wait(g); break;
    case 4u: scriver_hop_air(g); break;
    default: break;
    }
}

ROUTINE(scriver_hop_begin) {
    uint16_t far = (uint16_t)(distance(obj16(g, OBJ_X), obj16(g, SCRIVER_HOME_X)) + 0x0040u);
    if (!((uint16_t)(far - 0x00C0u) & 0x8000u)) {
        bool left_of_home = ((uint16_t)(obj16(g, OBJ_X) - obj16(g, SCRIVER_HOME_X)) & 0x8000u) != 0u;
        bool facing_right = (obj16(g, OBJ_GROUP) & 0x4000u) != 0u;
        if (left_of_home != facing_right) {
            set_state(g, 0x14u);
            add_obj8(g, SCRIVER_MAY_TURN, 1);
            return;
        }
    }
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, SCRIVER_MAY_TURN, 0u);
    set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_ATTR) & 0x40u) ? 0x0180u : 0xFE80u);
    set_obj16(g, OBJ_Y_SPEED, 0x0500u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    scriver_hop_wait(g);
}

ROUTINE(scriver_hop_wait) {
    uint8_t flags = obj8(g, OBJ_FRAME_FLAGS);
    if (((flags >> 7) ^ (flags >> 6)) & 1u) {
        add_obj16(g, OBJ_X, (obj8(g, OBJ_ATTR) & 0x40u) ? 0x000A : -10);
        add_obj16(g, OBJ_Y, -6);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    step_anim(g);
}

ROUTINE(scriver_hop_air) {
    bool landed;
    move_fall(g);
    collide_terrain(g);
    landed = (obj8(g, OBJ_TERRAIN_TOUCH) & 8u) != 0u || (obj16(g, OBJ_Y_SPEED) & 0x8000u) != 0u;
    if (!landed && (obj8(g, OBJ_TERRAIN_TOUCH) & 3u)) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        landed = true;
    }
    if (landed) {
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_state(g, 0x16u);
    }
    step_anim(g);
}

ROUTINE(scriver_nothing) {
    (void)g;
}
