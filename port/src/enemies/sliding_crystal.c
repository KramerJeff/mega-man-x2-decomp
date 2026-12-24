#include "helpers.h"

#define CRYSTAL_TIMER 0x33u
#define CRYSTAL_MOVE 0x34u
#define CRYSTAL_TARGET 0x35u
#define CRYSTAL_SPEED 0x37u
#define CRYSTAL_WALL 0x39u
#define BLOCKS_AT_X 0x002Cu
#define BLOCKS_AT_Y 0x002Eu
#define SLIDE_ANGLE 0x7F80u
#define SLIDE_ANGLE_HIGH 0x7F82u
#define SLIDE_SPEED 0x7F83u
#define SLIDE_SPEED_HIGH 0x7F85u
#define SLIDE_X 0x7F86u
#define SLIDE_Y 0x7F89u

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static void crush(Game *g) {
    if (((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) | ram8(g, WRAM_PLAYER_CONTACT)) & 3u) == 3u) {
        set_a8(g, 0x7Fu);
        set_ram8(g, WRAM_PLAYER_DAMAGE, 0x7Fu);
        damage_player_knockback(g);
    }
}

static void burst_wall(Game *g) {
    for (int i = 8; i >= 0; i--) {
        uint16_t piece;
        g->y = (uint16_t)i;
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        piece = g->x;
        add_ram8(g, piece + OBJ_ACTIVE, 1);
        set_ram8(g, piece + OBJ_TYPE, 0x37u);
        set_ram8(g, piece + OBJ_PARAM, (uint8_t)(((random8(g) & 3u) + 5u) | 0x80u));
        set_ram8(g, piece + OBJ_ATTR, 0x30u);
        set_ram16(g, piece + OBJ_X, ram16(g, 0x0000u));
        set_ram16(g, piece + OBJ_Y, ram16(g, 0x0002u));
        g->y = (uint16_t)(i - 1);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    play_sound_here(g, 0x2Cu);
    set_a8(g, 0x1Eu);
    start_shake_x(g);
}

ROUTINE(update_sliding_crystal) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sliding_crystal_start(g); break;
    case 2u: sliding_crystal_run(g); break;
    case 4u: sliding_crystal_remove(g); break;
    case 6u: sliding_crystal_reset(g); break;
    default: break;
    }
}

ROUTINE(sliding_crystal_start) {
    init_object(g);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    g->x = obj8(g, OBJ_PARAM);
    set_obj8(g, OBJ_ATTR, (uint8_t)(rom8(g, SLIDING_CRYSTAL_START_DATA + g->x) | obj8(g, OBJ_ATTR)));
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, CRYSTAL_WALL, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SLIDING_CRYSTAL_START_HITBOX);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    set_obj16(g, CRYSTAL_MOVE, rom16(g, SLIDING_CRYSTAL_START_SUB_STATE + g->x));
    start_anim(g, 0u);
    sliding_crystal_run(g);
}

ROUTINE(sliding_crystal_run) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_player_out(g);
    touch_player(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: sliding_crystal_wait(g); break;
    case 0x02u: sliding_crystal_slide_left(g); break;
    case 0x04u: sliding_crystal_slide_right(g); break;
    case 0x06u: sliding_crystal_drop(g); break;
    case 0x08u: sliding_crystal_set_blocks(g); break;
    case 0x0Au: sliding_crystal_stop(g); break;
    case 0x0Cu: sliding_crystal_crumble(g); break;
    default: break;
    }
    if (obj8(g, OBJ_CONTACT) & 1u) {
        carry_player(g);
    }
    draw_near_screen(g);
}

static void lay_blocks(Game *g, uint8_t kind) {
    set_a8(g, kind);
    sliding_crystal_place_blocks(g);
}

ROUTINE(sliding_crystal_wait) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 6u);
        return;
    }
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    if (rom16(g, SLIDING_CRYSTAL_WAIT_DATA + g->x) < ram16(g, WRAM_PLAYER_X)) {
        lay_blocks(g, 4u);
        sliding_crystal_next_move(g);
    }
}

static void slide(Game *g, uint16_t angle) {
    reg_write16(g, SLIDE_ANGLE_HIGH, 0u);
    reg_write16(g, SLIDE_ANGLE, angle);
    sliding_crystal_set_speed(g);
    move_object(g);
    sliding_crystal_speed_up(g);
}

ROUTINE(sliding_crystal_slide_left) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, CRYSTAL_TIMER, 0u);
        set_obj16(g, CRYSTAL_SPEED, 0u);
        set_obj16(g, OBJ_Y_ACCEL, 0x2000u);
    }
    if (obj16(g, CRYSTAL_TARGET) >= obj16(g, OBJ_X)) {
        set_obj16(g, OBJ_X, obj16(g, CRYSTAL_TARGET));
        sliding_crystal_break_wall(g);
        shake_for_sliding_crystal(g);
        sliding_crystal_next_move(g);
        return;
    }
    slide(g, 0x0127u);
    sliding_crystal_check_walls(g);
    crush(g);
}

ROUTINE(sliding_crystal_slide_right) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj16(g, CRYSTAL_SPEED, 0u);
        set_obj16(g, OBJ_Y_ACCEL, 0x8000u);
    }
    if (obj16(g, CRYSTAL_TARGET) < obj16(g, OBJ_X)) {
        set_obj16(g, OBJ_X, obj16(g, CRYSTAL_TARGET));
        shake_for_sliding_crystal(g);
        sliding_crystal_next_move(g);
        return;
    }
    slide(g, 0x01D9u);
    crush(g);
}

ROUTINE(sliding_crystal_drop) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sliding_crystal_drop_start(g); break;
    case 2u: sliding_crystal_drop_fall(g); break;
    case 4u: sliding_crystal_drop_wait(g); break;
    default: break;
    }
}

