#include "common.h"

#define BUSTER_HEALTH 0x20u

static void next_combo_step(Game *g, uint8_t step) {
    set_obj8(g, PLAYER_COMBO_STEP, step);
    set_obj8(g, PLAYER_COMBO_TIMER, 0x14u);
}

static void count_combo_time(Game *g) {
    if (count_down(g, PLAYER_COMBO_TIMER) == 0u) {
        set_obj8(g, PLAYER_COMBO_STEP, 0u);
    }
}

static uint8_t arrows(const Game *g) {
    return (uint8_t)(obj8(g, PLAYER_PAD_HELD + 1u) & 0x0Fu);
}

ROUTINE(check_combo_flag) {
    if (obj8(g, PLAYER_MOVE_FLAGS) & 0x20u) {
        clear_bits(g, PLAYER_MOVE_FLAGS, 0x20u);
        enter_state(g, 0x58u);
    }
}

ROUTINE(check_combo_input) {
    g->x = obj8(g, PLAYER_COMBO_STEP);
    switch (g->x) {
    case 0u: combo_step_0(g); break;
    case 2u: combo_step_1(g); break;
    case 4u: combo_step_2(g); break;
    case 6u: combo_step_3(g); break;
    default: break;
    }
}

ROUTINE(combo_step_0) {
    set_a8(g, facing_right(g) ? PAD_RIGHT : PAD_LEFT);
    check_combo_step_1(g);
}

ROUTINE(check_combo_step_1) {
    if (arrows(g) == (uint8_t)g->a) {
        next_combo_step(g, 2u);
    }
}

ROUTINE(combo_step_1) {
    count_combo_time(g);
    if (arrows(g) == PAD_DOWN) {
        next_combo_step(g, 4u);
    }
}

ROUTINE(combo_step_2) {
    count_combo_time(g);
    if (arrows(g) == (facing_right(g) ? (PAD_DOWN | PAD_RIGHT) : (PAD_DOWN | PAD_LEFT))) {
        next_combo_step(g, 6u);
    }
}

ROUTINE(combo_step_3) {
    uint8_t last;
    uint8_t released;
    count_combo_time(g);
    last = obj8(g, PLAYER_PAD_LAST + 1u);
    released = (uint8_t)((last ^ obj8(g, PLAYER_PAD_HELD + 1u)) & last);
    if ((released & PAD_SHOOT) == 0u && !pressed(g, PAD_SHOOT)) {
        return;
    }
    check_combo_allowed(g);
    if (g->z) {
        enter_state(g, 0x42u);
        set_bits(g, PLAYER_SHOT_FLAGS, 0x01u);
        set_obj8(g, PLAYER_COMBO_STEP, 0u);
    }
}

ROUTINE(check_combo_allowed) {
    uint8_t state = obj8(g, PLAYER_SUB_STATE);
    g->z = obj8(g, PLAYER_COMBO_BUSY) == 0u && obj8(g, PLAYER_BIG_SHOT_COUNT) == 0u && obj8(g, PLAYER_WEAPON) == 0u
        && obj8(g, PLAYER_HEALTH) == BUSTER_HEALTH && (ram8(g, WRAM_UPPERCUT) & 0x80u) != 0u
        && (state == 0x00u || state == 0x02u || state == 0x04u || state == 0x0Au || state == 0x14u);
}

ROUTINE(fire_combo_shot) {
    find_shot_slot(g);
    if (g->z) {
        activate_slot(g);
        set_obj8(g, PLAYER_SHOT_COUNT, (uint8_t)(obj8(g, PLAYER_SHOT_COUNT) + 1u));
        set_a8(g, 4u);
        set_field8(g, g->x, OBJ_TYPE, 4u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_combo_effect) {
    find_effect_slot(g);
    if (g->z) {
        activate_slot(g);
        set_field8(g, g->x, OBJ_TYPE, 0x44u);
        set_a8(g, 0x80u);
        set_ram8(g, 0x1F3Fu, (uint8_t)(ram8(g, 0x1F3Fu) | 0x80u));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(player_move_x) {
    move_object_x(g);
}

ROUTINE(player_move_y) {
    move_object_y(g);
}

ROUTINE(player_move_brake) {
    move_brake_both(g);
}

ROUTINE(player_move) {
    move_object(g);
}

ROUTINE(slow_push) {
    uint16_t push = obj16(g, PLAYER_SLOPE_PUSH);
    if (push == 0u) {
        return;
    }
    if (push & 0x8000u) {
        push = (uint16_t)(push + 8u);
        if ((push & 0x8000u) == 0u) {
            push = 0u;
        }
    } else {
        push = (uint16_t)(push - 8u);
        if (push & 0x8000u) {
            push = 0u;
        }
    }
    set_obj16(g, PLAYER_SLOPE_PUSH, push);
}

ROUTINE(apply_push) {
    uint16_t push = obj16(g, PLAYER_SLOPE_PUSH);
    uint32_t low = (uint32_t)push + obj16(g, PLAYER_X_SUB);
    set_obj16(g, PLAYER_X_SUB, (uint16_t)low);
    set_obj8(g, PLAYER_X + 1u, (uint8_t)(obj8(g, PLAYER_X + 1u) + ((push & 0x8000u) ? 0xFFu : 0u) + (low >> 16)));
}
