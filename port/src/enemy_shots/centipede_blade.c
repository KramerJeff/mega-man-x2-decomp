#include "common.h"
#include "cx4.h"

#define BLADE_TIMER 0x37u
#define BLADE_ANGLE 0x38u
#define BLADE_ANGLE_HIGH 0x39u
#define BLADE_SPEED 0x3Au
#define BLADE_TURN 0x3Cu
#define BLADE_TARGET_X OBJ_PROBE_X
#define BLADE_TARGET_Y OBJ_WALL_TILE
#define BLADES_READY (WRAM_SCENE_VARS)
#define BLADES_CHECKED_IN (WRAM_SCENE_VARS + 1u)
#define BLADES_STOP (WRAM_SCENE_VARS + 2u)
#define BLADES_DELAY (WRAM_SCENE_VARS + 3u)

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static uint8_t blade_bit(const Game *g) {
    uint8_t param = obj8(g, OBJ_PARAM);
    if (param > 0x80u) {
        return 1u;
    }
    return (uint8_t)(param < 8u ? 1u << param : 0u);
}

static void clear_ready(Game *g) {
    g->x = 0xFFu;
    set_a8(g, blade_bit(g));
    set_ram8(g, BLADES_READY, (uint8_t)(ram8(g, BLADES_READY) & ~blade_bit(g)));
}

static void check_in(Game *g) {
    g->x = 0xFFu;
    set_a8(g, blade_bit(g));
    set_ram8(g, BLADES_CHECKED_IN, (uint8_t)(ram8(g, BLADES_CHECKED_IN) | blade_bit(g)));
}

static void clear_cx4_high(Game *g) {
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
}

static void set_cx4_speeds(Game *g, uint32_t x_from, uint32_t y_from) {
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, x_from));
    g->a = negate16(reg_read16(g, y_from));
    set_obj16(g, OBJ_Y_SPEED, g->a);
}

static uint16_t mirrored(uint16_t value, bool mirror) {
    return mirror ? negate16(value) : value;
}

static uint16_t magnitude(uint16_t value) {
    return mirrored(value, (value & 0x8000u) != 0u);
}

static uint16_t way_home_x(Game *g) {
    return (uint16_t)(peek16(g, (uint32_t)g->x + OBJ_X) + ram16(g, 0x0000u) - obj16(g, OBJ_X));
}

static uint16_t way_home_y(Game *g) {
    return (uint16_t)(peek16(g, (uint32_t)g->x + OBJ_Y) + ram16(g, 0x0002u) - obj16(g, OBJ_Y));
}

static void find_hand(Game *g) {
    centipede_blade_hand_offset(g);
    g->x = obj16(g, OBJ_SPAWN_FLAG);
}

ROUTINE(update_centipede_blade) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: centipede_blade_start(g); break;
    case 2u: centipede_blade_run(g); break;
    case 4u: centipede_blade_remove(g); break;
    case 6u: centipede_blade_drop(g); break;
    default: break;
    }
}

ROUTINE(centipede_blade_start) {
    uint16_t owner;
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_HEALTH, 6u);
    set_ram8(g, BLADES_READY, 0u);
    set_ram8(g, BLADES_CHECKED_IN, 0u);
    set_ram8(g, BLADES_DELAY, 0u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Fu);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & ~0x0Eu) | ram8(g, WRAM_SPRITE_SET_ATTR + 72u)));
    centipede_blade_hand_offset(g);
    add_obj16(g, OBJ_X, ram16(g, 0x0000u));
    add_obj16(g, OBJ_Y, ram16(g, 0x0002u));
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    set_obj16(g, BLADE_ANGLE, rom16(g, CENTIPEDE_BLADE_START_DATA_2 + g->x));
    set_obj16(g, OBJ_HITBOX, (uint16_t)CENTIPEDE_BLADE_START_HITBOX);
    set_obj8(g, OBJ_GROUP, 0u);
    owner = obj16(g, OBJ_SPAWN_FLAG);
    g->c = (peek8(g, (uint32_t)owner + OBJ_HEALTH) & 0x7Fu) >= 0x10u;
    if (!g->c) {
        set_obj8(g, OBJ_GROUP, 0x40u);
    }
    g->x = obj8(g, OBJ_PARAM);
    start_anim(g, rom8(g, CENTIPEDE_BLADE_START_DATA + g->x));
    draw_on_screen(g);
}

