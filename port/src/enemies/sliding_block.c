#include "helpers.h"

#define BLOCK_LIMIT 0x33u
#define BLOCK_WAIT 0x35u
#define BLOCK_BREAKABLE 0x36u
#define BLOCK_PATH 0x37u
#define BLOCKS_AT_X 0x002Cu
#define BLOCKS_AT_Y 0x002Eu
#define PAST_ROOM 0x0E20u

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static bool first_time(Game *g) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        return false;
    }
    add_obj8(g, OBJ_STEP, 1);
    return true;
}

static void set_block_anim(Game *g, uint8_t number) {
    set_a8(g, number);
    sliding_block_set_anim(g);
}

static void change_blocks_here(Game *g, uint8_t kind) {
    set_a8(g, kind);
    change_blocks_at(g);
}

static void point_at_self(Game *g) {
    set_ram16(g, BLOCKS_AT_X, obj16(g, OBJ_X));
    set_ram16(g, BLOCKS_AT_Y, obj16(g, OBJ_Y));
}

static void tint(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | 0x0Au));
}

static void break_apart(Game *g) {
    set_a8(g, 1u);
    drop_random_item(g);
    sliding_block_spawn_debris(g);
    spawn_explosion(g);
}

static bool shot_to_bits(Game *g) {
    take_shot_hits(g);
    return !g->z && g->n;
}

ROUTINE(update_sliding_block) {
    if (obj8(g, OBJ_PARAM) & 0x80u) {
        sliding_block_left_behind(g);
    } else {
        sliding_block_states(g);
    }
}

ROUTINE(sliding_block_states) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sliding_block_start(g); break;
    case 2u: sliding_block_run(g); break;
    case 4u: sliding_block_remove(g); break;
    default: break;
    }
}

ROUTINE(sliding_block_start) {
    uint16_t at;
    uint16_t height;
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, BLOCK_BREAKABLE, 0u);
    set_obj8(g, OBJ_HEALTH, 0x14u);
    set_obj16(g, BLOCK_PATH, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    at = rom16(g, SLIDING_BLOCK_START_X + (obj8(g, OBJ_PARAM) & 0x7Fu) * 2u);
    set_obj16(g, OBJ_X, rom16(g, SLIDING_BLOCK_START_X + at));
    set_ram16(g, BLOCKS_AT_X, rom16(g, SLIDING_BLOCK_START_X + at));
    height = rom16(g, SLIDING_BLOCK_START_DATA + at);
    if (height & 0x8000u) {
        add_obj16(g, BLOCK_BREAKABLE, 1);
    }
    height &= 0x7FFFu;
    set_obj16(g, OBJ_Y, height);
    set_ram16(g, BLOCKS_AT_Y, height);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SLIDING_BLOCK_START_HITBOX);
    set_obj16(g, BLOCK_PATH, (uint16_t)(at + 4u));
    g->x &= 0xFFu;
    if (obj8(g, BLOCK_BREAKABLE) != 0u) {
        tint(g);
    }
    change_blocks_here(g, 1u);
    set_block_anim(g, 0u);
    draw_on_screen(g);
}

ROUTINE(sliding_block_run) {
    if (obj8(g, OBJ_PARAM) < 7u) {
        sliding_block_check_past(g);
        if (g->c) {
            remove_object(g);
            return;
        }
    }
    set_obj8(g, OBJ_CONTACT, 0u);
    push_player_out(g);
    touch_player(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: sliding_block_wait(g); break;
    case 0x02u: sliding_block_right(g); break;
    case 0x04u: sliding_block_left(g); break;
    case 0x06u: sliding_block_fall(g); break;
    case 0x08u: sliding_block_fall(g); break;
    case 0x0Au: sliding_block_pause(g); break;
    case 0x0Cu: sliding_block_stop(g); break;
    case 0x0Eu: sliding_block_close(g); break;
    default: break;
    }
    if (obj8(g, BLOCK_BREAKABLE) != 0u && shot_to_bits(g)) {
        set_obj8(g, OBJ_STATE, 4u);
        break_apart(g);
        return;
    }
    if (obj8(g, OBJ_CONTACT) & 1u) {
        carry_player(g);
    }
    if (obj8(g, OBJ_SUB_STATE) != 0u &&
        ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) | ram8(g, WRAM_PLAYER_CONTACT)) & 3u) == 3u) {
        set_a8(g, 0x7Fu);
        set_ram8(g, WRAM_PLAYER_DAMAGE, 0x7Fu);
        damage_player_knockback(g);
    }
    draw_on_screen(g);
}

