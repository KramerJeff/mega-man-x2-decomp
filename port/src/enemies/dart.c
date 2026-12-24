#include "helpers.h"

#define DART_ATTR 0x33u
#define DART_TIMER 0x34u
#define DART_SPARE 0x3Au
#define DART_HOME_Y 0x3Cu
#define DART_REACH 0x00C0u
#define DARTS_ALIVE (WRAM_SCENE_VARS + 14u)

static void set_state(Game *g, uint8_t state) {
    set_obj8(g, OBJ_STATE, state);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

static void start_charging(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
}

static void set_charge_speed(Game *g) {
    set_obj16(g, OBJ_X_SPEED, (obj16(g, OBJ_GROUP) & 0x4000u) ? 0x01C0u : 0xFE40u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

ROUTINE(update_dart) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: dart_start(g); break;
    case 2u: dart_fly(g); break;
    case 4u: dart_end(g); break;
    case 6u: dart_shot_down(g); break;
    default: break;
    }
}

ROUTINE(dart_start) {
    init_object(g);
    set_obj8(g, DART_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)DART_START_HITBOX);
    set_obj16(g, DART_SPARE, 0u);
    set_obj16(g, DART_HOME_Y, obj16(g, OBJ_Y));
    start_anim(g, 2u);
    face_player(g);
    set_state(g, 2u);
}

ROUTINE(dart_fly) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if (ram8(g, WRAM_CLEAR_ENEMIES) & 0x80u) {
        set_state(g, 6u);
    } else {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, DART_ATTR)));
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: dart_seek_height(g); break;
        case 2u: dart_charge(g); break;
        default: break;
        }
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (!g->z) {
            if (g->n) {
                set_state(g, 6u);
            } else {
                set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
            }
        }
    }
    draw_on_screen(g);
}

ROUTINE(dart_seek_height) {
    switch ((uint8_t)(obj8(g, OBJ_PARAM) << 1)) {
    case 0u: dart_seek_up(g); break;
    case 2u: dart_seek_down(g); break;
    default: break;
    }
}

ROUTINE(dart_seek_up) {
    uint16_t height;
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x01C0u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, DART_TIMER, 0x0Au);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    move_object(g);
    if (obj8(g, DART_TIMER) != 0u) {
        add_obj8(g, DART_TIMER, -1);
        return;
    }
    height = obj16(g, OBJ_Y);
    if ((uint16_t)(obj16(g, DART_HOME_Y) - DART_REACH) >= height || height <= ram16(g, WRAM_PLAYER_Y)) {
        start_charging(g);
    }
}

ROUTINE(dart_seek_down) {
    uint16_t height;
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    move_object(g);
    height = obj16(g, OBJ_Y);
    if ((uint16_t)(obj16(g, DART_HOME_Y) + DART_REACH) < height || height >= ram16(g, WRAM_PLAYER_Y)) {
        start_charging(g);
    }
}

ROUTINE(dart_charge) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: dart_charge_start(g); break;
    case 2u: dart_charge_wait(g); break;
    case 4u: dart_charge_speed_up(g); break;
    case 6u: dart_charge_move(g); break;
    default: break;
    }
}

ROUTINE(dart_charge_start) {
    set_charge_speed(g);
    set_obj8(g, OBJ_X_ACCEL, 0x40u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, DART_TIMER, 0x10u);
    set_a8(g, 0x25u);
    spawn_raider_killer_jump_effect(g);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(dart_charge_wait) {
    add_obj8(g, DART_TIMER, -1);
    if (obj8(g, DART_TIMER) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(dart_charge_speed_up) {
    dart_limit_speed(g);
    if (g->c) {
        set_obj8(g, OBJ_STEP, 6u);
    }
    dart_charge_move(g);
}

ROUTINE(dart_charge_move) {
    dart_move(g);
}

ROUTINE(dart_end) {
    end_raider_killer_jump_effect(g);
    if (obj8(g, OBJ_PARAM) != 0u) {
        remove_and_respawn(g);
        return;
    }
    add_ram8(g, DARTS_ALIVE, -1);
    remove_object(g);
}

ROUTINE(dart_shot_down) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, DART_ATTR)));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: dart_shot_down_start(g); break;
    case 2u: dart_shot_down_speed_up(g); break;
    case 4u: dart_shot_down_fall(g); break;
    default: break;
    }
    dart_draw_smoke(g);
}

ROUTINE(dart_shot_down_start) {
    if (obj16(g, OBJ_X_SPEED) == 0u) {
        set_charge_speed(g);
        set_obj8(g, OBJ_X_ACCEL, 0x40u);
    }
    set_obj8(g, OBJ_Y_ACCEL, 8u);
    set_obj8(g, DART_TIMER, 0x14u);
    end_raider_killer_jump_effect(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(dart_shot_down_speed_up) {
    dart_limit_speed(g);
    if (g->c) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    dart_shot_down_fall(g);
}

ROUTINE(dart_shot_down_fall) {
    bool burst;
    dart_move(g);
    add_obj8(g, DART_TIMER, -1);
    burst = obj8(g, DART_TIMER) == 0u;
    if (!burst) {
        collide_terrain(g);
        burst = (obj8(g, OBJ_TERRAIN_TOUCH) & 0x07u) != 0u;
    }
    if (burst) {
        spawn_explosion(g);
        set_a8(g, 2u);
        drop_random_item(g);
        set_obj8(g, OBJ_STATE, 4u);
    }
    if (ram8(g, WRAM_FRAME_COUNTER) & 0x02u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
}

ROUTINE(dart_move) {
    if (obj8(g, OBJ_ATTR) & 0x40u) {
        move_brake_y_speed_x(g);
    } else {
        move_brake_both(g);
    }
}

ROUTINE(dart_limit_speed) {
    uint16_t speed = obj16(g, OBJ_X_SPEED);
    bool reached = (obj16(g, OBJ_GROUP) & 0x4000u) ? speed >= 0x0480u : speed <= 0xFB80u;
    if (reached) {
        set_obj8(g, OBJ_X_ACCEL, 0u);
    }
    g->a = speed;
    g->c = reached;
}

ROUTINE(dart_draw_smoke) {
    uint16_t slot;
    uint16_t drift = 0x0100u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x03u) == 0u) {
        play_sound_here(g, 0x23u);
    }
    find_effect_slot(g);
    if (g->z) {
        slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x10u);
        set_ram8(g, slot + OBJ_PARAM, 0x14u);
        set_ram8(g, slot + OBJ_SUB_STATE, 0x10u);
        set_ram8(g, slot + OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF0u) | 0x04u));
        set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
        random(g);
        g->y = g->a & 0x000Eu;
        set_ram16(g, slot + 0x08u, (uint16_t)(rom16(g, DART_DRAW_SMOKE_DATA + g->y) + obj16(g, OBJ_Y)));
        if (obj16(g, OBJ_GROUP) & 0x4000u) {
            drift = (uint16_t)-drift;
        }
        set_ram16(g, slot + 0x1Au, drift);
        set_ram16(g, slot + 0x1Cu, 0x0080u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    draw_on_screen(g);
}