ROUTINE(sliding_crystal_drop_start) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    sliding_crystal_drop_fall(g);
}

ROUTINE(sliding_crystal_drop_fall) {
    if (obj16(g, CRYSTAL_TARGET) < obj16(g, OBJ_Y)) {
        set_obj16(g, OBJ_Y, obj16(g, CRYSTAL_TARGET));
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, CRYSTAL_TIMER, 1u);
        set_a8(g, 0x1Eu);
        start_shake_y(g);
        return;
    }
    move_brake_both(g);
    crush(g);
}

ROUTINE(sliding_crystal_drop_wait) {
    add_obj8(g, CRYSTAL_TIMER, -1);
    if (obj8(g, CRYSTAL_TIMER) == 0u) {
        sliding_crystal_next_move(g);
    }
}

ROUTINE(sliding_crystal_set_blocks) {
    lay_blocks(g, 6u);
    sliding_crystal_stop(g);
}

ROUTINE(sliding_crystal_stop) {
    set_obj8(g, OBJ_STATE, 4u);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        play_sound_here(g, 0x22u);
    }
}

ROUTINE(sliding_crystal_crumble) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, CRYSTAL_TIMER, 0x30u);
    }
    add_obj8(g, CRYSTAL_TIMER, -1);
    if (obj8(g, CRYSTAL_TIMER) != 0u) {
        if (obj8(g, CRYSTAL_TIMER) & 1u) {
            set_obj8(g, OBJ_X, obj8(g, OBJ_X) ^ 2u);
        }
        return;
    }
    sliding_crystal_next_move(g);
    set_ram16(g, 0x0002u, (uint16_t)(obj16(g, OBJ_Y) + 0x0024u));
    set_ram16(g, 0x0000u,
              (uint16_t)(((obj16(g, OBJ_GROUP) & 0x4000u) ? 0x001Fu : 0xFFE1u) + obj16(g, OBJ_X)));
    burst_wall(g);
}

ROUTINE(sliding_crystal_remove) {
    remove_object(g);
}

ROUTINE(sliding_crystal_reset) {
    remove_and_respawn(g);
}

ROUTINE(sliding_crystal_next_move) {
    g->x = obj8(g, CRYSTAL_MOVE);
    set_phase(g, rom8(g, SLIDING_CRYSTAL_START_SUB_STATE + g->x));
    set_obj8(g, CRYSTAL_TARGET, rom8(g, SLIDING_CRYSTAL_NEXT_MOVE_DATA + g->x));
    set_obj8(g, CRYSTAL_TARGET + 1u, rom8(g, SLIDING_CRYSTAL_NEXT_MOVE_DATA_2 + g->x));
    set_obj8(g, CRYSTAL_MOVE, (uint8_t)(g->x + 3u));
}

ROUTINE(sliding_crystal_speed_up) {
    uint16_t speed = (uint16_t)(obj16(g, CRYSTAL_SPEED) + 0x0010u);
    if (!((uint16_t)(speed - 0x0600u) & 0x8000u)) {
        speed = 0x0500u;
    }
    g->a = speed;
    set_obj16(g, CRYSTAL_SPEED, speed);
}

ROUTINE(sliding_crystal_set_speed) {
    reg_write16(g, SLIDE_SPEED_HIGH, 0u);
    reg_write16(g, SLIDE_SPEED, obj16(g, CRYSTAL_SPEED));
    set_a8(g, 2u);
    g->y = 0x10u;
    cx4_run(g);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, SLIDE_X));
    g->a = reg_read16(g, SLIDE_Y);
    set_obj16(g, OBJ_Y_SPEED, g->a);
}

ROUTINE(shake_for_sliding_crystal) {
    set_a8(g, 0x1Eu);
    start_shake_x(g);
}

ROUTINE(sliding_crystal_place_blocks) {
    set_ram16(g, BLOCKS_AT_X, obj16(g, OBJ_X));
    set_ram16(g, BLOCKS_AT_Y, obj16(g, OBJ_Y));
    g->x = obj8(g, OBJ_PARAM);
    if (g->x == 1u) {
        set_a8(g, (uint8_t)(g->a + 1u));
    }
    change_blocks_at(g);
}

ROUTINE(sliding_crystal_break_wall) {
    if (obj8(g, OBJ_PARAM) != 0u) {
        return;
    }
    set_a8(g, 8u);
    change_blocks(g);
    set_ram16(g, 0x0000u, 0x0628u);
    set_ram16(g, 0x0002u, 0x0518u);
    burst_wall(g);
}

ROUTINE(sliding_crystal_check_walls) {
    uint8_t wall;
    if (obj8(g, OBJ_PARAM) != 2u) {
        return;
    }
    wall = obj8(g, CRYSTAL_WALL);
    g->x = wall;
    if (rom16(g, SLIDING_CRYSTAL_CHECK_WALLS_DATA_3 + wall) < obj16(g, OBJ_X)) {
        return;
    }
    add_obj8(g, CRYSTAL_WALL, 2);
    set_a8(g, (uint8_t)((wall >> 1) + 9u));
    change_blocks(g);
    set_obj8(g, CRYSTAL_SPEED, 0u);
    set_obj8(g, CRYSTAL_SPEED + 1u, 0u);
    g->y = (uint8_t)(wall * 2u);
    set_ram16(g, 0x0000u, rom16(g, SLIDING_CRYSTAL_CHECK_WALLS_DATA + g->y));
    set_ram16(g, 0x0002u, rom16(g, SLIDING_CRYSTAL_CHECK_WALLS_DATA_2 + g->y));
    burst_wall(g);
}