ROUTINE(centipede_blade_run) {
    if (ram8(g, BLADES_STOP) != 0u) {
        set_obj8(g, OBJ_STATE, 6u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: centipede_blade_fly_out(g); break;
    case 2u: centipede_blade_surround(g); break;
    case 4u: centipede_blade_orbit(g); break;
    case 6u: centipede_blade_strike(g); break;
    case 8u: centipede_blade_return(g); break;
    case 10u: centipede_blade_wait_recall(g); break;
    default: break;
    }
    take_shot_hits(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

ROUTINE(centipede_blade_fly_out) {
    uint16_t speed;
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_HEALTH, 0u);
        set_obj16(g, BLADE_SPEED, 0x0400u);
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        add_obj8(g, OBJ_HEALTH, 1);
        set_a8(g, 2u);
        set_phase(g, 2u);
        return;
    }
    centipede_blade_set_speed(g);
    move_object(g);
    set_obj16(g, BLADE_ANGLE, (uint16_t)((obj16(g, BLADE_ANGLE) + 4u) & 0x01FFu));
    speed = (uint16_t)(obj16(g, BLADE_SPEED) + 0x40u);
    if (speed >= 0x0800u) {
        speed = 0x0800u;
    }
    set_obj16(g, BLADE_SPEED, speed);
    step_anim(g);
}

ROUTINE(centipede_blade_surround) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: centipede_blade_check_in(g); break;
    case 2u: centipede_blade_wait_all(g); break;
    case 4u: centipede_blade_turn(g); break;
    case 6u: centipede_blade_close_in(g); break;
    default: break;
    }
}

ROUTINE(centipede_blade_check_in) {
    uint8_t param;
    set_obj8(g, OBJ_STEP, 2u);
    centipede_blade_set_ready(g);
    param = obj8(g, OBJ_PARAM);
    set_a8(g, param);
    if (param < 2u) {
        return;
    }
    if (param == 3u || (obj8(g, OBJ_GROUP) & 0x40u) == 0u) {
        set_a8(g, 0x0Au);
        set_phase(g, 0x0Au);
    }
}

ROUTINE(centipede_blade_wait_all) {
    if (ram8(g, BLADES_READY) != 0x0Fu) {
        return;
    }
    set_obj8(g, OBJ_STEP, 4u);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 4u);
    set_obj16(g, OBJ_X, (uint16_t)(rom16(g, CENTIPEDE_BLADE_WAIT_ALL_DATA + g->x) + ram16(g, WRAM_PLAYER_X)));
    set_obj16(g, OBJ_Y, (uint16_t)(rom16(g, CENTIPEDE_BLADE_WAIT_ALL_DATA_2 + g->x) + ram16(g, WRAM_PLAYER_Y)));
    g->x >>= 1;
    set_obj16(g, BLADE_ANGLE, rom16(g, CENTIPEDE_BLADE_WAIT_ALL_DATA_3 + g->x));
    set_obj16(g, BLADE_SPEED, 0x0400u);
    centipede_blade_set_speed(g);
}

ROUTINE(centipede_blade_turn) {
    uint16_t off;
    centipede_blade_move_with_player(g);
    centipede_blade_aim(g);
    off = (uint16_t)(reg_read16(g, CX4_SPEED) - obj16(g, BLADE_ANGLE) + 5u);
    if (off < 0x0Au) {
        g->a = off;
        set_obj8(g, OBJ_STEP, 6u);
        return;
    }
    set_obj16(g, BLADE_ANGLE, (uint16_t)((obj16(g, BLADE_ANGLE) + 4u) & 0x01FFu));
    centipede_blade_set_speed(g);
    move_object(g);
    step_anim(g);
}

ROUTINE(centipede_blade_close_in) {
    centipede_blade_move_with_player(g);
    centipede_blade_check_near(g);
    if (!g->c) {
        centipede_blade_offset_to_player(g);
        add_obj16(g, OBJ_X, reg_read16(g, CX4_X));
        add_obj16(g, OBJ_Y, reg_read16(g, CX4_Y));
        g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
        set_obj16(g, BLADE_ANGLE, rom16(g, CENTIPEDE_BLADE_CLOSE_IN_DATA + g->x));
        set_obj16(g, BLADE_SPEED, 0x2000u);
        set_a8(g, 4u);
        set_phase(g, 4u);
        return;
    }
    centipede_blade_aim(g);
    set_obj8(g, BLADE_ANGLE, reg_read8(g, CX4_SPEED));
    set_obj8(g, BLADE_ANGLE_HIGH, reg_read8(g, CX4_SPEED + 1u));
    centipede_blade_set_speed(g);
    move_object(g);
    step_anim(g);
}

ROUTINE(centipede_blade_orbit) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: centipede_blade_orbit_ready(g); break;
    case 2u: centipede_blade_orbit_wait_all(g); break;
    case 4u: centipede_blade_orbit_spin(g); break;
    default: break;
    }
}

ROUTINE(centipede_blade_orbit_ready) {
    set_obj8(g, OBJ_STEP, 2u);
    check_in(g);
}

