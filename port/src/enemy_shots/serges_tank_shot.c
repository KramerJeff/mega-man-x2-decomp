#include "common.h"
#include "cx4.h"

#define SHOT_TIMER 0x39u
#define SHOT_ANGLE 0x3Bu
#define PIECE_DIRECTION 0x3Du
#define TANK_SPLITS (WRAM_BOSS_VARS + 77u)
#define TANK_SHOT_FLOOR 0x01BCu

static void start_shot(Game *g) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 147u));
    set_obj8(g, OBJ_ATTR, (uint8_t)(ram8(g, WRAM_SPRITE_SET_ATTR + 147u) | 0x34u));
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_GROUP, 0x93u);
    set_power(g, 3u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
}

static void show(Game *g, uint8_t anim) {
    set_obj8(g, OBJ_SPRITE_SET, 0x8Cu);
    start_anim(g, anim);
}

static void set_velocity(Game *g, uint16_t x_speed, uint16_t y_speed) {
    set_obj16(g, OBJ_X_SPEED, x_speed);
    set_obj16(g, OBJ_Y_SPEED, y_speed);
}

static void animate_and_draw(Game *g) {
    step_anim(g);
    draw_on_screen(g);
}

static void show_or_remove(Game *g) {
    if (far_off_screen(g)) {
        remove_enemy(g);
        return;
    }
    animate_and_draw(g);
}

static void run_cx4(Game *g, uint16_t x, uint16_t y, uint8_t function) {
    reg_write16(g, CX4_X, x);
    reg_write16(g, CX4_Y, y);
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    call_cx4(g, function);
}

static void take_speeds(Game *g) {
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, CX4_SPEED));
    g->a = reg_read16(g, CX4_X_SPEED);
    set_obj16(g, OBJ_Y_SPEED, g->a);
}

ROUTINE(update_serges_tank_shot) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: serges_tank_bouncing_shot(g); break;
    case 2u: serges_tank_returning_shot(g); break;
    case 4u: serges_tank_homing_shot(g); break;
    case 6u: serges_tank_straight_shot(g); break;
    case 8u: serges_tank_splitting_shot(g); break;
    case 10u: serges_tank_split_piece(g); break;
    default: break;
    }
}

ROUTINE(serges_tank_bouncing_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: serges_tank_bouncing_shot_start(g); break;
    case 2u: serges_tank_bouncing_shot_run(g); break;
    default: break;
    }
}

ROUTINE(serges_tank_bouncing_shot_start) {
    start_shot(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_TANK_BOUNCING_SHOT_START_HITBOX);
    set_velocity(g, 0xFF00u, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    show(g, 0x0Bu);
    serges_tank_bouncing_shot_run(g);
}

ROUTINE(serges_tank_bouncing_shot_run) {
    move_fall(g);
    if (((uint16_t)(obj16(g, OBJ_Y) - TANK_SHOT_FLOOR) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0800u);
    }
    hurt_player_on_touch(g);
    show_or_remove(g);
}

ROUTINE(serges_tank_returning_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: serges_tank_returning_shot_start(g); break;
    case 2u: serges_tank_returning_shot_run(g); break;
    default: break;
    }
}

ROUTINE(serges_tank_returning_shot_start) {
    start_shot(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_TANK_RETURNING_SHOT_START_HITBOX);
    set_velocity(g, 0xF800u, 0x0290u);
    set_obj8(g, OBJ_X_ACCEL, 0x40u);
    set_obj8(g, OBJ_Y_ACCEL, 0x28u);
    show(g, 0x0Cu);
    set_obj8(g, SHOT_TIMER, 0x3Eu);
    serges_tank_returning_shot_run(g);
}

ROUTINE(serges_tank_returning_shot_run) {
    if (obj16(g, OBJ_X_SPEED) & 0x8000u) {
        move_brake_y_speed_x(g);
    } else {
        move_speed_both(g);
    }
    hurt_player_on_touch(g);
    add_obj8(g, SHOT_TIMER, -1);
    if (obj8(g, SHOT_TIMER) & 0x80u) {
        remove_enemy(g);
        return;
    }
    animate_and_draw(g);
}

ROUTINE(serges_tank_homing_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: serges_tank_homing_shot_start(g); break;
    case 2u: serges_tank_homing_shot_run(g); break;
    default: break;
    }
}

ROUTINE(serges_tank_homing_shot_start) {
    start_shot(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_TANK_BOUNCING_SHOT_START_HITBOX);
    set_obj16(g, SHOT_ANGLE, 0x0100u);
    show(g, 0x0Du);
    serges_tank_homing_shot_run(g);
}

ROUTINE(serges_tank_homing_shot_run) {
    serges_tank_shot_turn_to_player(g);
    serges_tank_shot_set_speed(g);
    move_object(g);
    hurt_player_on_touch(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Fu) {
        remove_enemy(g);
        return;
    }
    show_or_remove(g);
}