ROUTINE(sliding_block_wait) {
    g->x = (uint8_t)((obj8(g, OBJ_PARAM) & 0x7Fu) * 2u);
    if (rom16(g, SLIDING_BLOCK_WAIT_DATA + g->x) < ram16(g, WRAM_PLAYER_X)) {
        sliding_block_next_move(g);
    }
}

ROUTINE(sliding_block_close) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_block_anim(g, 0u);
        sliding_block_next_move(g);
        return;
    }
    sliding_block_step_anim(g);
}

static void arrive(Game *g, uint32_t field) {
    set_obj16(g, field, obj16(g, BLOCK_LIMIT));
    sliding_block_reached(g);
}

ROUTINE(sliding_block_right) {
    if (first_time(g)) {
        set_obj16(g, OBJ_X_SPEED, 0x0280u);
        return;
    }
    move_object_x(g);
    if (obj16(g, BLOCK_LIMIT) < obj16(g, OBJ_X)) {
        arrive(g, OBJ_X);
    } else {
        sliding_block_step_anim(g);
    }
}

ROUTINE(sliding_block_left) {
    if (first_time(g)) {
        set_obj16(g, OBJ_X_SPEED, 0xFD80u);
        return;
    }
    move_object_x(g);
    if (obj16(g, BLOCK_LIMIT) >= obj16(g, OBJ_X)) {
        arrive(g, OBJ_X);
    } else {
        sliding_block_step_anim(g);
    }
}

ROUTINE(sliding_block_fall) {
    if (first_time(g)) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
        return;
    }
    move_brake_both(g);
    if (obj16(g, BLOCK_LIMIT) < obj16(g, OBJ_Y)) {
        arrive(g, OBJ_Y);
    } else {
        sliding_block_step_anim(g);
    }
}

ROUTINE(sliding_block_pause) {
    if (first_time(g)) {
        set_obj8(g, BLOCK_WAIT, 8u);
        return;
    }
    add_obj8(g, BLOCK_WAIT, -1);
    if (obj8(g, BLOCK_WAIT) == 0u) {
        sliding_block_next_move(g);
    } else {
        sliding_block_step_anim(g);
    }
}

ROUTINE(sliding_block_stop) {
    if (first_time(g)) {
        if (obj8(g, OBJ_VISIBLE) != 0u) {
            play_sound_here(g, 0x33u);
        }
        set_block_anim(g, 1u);
        return;
    }
    sliding_block_close(g);
}

ROUTINE(sliding_block_remove) {
    remove_object(g);
}

ROUTINE(sliding_block_left_behind) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sliding_block_left_behind_start(g); break;
    case 2u: sliding_block_left_behind_run(g); break;
    case 4u: sliding_block_remove(g); break;
    default: break;
    }
}

ROUTINE(sliding_block_left_behind_start) {
    init_object(g);
    tint(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SLIDING_BLOCK_START_HITBOX);
    set_block_anim(g, 0u);
    draw_on_screen(g);
}

ROUTINE(sliding_block_left_behind_run) {
    sliding_block_check_past(g);
    if (g->c) {
        remove_object(g);
        return;
    }
    if (shot_to_bits(g)) {
        set_obj8(g, OBJ_STATE, 4u);
        point_at_self(g);
        change_blocks_here(g, 1u);
        break_apart(g);
        return;
    }
    draw_on_screen(g);
}

