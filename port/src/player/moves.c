#include "common.h"

#define ARMOUR_SLOTS 0x0AE8u
#define ARMOUR_SLOT_BYTES 0x20u
#define ARMOUR_SPRITES 0x18u
#define ARMOUR_GROUP 0x5Du
#define POSE_ENDED 0x49u
#define SPEED_RUN_DASH 0x0375u
#define SIDES (PAD_RIGHT | PAD_LEFT)

static bool pose_runs_out(Game *g) {
    return (obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) == 0u && (count_down(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u;
}

ROUTINE(step_anim_or_end_shot) {
    uint8_t base = (uint8_t)g->a;
    if (pose_runs_out(g)) {
        uint8_t timer = obj8(g, PLAYER_ANIM_TIMER);
        set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, POSE_ENDED);
        set_anim_here(g, (uint8_t)((obj8(g, PLAYER_FRAME_FLAGS) & 0x0Fu) + base));
        set_obj8(g, PLAYER_ANIM_TIMER, timer);
    }
    player_step_anim(g);
}

ROUTINE(step_anim_or_set) {
    if (pose_runs_out(g)) {
        player_set_anim(g);
        set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, POSE_ENDED);
        return;
    }
    player_step_anim(g);
}

ROUTINE(read_facing) {
    if (held(g, PAD_LEFT)) {
        set_obj8(g, PLAYER_FACING, 0u);
    } else if (held(g, PAD_RIGHT)) {
        set_obj8(g, PLAYER_FACING, FACING_RIGHT);
    }
    g->z = !held(g, SIDES);
}

ROUTINE(set_armour_sprites) {
    set_obj8(g, PLAYER_SPRITE_SET, (ram8(g, WRAM_ARMOUR) & 1u) != 0u ? ARMOUR_SPRITES : 0u);
    for (uint32_t part = 0u; part < 3u; part++) {
        uint32_t slot = ARMOUR_SLOTS + part * ARMOUR_SLOT_BYTES;
        set_ram8(g, slot + OBJ_GROUP, ARMOUR_GROUP);
        set_ram8(g, slot + OBJ_STATE, 0u);
    }
}

ROUTINE(check_forced_state) {
    uint8_t answer = obj8(g, PLAYER_SUB_STATE);
    if (answer == 0x58u) {
        answer = obj8(g, PLAYER_FORCED_STATE) == 0x8Cu ? 1u : 0u;
        g->z = answer == 0u;
    } else {
        g->z = answer == 0x0Cu;
    }
    set_a8(g, answer);
}

ROUTINE(player_to_stand) {
    set_obj8(g, PLAYER_DASHING, 0u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, PLAYER_SUB_STATE, 0u);
    set_obj8(g, PLAYER_STEP, 0u);
}

ROUTINE(player_to_walk) {
    set_obj8(g, PLAYER_DASHING, 0u);
    enter_state(g, 0x04u);
}

static void jump_from_walk(Game *g) {
    uint16_t speed = obj16(g, PLAYER_X_SPEED);
    if (speed & 0x8000u) {
        speed = (uint16_t)(0u - speed);
    }
    set_obj16(g, PLAYER_RUN_SPEED, speed);
    if (speed != 0x01C8u && speed != 0x0198u) {
        set_state_speed(g);
        return;
    }
    set_obj16(g, PLAYER_Y_SPEED, speed == 0x01C8u ? 0x0621u : 0x05C9u);
    set_obj8(g, PLAYER_Y_ACCEL, 0x40u);
}

ROUTINE(player_to_jump) {
    bool walking = obj8(g, PLAYER_SUB_STATE) == 0x04u;
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 8u);
    enter_state(g, 0x06u);
    if (walking) {
        jump_from_walk(g);
    } else if (obj8(g, PLAYER_DASHING) != 0u) {
        set_obj16(g, PLAYER_RUN_SPEED, SPEED_RUN_DASH);
        set_state_speed(g);
    } else {
        set_state_speed(g);
        player_set_run_speed(g);
    }
}

ROUTINE(player_to_fall) {
    enter_state(g, 0x08u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 8u);
}

ROUTINE(player_to_land) {
    set_obj8(g, PLAYER_DASHING, 0u);
    set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    enter_state(g, 0x0Au);
}

ROUTINE(player_to_hurt) {
    set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
    enter_state(g, 0x0Eu);
}

ROUTINE(player_to_wall_kick) {
    set_obj8(g, PLAYER_DASHING, 0u);
    set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
    set_obj8(g, PLAYER_NEXT_FACING, (uint8_t)(g->y ^ FACING_RIGHT));
    enter_state(g, 0x10u);
}