ROUTINE(serges_tank_straight_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: serges_tank_straight_shot_start(g); break;
    case 2u: serges_tank_straight_shot_run(g); break;
    default: break;
    }
}

ROUTINE(serges_tank_straight_shot_start) {
    start_shot(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_TANK_STRAIGHT_SHOT_START_HITBOX);
    add_obj16(g, OBJ_X, -0x10);
    set_velocity(g, 0xFA00u, 0u);
    show(g, 0x12u);
    serges_tank_straight_shot_run(g);
}

ROUTINE(serges_tank_straight_shot_run) {
    move_object(g);
    hurt_player_on_touch(g);
    show_or_remove(g);
}

ROUTINE(serges_tank_splitting_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: serges_tank_splitting_shot_start(g); break;
    case 2u: serges_tank_splitting_shot_fly(g); break;
    case 4u: serges_tank_splitting_shot_wait(g); break;
    case 6u: serges_tank_splitting_shot_split(g); break;
    default: break;
    }
}

ROUTINE(serges_tank_splitting_shot_start) {
    start_shot(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_TANK_BOUNCING_SHOT_START_HITBOX);
    add_obj16(g, OBJ_X, -0x10);
    set_velocity(g, 0xFE00u, 0u);
    show(g, 0x0Eu);
    set_obj8(g, SHOT_TIMER, (uint8_t)((random8(g) & 0x1Fu) + 0x10u));
    serges_tank_splitting_shot_fly(g);
}

ROUTINE(serges_tank_splitting_shot_fly) {
    move_object(g);
    hurt_player_on_touch(g);
    if (!g->z) {
        remove_enemy(g);
        return;
    }
    add_obj8(g, SHOT_TIMER, -1);
    if (obj8(g, SHOT_TIMER) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, SHOT_TIMER, 0x14u);
    }
    show_or_remove(g);
}

ROUTINE(serges_tank_splitting_shot_wait) {
    hurt_player_on_touch(g);
    if (!g->z) {
        remove_enemy(g);
        return;
    }
    add_obj8(g, SHOT_TIMER, -1);
    if (obj8(g, SHOT_TIMER) == 0u) {
        set_obj8(g, OBJ_STATE, 6u);
        start_anim(g, 0x0Fu);
    }
    show_or_remove(g);
}

ROUTINE(serges_tank_splitting_shot_split) {
    uint8_t count;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        animate_and_draw(g);
        return;
    }
    count = (uint8_t)(ram8(g, TANK_SPLITS) + 1u);
    set_ram8(g, TANK_SPLITS, count);
    set_obj8(g, PIECE_DIRECTION, count & 1u);
    do {
        find_enemy_shot_slot(g);
        if (g->z) {
            set_ram8(g, g->x + OBJ_ACTIVE, (uint8_t)(ram8(g, g->x + OBJ_ACTIVE) + 1u));
            set_ram8(g, g->x + OBJ_TYPE, 0x2Bu);
            set_ram8(g, g->x + OBJ_PARAM, 0x0Au);
            set_ram8(g, g->x + PIECE_DIRECTION, obj8(g, PIECE_DIRECTION));
            set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
            set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        }
        add_obj8(g, PIECE_DIRECTION, 2);
    } while ((uint8_t)(obj8(g, PIECE_DIRECTION) - 8u) & 0x80u);
    play_sound_here(g, 0x75u);
    g->x &= 0xFFu;
    remove_enemy(g);
}

ROUTINE(serges_tank_split_piece) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: serges_tank_split_piece_start(g); break;
    case 2u: serges_tank_split_piece_run(g); break;
    default: break;
    }
}

ROUTINE(serges_tank_split_piece_start) {
    start_shot(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SERGES_TANK_BOUNCING_SHOT_START_HITBOX);
    serges_tank_split_piece_set_speed(g);
    show(g, 0x10u);
    serges_tank_split_piece_run(g);
}

ROUTINE(serges_tank_split_piece_run) {
    move_object(g);
    hurt_player_on_touch(g);
    show_or_remove(g);
}

ROUTINE(serges_tank_shot_turn_to_player) {
    uint16_t off;
    run_cx4(g, (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)),
        (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)), 0x1Fu);
    off = (uint16_t)((reg_read16(g, CX4_SPEED) - obj16(g, SHOT_ANGLE)) & 0x01FFu);
    off >>= 1;
    g->a = (uint16_t)((off << 8) | (off >> 8));
    add_obj16(g, SHOT_ANGLE, (g->a & 0x8000u) != 0u ? -2 : 2);
}

ROUTINE(serges_tank_shot_set_speed) {
    run_cx4(g, obj16(g, SHOT_ANGLE), 0x0200u, 0x10u);
    take_speeds(g);
}

ROUTINE(serges_tank_split_piece_set_speed) {
    g->x = (uint8_t)(obj8(g, PIECE_DIRECTION) * 2u);
    run_cx4(g, rom16(g, SERGES_TANK_SPLIT_PIECE_SET_SPEED_DATA + g->x), 0x0300u, 0x10u);
    take_speeds(g);
}