ROUTINE(centipede_blade_orbit_wait_all) {
    uint8_t everyone = (obj8(g, OBJ_GROUP) & 0x40u) != 0u ? 7u : 3u;
    set_a8(g, everyone);
    if (ram8(g, BLADES_CHECKED_IN) == everyone) {
        uint8_t delay = ram8(g, BLADES_DELAY);
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, BLADE_TIMER, delay);
        if (delay == 0u) {
            delay = (uint8_t)((ram8(g, WRAM_FRAME_COUNTER) & 0x3Fu) + 0x3Cu);
            set_obj8(g, BLADE_TIMER, delay);
            set_ram8(g, BLADES_DELAY, delay);
        }
        set_obj16(g, BLADE_TURN, 8u);
    }
    centipede_blade_move_with_player(g);
    step_anim(g);
}

ROUTINE(centipede_blade_orbit_spin) {
    add_obj8(g, BLADE_TIMER, -1);
    if (obj8(g, BLADE_TIMER) == 0u) {
        set_a8(g, 6u);
        set_phase(g, 6u);
        return;
    }
    if ((obj8(g, BLADE_TIMER) & 0x0Fu) == 0u) {
        play_sound_here(g, 0x52u);
    }
    centipede_blade_circle_player(g);
    step_anim(g);
}

ROUTINE(centipede_blade_strike) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: centipede_blade_strike_aim(g); break;
    case 2u: centipede_blade_strike_pause(g); break;
    case 4u: centipede_blade_strike_fly(g); break;
    case 6u: centipede_blade_strike_wait(g); break;
    default: break;
    }
}

ROUTINE(centipede_blade_strike_aim) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, BLADE_TIMER, 0x1Eu);
    set_obj16(g, BLADE_TARGET_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, BLADE_TARGET_Y, ram16(g, WRAM_PLAYER_Y));
    centipede_blade_strike_pause(g);
}

ROUTINE(centipede_blade_strike_pause) {
    add_obj8(g, BLADE_TIMER, -1);
    if (obj8(g, BLADE_TIMER) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, BLADE_TIMER, 7u);
        centipede_blade_aim_strike(g);
    }
    step_anim(g);
}

ROUTINE(centipede_blade_strike_fly) {
    add_obj8(g, BLADE_TIMER, -1);
    if (obj8(g, BLADE_TIMER) == 0u) {
        set_obj8(g, OBJ_STEP, 6u);
        play_sound_here(g, 0x53u);
        set_obj8(g, BLADE_TIMER, 0x1Eu);
    }
    move_object(g);
    step_anim(g);
}

ROUTINE(centipede_blade_strike_wait) {
    add_obj8(g, BLADE_TIMER, -1);
    if (obj8(g, BLADE_TIMER) == 0u) {
        set_ram8(g, BLADES_READY, 0xFFu);
        set_a8(g, 8u);
        set_phase(g, 8u);
        return;
    }
    step_anim(g);
}

ROUTINE(centipede_blade_return) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        set_a8(g, ram8(g, BLADES_READY));
        if ((uint8_t)g->a == 0xF0u) {
            set_obj8(g, OBJ_STATE, 4u);
        }
        return;
    }
    centipede_blade_aim_home(g);
    move_object(g);
    centipede_blade_check_home(g);
    if (g->c) {
        step_anim(g);
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    play_sound_here(g, 0x53u);
    find_hand(g);
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, 0x0000u) + peek16(g, (uint32_t)g->x + OBJ_X)));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, 0x0002u) + peek16(g, (uint32_t)g->x + OBJ_Y)));
    clear_ready(g);
}

ROUTINE(centipede_blade_wait_recall) {
    set_a8(g, ram8(g, BLADES_READY));
    if ((uint8_t)g->a == 0xFFu) {
        set_a8(g, 8u);
        set_phase(g, 8u);
    }
}

ROUTINE(centipede_blade_remove) {
    remove_enemy(g);
}

ROUTINE(centipede_blade_drop) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: centipede_blade_drop_start(g); break;
    case 2u: centipede_blade_drop_fall(g); break;
    default: break;
    }
    g->c = (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
    if (g->c) {
        draw_on_screen(g);
    }
}

ROUTINE(centipede_blade_drop_start) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    random(g);
    set_obj16(g, OBJ_X_SPEED, (uint16_t)((g->a & 0x03FFu) + 0xFE00u));
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
}

ROUTINE(centipede_blade_drop_fall) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    move_brake_both(g);
    step_anim(g);
}

ROUTINE(centipede_blade_set_speed) {
    reg_write16(g, CX4_X, obj16(g, BLADE_ANGLE));
    reg_write16(g, CX4_Y, obj16(g, BLADE_SPEED));
    clear_cx4_high(g);
    call_cx4(g, 0x10u);
    set_cx4_speeds(g, CX4_SPEED, CX4_X_SPEED);
}