ROUTINE(player_to_wall_slide) {
    set_obj8(g, PLAYER_DASHING, 0u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
    enter_state(g, 0x12u);
}

ROUTINE(player_to_dash) {
    enter_state(g, 0x14u);
}

ROUTINE(player_to_air_dash) {
    enter_state(g, 0x54u);
}

ROUTINE(player_to_dash_end) {
    enter_state(g, 0x20u);
}

ROUTINE(player_to_air_dash_end) {
    if (on_floor(g)) {
        player_to_dash_end(g);
    } else {
        enter_state(g, 0x56u);
    }
}

ROUTINE(player_to_no_state) {
    enter_state(g, 0x18u);
}

ROUTINE(player_to_death) {
    set_obj8(g, PLAYER_HEALTH, 0x80u);
    set_obj8(g, PLAYER_INVULNERABLE, 0x80u);
    set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
    enter_state(g, 0x0Cu);
}

ROUTINE(player_to_leave_stage) {
    enter_state(g, 0x1Au);
}

ROUTINE(player_to_first_shot) {
    enter_state(g, 0x4Au);
}

ROUTINE(player_to_second_shot) {
    enter_state(g, 0x4Cu);
}

ROUTINE(player_to_air_first_shot) {
    enter_state(g, 0x4Eu);
}

ROUTINE(player_to_air_second_shot) {
    enter_state(g, 0x50u);
}

ROUTINE(player_to_ladder) {
    set_obj16(g, PLAYER_SLOPE_PUSH, 0u);
    enter_state(g, 0x24u);
}

ROUTINE(player_to_ladder_top) {
    enter_state(g, 0x26u);
}

ROUTINE(player_to_ladder_down) {
    enter_state(g, 0x28u);
}

ROUTINE(player_to_ladder_climb) {
    enter_state(g, 0x2Au);
}

ROUTINE(player_to_water_jump) {
    enter_state(g, 0x48u);
}

ROUTINE(check_dash_tap) {
    if (ram8(g, WRAM_STAGE_END) != 0u) {
        return;
    }
    g->x = obj8(g, PLAYER_DASH_TAP_STEP);
    switch (g->x) {
    case 0u: dash_tap_first(g); break;
    case 2u: dash_tap_second(g); break;
    default: break;
    }
}

ROUTINE(dash_tap_first) {
    uint8_t side = (uint8_t)(obj8(g, PLAYER_PAD_PRESSED + 1u) & SIDES);
    if (side != 0u) {
        set_obj8(g, PLAYER_DASH_TAP_SIDE, side);
        set_obj8(g, PLAYER_DASH_TAP_STEP, 2u);
        set_obj8(g, PLAYER_DASH_TAP_TIMER, 0x0Cu);
    }
}

static void note_wall_beside(Game *g) {
    if ((obj8(g, PLAYER_CONTACT) & 0x80u) == 0u) {
        check_walls(g);
        if (!g->c) {
            return;
        }
    }
    set_obj8(g, PLAYER_WALL_DASH_TIMER, 0x0Au);
}

static bool dashes_by_tap(Game *g) {
    uint8_t state = obj8(g, PLAYER_SUB_STATE);
    if (state == 0x02u || state == 0x08u) {
        note_wall_beside(g);
    }
    check_can_dash(g);
    if (g->z) {
        read_facing(g);
        clear_bits(g, PLAYER_SHOT_FLAGS, 0x40u);
        player_to_dash(g);
        return true;
    }
    check_can_air_dash(g);
    if (g->z) {
        read_facing(g);
        clear_bits(g, PLAYER_SHOT_FLAGS, 0x40u);
        player_to_air_dash(g);
        return true;
    }
    return false;
}

ROUTINE(dash_tap_second) {
    if (pressed(g, obj8(g, PLAYER_DASH_TAP_SIDE)) && dashes_by_tap(g)) {
        return;
    }
    if (count_down(g, PLAYER_DASH_TAP_TIMER) == 0u) {
        set_obj8(g, PLAYER_DASH_TAP_STEP, 0u);
    }
}

static void answer_if_wall_is_clear(Game *g, bool may_dash) {
    if (may_dash) {
        check_wall_ahead(g);
        may_dash = !g->c;
    }
    set_a8(g, may_dash ? 0u : 1u);
    g->z = may_dash;
}

ROUTINE(check_can_dash) {
    uint8_t state = obj8(g, PLAYER_SUB_STATE);
    answer_if_wall_is_clear(g, state == 0x00u || state == 0x02u || state == 0x04u || state == 0x0Au);
}

ROUTINE(check_can_air_dash) {
    uint8_t state = obj8(g, PLAYER_SUB_STATE);
    answer_if_wall_is_clear(g, (ram8(g, WRAM_ARMOUR) & 0x08u) != 0u && (state == 0x06u || state == 0x08u)
        && obj16(g, PLAYER_RUN_SPEED) != SPEED_RUN_DASH);
}

ROUTINE(check_dash_button) {
    uint8_t state = obj8(g, PLAYER_SUB_STATE);
    if (ram8(g, WRAM_STAGE_END) != 0u || (obj8(g, PLAYER_PAD_PRESSED) & 0x80u) == 0u) {
        return;
    }
    if (state == 0x02u || state == 0x08u || state == 0x10u || state == 0x12u) {
        note_wall_beside(g);
    }
    check_can_dash(g);
    if (g->z) {
        set_bits(g, PLAYER_SHOT_FLAGS, 0x40u);
        player_to_dash(g);
        return;
    }
    check_can_air_dash(g);
    if (g->z) {
        set_bits(g, PLAYER_SHOT_FLAGS, 0x40u);
        player_to_air_dash(g);
    }
}