static void follow_path(Game *g, uint16_t at) {
    uint16_t height;
    point_at_self(g);
    g->a = 2u;
    change_blocks_at(g);
    set_obj16(g, OBJ_X, rom16(g, SLIDING_BLOCK_START_X + at));
    set_obj16(g, OBJ_LAST_X, rom16(g, SLIDING_BLOCK_START_X + at));
    set_ram16(g, BLOCKS_AT_X, rom16(g, SLIDING_BLOCK_START_X + at));
    height = rom16(g, SLIDING_BLOCK_START_DATA + at);
    if (height & 0x8000u) {
        add_obj16(g, BLOCK_BREAKABLE, 1);
    }
    height &= 0x7FFFu;
    set_obj16(g, OBJ_Y, height);
    set_obj16(g, OBJ_LAST_Y, height);
    set_ram16(g, BLOCKS_AT_Y, height);
    set_phase(g, rom8(g, SLIDING_BLOCK_NEXT_MOVE_SUB_STATE + at));
    if (obj8(g, BLOCK_BREAKABLE) != 0u) {
        tint(g);
    }
    set_obj16(g, BLOCK_LIMIT, rom16(g, SLIDING_BLOCK_NEXT_MOVE_DATA_2 + at));
    set_obj16(g, BLOCK_PATH, (uint16_t)(at + 7u));
    g->x = (uint8_t)at;
    change_blocks_here(g, 1u);
}

ROUTINE(sliding_block_next_move) {
    uint16_t at = obj16(g, BLOCK_PATH);
    uint8_t kind = rom8(g, SLIDING_BLOCK_START_X + at);
    g->x = at;
    if (kind & 0x80u) {
        if (obj8(g, BLOCK_BREAKABLE) != 0u) {
            sliding_block_leave_copy(g);
        }
        set_obj8(g, OBJ_STATE, 4u);
        point_at_self(g);
        g->x &= 0xFFu;
        change_blocks_here(g, 2u);
        return;
    }
    if (kind != 0u) {
        set_phase(g, kind);
        set_obj16(g, BLOCK_LIMIT, rom16(g, SLIDING_BLOCK_NEXT_MOVE_DATA + at));
        set_obj16(g, BLOCK_PATH, (uint16_t)(at + 3u));
        g->x &= 0xFFu;
        return;
    }
    at = (uint16_t)(at + 1u);
    g->x = at;
    if (obj8(g, BLOCK_BREAKABLE) != 0u) {
        sliding_block_leave_copy(g);
        g->x = at;
    }
    set_obj8(g, BLOCK_BREAKABLE, 0u);
    follow_path(g, at);
}

ROUTINE(sliding_block_reached) {
    uint8_t kind = rom8(g, SLIDING_BLOCK_START_X + obj16(g, BLOCK_PATH));
    g->x = (uint8_t)obj16(g, BLOCK_PATH);
    set_phase(g, (kind == 0u || (kind & 0x80u)) ? 0x0Cu : 0x0Au);
}

ROUTINE(sliding_block_set_anim) {
    set_anim(g);
}

ROUTINE(sliding_block_step_anim) {
    step_anim(g);
}

ROUTINE(sliding_block_leave_copy) {
    find_enemy_slot(g);
    if (g->z) {
        uint16_t copy = g->x;
        add_ram8(g, copy + OBJ_ACTIVE, 1);
        set_ram8(g, copy + OBJ_TYPE, 0x39u);
        set_ram8(g, copy + OBJ_PARAM, 0x80u);
        copy_look(g);
        set_ram8(g, copy + OBJ_HEALTH, obj8(g, OBJ_HEALTH));
        copy_position(g);
    }
}

ROUTINE(sliding_block_spawn_debris) {
    for (int i = 7; i >= 0; i--) {
        uint16_t piece;
        g->y = (uint16_t)i;
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        piece = g->x;
        add_ram8(g, piece + OBJ_ACTIVE, 1);
        set_ram8(g, piece + OBJ_TYPE, 0x37u);
        if (i == 0) {
            set_ram8(g, piece + OBJ_PARAM, 0x95u);
        } else {
            set_ram8(g, piece + OBJ_PARAM, (uint8_t)(((random8(g) & 3u) + 0x11u) | 0x80u));
        }
        set_ram8(g, piece + OBJ_ATTR, obj8(g, OBJ_ATTR));
        copy_position(g);
        g->y = (uint16_t)(i - 1);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE_RETURNS(sliding_block_check_past, OUT_A8 | OUT_CARRY) {
    g->a = ram16(g, WRAM_PLAYER_X);
    g->c = g->a >= PAST_ROOM;
}
