#include "helpers.h"

#define LIMB_DEBRIS_FLAG WRAM_SCENE_VARS + 7u
#define FOOT_STOMP_FLAGS WRAM_SCENE_VARS + 8u
#define SAVED_ATTR 0x34u
#define PUSH_TIME 0x35u
#define PUSH_SPEED 0x36u
#define LOADING_FLAG 0x0040u

static void limb_start(Game *g, uint16_t hitbox, uint8_t animation) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj16(g, OBJ_HITBOX, hitbox);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 9u);
    start_anim(g, animation);
}

static void limb_destroy(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, SAVED_ATTR, obj8(g, OBJ_ATTR));
}

static void debris_wait(Game *g, uint8_t animation, uint16_t x_speed, uint16_t spread, uint16_t lift, uint16_t gravity,
                        uint8_t attr, void (*draw)(Game *)) {
    if ((ram8(g, LIMB_DEBRIS_FLAG) & 0x40u) != 0u) {
        random(g);
        set_obj16(g, OBJ_X, (uint16_t)((g->a & 0xFFu) + ram16(g, WRAM_CAMERA_X)));
        set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) - 0x30u));
        if (ram8(g, LOADING_FLAG) == 0u) {
            set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 42u));
            set_obj8(g, OBJ_SPRITE_SET, 0x2Au);
            start_anim(g, animation);
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj16(g, OBJ_X_SPEED, x_speed);
            random(g);
            set_obj16(g, OBJ_Y_SPEED, (uint16_t)(((g->a & spread) << 8) + lift));
            set_obj16(g, OBJ_Y_ACCEL, gravity);
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, SAVED_ATTR) | attr));
            return;
        }
    }
    set_obj8(g, OBJ_ATTR, obj8(g, SAVED_ATTR));
    if ((ram8(g, LIMB_DEBRIS_FLAG) & 0x80u) != 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    draw(g);
}

static void draw_every_other_frame(Game *g, void (*draw)(Game *)) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        draw(g);
    }
}

static void debris_fall(Game *g, uint8_t fastest, uint16_t bounce, void (*draw)(Game *)) {
    if (ram8(g, WRAM_FIXED_RED) == 0u) {
        move_brake_both(g);
        if (((uint8_t)(fastest - obj8(g, OBJ_Y_SPEED + 1u)) & 0x80u) == 0u) {
            set_obj8(g, OBJ_Y_SPEED + 1u, fastest);
        }
        if (obj16(g, OBJ_Y) > 0x05B0u) {
            set_obj16(g, OBJ_Y, 0x05B0u);
            set_obj16(g, OBJ_Y_SPEED, bounce);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            play_sound_here(g, 0x34u);
        }
    }
    draw_every_other_frame(g, draw);
}

static void debris_bounce(Game *g, void (*draw)(Game *)) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_object(g);
        return;
    }
    move_brake_both(g);
    draw_every_other_frame(g, draw);
}

ROUTINE(update_cf0_limb_end) {
    g->x = obj8(g, OBJ_PARAM) & 0x7Fu;
    switch (g->x) {
    case 0u: cf0_fist(g); break;
    case 2u: cf0_foot(g); break;
    default: break;
    }
}

ROUTINE(cf0_fist) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cf0_fist_start(g); break;
    case 2u: cf0_fist_run(g); break;
    case 4u: cf0_fist_destroyed(g); break;
    default: break;
    }
}

ROUTINE(cf0_fist_start) {
    limb_start(g, (uint16_t)CF0_FIST_START_HITBOX, 2u);
}