ROUTINE(centipede_blade_aim) {
    centipede_blade_offset_to_player(g);
    call_cx4(g, 0x1Fu);
}

ROUTINE(centipede_blade_check_near) {
    uint16_t distance;
    centipede_blade_offset_to_player(g);
    distance = reg_read16(g, CX4_X);
    if (distance & 0x8000u) {
        reg_write16(g, CX4_X, negate16(distance));
    }
    distance = reg_read16(g, CX4_Y);
    if (distance & 0x8000u) {
        reg_write16(g, CX4_Y, negate16(distance));
    }
    clear_cx4_high(g);
    call_cx4(g, 0x15u);
    g->a = reg_read16(g, CX4_X);
    g->c = g->a >= 0x000Cu;
}

ROUTINE(centipede_blade_offset_to_player) {
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    reg_write16(g, CX4_X, (uint16_t)(sign8(rom8(g, CENTIPEDE_BLADE_OFFSET_TO_PLAYER_DATA + g->x))
        + ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)));
    g->a = (uint16_t)(sign8(rom8(g, CENTIPEDE_BLADE_OFFSET_TO_PLAYER_DATA_2 + g->x))
        + ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y));
    reg_write16(g, CX4_Y, g->a);
    clear_cx4_high(g);
}

ROUTINE(centipede_blade_move_with_player) {
    add_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X) - ram16(g, WRAM_PLAYER_LAST_X));
    add_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y) - ram16(g, WRAM_PLAYER_LAST_Y));
}

ROUTINE(centipede_blade_circle_player) {
    centipede_blade_set_speed(g);
    set_obj16(g, OBJ_X, (uint16_t)(sign8(obj8(g, OBJ_X_SPEED + 1u)) + ram16(g, WRAM_PLAYER_X)));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) - sign8(obj8(g, OBJ_Y_SPEED + 1u))));
    set_obj16(g, BLADE_ANGLE, (uint16_t)((obj16(g, BLADE_ANGLE) + obj16(g, BLADE_TURN)) & 0x01FFu));
    g->a = ram16(g, WRAM_FRAME_COUNTER);
    if ((g->a & 0x0003u) == 0u) {
        add_obj16(g, BLADE_TURN, 1);
        g->a = 0x0010u;
        if (obj16(g, BLADE_TURN) > 0x0010u) {
            set_obj16(g, BLADE_TURN, 0x0010u);
        }
    }
}

ROUTINE(centipede_blade_aim_strike) {
    reg_write16(g, CX4_X, (uint16_t)(obj16(g, BLADE_TARGET_X) - obj16(g, OBJ_X)));
    reg_write16(g, CX4_Y, (uint16_t)(obj16(g, BLADE_TARGET_Y) - obj16(g, OBJ_Y)));
    reg_write16(g, CX4_SPEED, 0x0400u);
    clear_cx4_high(g);
    reg_write8(g, CX4_SPEED_HIGH, 0u);
    call_cx4(g, 0x0Du);
    set_cx4_speeds(g, CX4_X_SPEED, CX4_Y_SPEED);
}

ROUTINE(centipede_blade_set_ready) {
    g->x = 0xFFu;
    set_a8(g, blade_bit(g));
    set_ram8(g, BLADES_READY, (uint8_t)(ram8(g, BLADES_READY) | blade_bit(g)));
}

ROUTINE(centipede_blade_aim_home) {
    find_hand(g);
    reg_write16(g, CX4_X, way_home_x(g));
    reg_write16(g, CX4_Y, way_home_y(g));
    reg_write16(g, CX4_SPEED, 0x0400u);
    g->x &= 0xFFu;
    clear_cx4_high(g);
    reg_write8(g, CX4_SPEED_HIGH, 0u);
    call_cx4(g, 0x0Du);
    set_cx4_speeds(g, CX4_X_SPEED, CX4_Y_SPEED);
}

ROUTINE(centipede_blade_hand_offset) {
    uint8_t flip = obj8(g, OBJ_ATTR);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    set_ram16(g, 0x0000u, mirrored(sign8(rom8(g, CENTIPEDE_BLADE_HAND_OFFSET_DATA + g->x)), (flip & 0x40u) != 0u));
    g->a = mirrored(sign8(rom8(g, CENTIPEDE_BLADE_HAND_OFFSET_DATA_2 + g->x)), (flip & 0x80u) != 0u);
    set_ram16(g, 0x0002u, g->a);
}

ROUTINE(centipede_blade_check_home) {
    find_hand(g);
    reg_write16(g, CX4_X, magnitude(way_home_x(g)));
    reg_write16(g, CX4_Y, magnitude(way_home_y(g)));
    g->x &= 0xFFu;
    clear_cx4_high(g);
    call_cx4(g, 0x15u);
    g->a = reg_read16(g, CX4_X);
    g->c = g->a >= 0x000Cu;
}