ROUTINE(cf0_fist_run) {
    if (ram8(g, LIMB_DEBRIS_FLAG) != 0u) {
        limb_destroy(g);
    } else {
        if (obj8(g, OBJ_GROUP) != 0u) {
            add_obj8(g, OBJ_GROUP, -1);
            move_object(g);
        }
        if ((obj8(g, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
            take_shot_hits(g);
            hurt_player_on_touch(g);
            if (!g->z && (obj8(g, OBJ_ANIM_FLAGS) & 0x40u) != 0u) {
                set_obj8(g, OBJ_SUB_STATE, 2u);
            }
        }
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: cf0_fist_nothing(g); break;
    case 2u: cf0_fist_push_player(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(cf0_fist_push_player) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, PUSH_TIME, 0x3Cu);
        g->x = obj8(g, OBJ_X_SPEED + 1u);
        set_obj16(g, PUSH_SPEED, g->x < 0x80u ? 0x0008u : 0xFFF8u);
        return;
    }
    bool done = (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u || (ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 0x03u) != 0u;
    if (!done) {
        add_obj8(g, PUSH_TIME, -1);
        done = obj8(g, PUSH_TIME) == 0u;
    }
    if (done) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    add_ram16(g, WRAM_PLAYER_X, obj16(g, PUSH_SPEED));
}

ROUTINE(cf0_fist_nothing) {
    (void)g;
}

ROUTINE(cf0_fist_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: cf0_fist_debris_wait(g); break;
    case 2u: cf0_fist_debris_fall(g); break;
    case 4u: cf0_fist_debris_bounce(g); break;
    default: break;
    }
}

ROUTINE(cf0_fist_debris_wait) {
    debris_wait(g, 2u, 0x0040u, 0x0007u, 0x0200u, 0x0050u, 0xB0u, draw_on_screen);
}

ROUTINE(cf0_fist_debris_fall) {
    debris_fall(g, 0xFAu, 0x0600u, draw_on_screen);
}

ROUTINE(cf0_fist_debris_bounce) {
    debris_bounce(g, draw_on_screen);
}

ROUTINE(cf0_foot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cf0_foot_start(g); break;
    case 2u: cf0_foot_run(g); break;
    case 4u: cf0_foot_destroyed(g); break;
    default: break;
    }
}

ROUTINE(cf0_foot_start) {
    limb_start(g, (uint16_t)CF0_FOOT_START_HITBOX, 5u);
}

ROUTINE(cf0_foot_run) {
    if (ram8(g, LIMB_DEBRIS_FLAG) != 0u) {
        limb_destroy(g);
    } else {
        if (obj8(g, OBJ_GROUP) != 0u) {
            add_obj8(g, OBJ_GROUP, -1);
            move_object(g);
        } else {
            set_obj8(g, OBJ_X_SUB, 0u);
        }
        uint8_t bit = (obj8(g, OBJ_PARAM) & 0x80u) != 0u ? 2u : 1u;
        if ((ram8(g, FOOT_STOMP_FLAGS) & bit) != 0u) {
            set_obj8(g, OBJ_SUB_STATE, 2u);
        }
        g->x = obj8(g, OBJ_SUB_STATE);
        switch (g->x) {
        case 0u: cf0_foot_nothing(g); break;
        case 2u: cf0_foot_stomp(g); break;
        default: break;
        }
        take_shot_hits(g);
        hurt_player_on_touch(g);
    }
    draw_near_screen(g);
}

ROUTINE(cf0_foot_stomp) {
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    uint8_t bit = (obj8(g, OBJ_PARAM) & 0x80u) != 0u ? 2u : 1u;
    set_ram8(g, FOOT_STOMP_FLAGS, (uint8_t)(ram8(g, FOOT_STOMP_FLAGS) & ~bit));
    set_obj8(g, OBJ_SUB_STATE, 0u);
    start_anim(g, 5u);
}

ROUTINE(cf0_foot_nothing) {
    (void)g;
}

ROUTINE(cf0_foot_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: cf0_foot_debris_wait(g); break;
    case 2u: cf0_foot_debris_fall(g); break;
    case 4u: cf0_foot_debris_bounce(g); break;
    default: break;
    }
}

ROUTINE(cf0_foot_debris_wait) {
    debris_wait(g, 1u, 0x0080u, 0x000Fu, 0x0400u, 0x0080u, 0x30u, draw_near_screen);
}

ROUTINE(cf0_foot_debris_fall) {
    debris_fall(g, 0xF8u, 0x0800u, draw_near_screen);
}

ROUTINE(cf0_foot_debris_bounce) {
    debris_bounce(g, draw_near_screen);
}
