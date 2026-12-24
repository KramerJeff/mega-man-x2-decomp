#include "common.h"

#define CHAIN_OWNER OBJ_SPAWN_FLAG
#define CHAIN_END OBJ_X_SPEED
#define BALL_FLASH 0x33u
#define BALL_COPY_NUMBER 0x34u
#define BALL_HEADING 0x39u
#define ROOM_BLOCKS 0x3Cu
#define CX4_VECTOR_X 0x7F80u
#define CX4_VECTOR_Y 0x7F83u
#define CX4_VECTOR_SPEED 0x7F86u
#define CX4_VECTOR_SPEED_HIGH 0x7F88u
#define CX4_RESULT_X 0x7F89u
#define CX4_RESULT_Y 0x7F8Cu

static uint16_t average(uint16_t a, uint16_t b) {
    return (uint16_t)((uint16_t)(a + b) >> 1);
}

static uint16_t put(Game *g, uint32_t at, uint16_t value) {
    set_ram16(g, at, value);
    return value;
}

static void place_link(Game *g, uint16_t owner, uint16_t end) {
    uint16_t x1 = slot16(g, end, 5u);
    uint16_t middle = put(g, 0x000Cu, average(slot16(g, owner, 5u), x1));
    uint16_t quarter = put(g, 0x0004u, average(middle, slot16(g, owner, 5u)));
    put(g, 0x0000u, average(quarter, slot16(g, owner, 5u)));
    put(g, 0x0008u, average(ram16(g, 0x0004u), ram16(g, 0x000Cu)));
    uint16_t far = put(g, 0x0014u, average(ram16(g, 0x000Cu), slot16(g, end, 5u)));
    put(g, 0x0018u, average(far, slot16(g, end, 5u)));
    put(g, 0x0010u, average(ram16(g, 0x000Cu), ram16(g, 0x0014u)));
    uint16_t raised = (uint16_t)(slot16(g, owner, 8u) - 12u);
    uint16_t height = put(g, 0x000Eu, average(raised, slot16(g, end, 8u)));
    uint16_t high = put(g, 0x0006u, (uint16_t)((uint16_t)(height + slot16(g, owner, 8u) - 12u) >> 1));
    put(g, 0x0002u, (uint16_t)((uint16_t)(high + slot16(g, owner, 8u) - 12u) >> 1));
    put(g, 0x000Au, average(ram16(g, 0x0006u), ram16(g, 0x000Eu)));
    uint16_t low = put(g, 0x0016u, average(ram16(g, 0x000Eu), slot16(g, end, 8u)));
    put(g, 0x001Au, average(low, slot16(g, end, 8u)));
    put(g, 0x0012u, average(ram16(g, 0x000Eu), ram16(g, 0x0016u)));
}

ROUTINE(update_violen_chain_link) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | 0x0Au));
        set_obj8(g, OBJ_LAYER, 6u);
        set_obj8(g, OBJ_SPRITE_SET, 0x72u);
        start_anim(g, 0x19u);
    }
    uint16_t owner = obj16(g, CHAIN_OWNER);
    g->x = owner;
    if (slot8(g, owner, 1u) >= 6u) {
        remove_object(g);
        return;
    }
    uint16_t end = obj16(g, CHAIN_END);
    place_link(g, owner, end);
    uint16_t at = (uint16_t)(obj8(g, OBJ_PARAM) * 4u);
    set_obj16(g, OBJ_X, ram16(g, at));
    set_obj16(g, OBJ_Y, ram16(g, at + 2u));
    g->x = at & 0xFFu;
    g->y = end & 0xFFu;
    draw_on_screen(g);
}

ROUTINE(violen_set_anim) {
    set_anim(g);
}

static void order(Game *g, uint8_t state) {
    uint16_t ball = obj16(g, CHAIN_OWNER);
    set_slot8(g, ball, 0x34u, (uint8_t)g->a);
    set_slot8(g, ball, 2u, state);
    set_slot8(g, ball, 3u, 0u);
    g->x = ball & 0xFFu;
    g->y &= 0xFFu;
    violen_set_anim(g);
}

ROUTINE(violen_order_ball) {
    order(g, (uint8_t)g->y);
}

ROUTINE(violen_set_anim_ball_held) {
    order(g, 0u);
}

ROUTINE(violen_step_anim) {
    step_anim(g);
}

ROUTINE(violen_spawn_ball) {
    find_enemy_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        count_slot(g, slot, 0x5Au);
        set_slot8(g, slot, OBJ_PARAM, 2u);
        copy_position(g);
        set_slot16(g, slot, CHAIN_OWNER, g->dp);
        set_obj16(g, CHAIN_OWNER, slot);
    }
    narrow_index(g);
}

ROUTINE(violen_spawn_chain) {
    for (g->y = 6u; !(g->y & 0x8000u); g->y--) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t slot = g->x;
        count_slot(g, slot, 0x34u);
        set_slot8(g, slot, OBJ_PARAM, (uint8_t)g->y);
        copy_look(g);
        copy_position(g);
        set_slot16(g, slot, CHAIN_OWNER, g->dp);
        set_slot16(g, slot, CHAIN_END, obj16(g, CHAIN_OWNER));
    }
    narrow_index(g);
}

ROUTINE(violen_spawn_bullet) {
    set_ram8(g, 0x0000u, (uint8_t)g->a);
    find_enemy_shot_slot(g);
    if (g->z) {
        play_sound_here(g, 0x71u);
        uint16_t slot = g->x;
        set_slot8(g, slot, 0u, (uint8_t)(slot8(g, slot, 0u) + 1u));
        set_slot8(g, slot, OBJ_TYPE, 0x28u);
        set_slot8(g, slot, OBJ_PARAM, ram8(g, 0x0000u));
        set_slot8(g, slot, 0x34u, obj8(g, BALL_COPY_NUMBER));
        copy_position(g);
    }
    narrow_index(g);
}

static void take_palette(Game *g, uint16_t source) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((slot8(g, source, 0x11u) & 0xF1u) | 0x0Au));
}

ROUTINE(violen_ball_follow) {
    uint16_t owner = obj16(g, CHAIN_OWNER);
    set_obj16(g, OBJ_X, slot16(g, owner, 5u));
    set_obj16(g, OBJ_Y, slot16(g, owner, 8u));
    take_palette(g, owner);
    g->x = owner & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(violen_ball_report_done) {
    uint16_t owner = obj16(g, CHAIN_OWNER);
    set_slot8(g, owner, 0x38u, (uint8_t)(slot8(g, owner, 0x38u) | 0x40u));
    g->x = owner & 0xFFu;
    g->y &= 0xFFu;
}

static uint16_t away_from_wall(uint8_t touch, uint8_t ahead, uint8_t behind) {
    if (touch & ahead) {
        return 0x0020u;
    }
    return (touch & behind) ? 0xFFE0u : 0u;
}

static void burst(Game *g) {
    for (g->y = 4u; !(g->y & 0x8000u); g->y--) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t slot = g->x;
        count_slot(g, slot, 0x37u);
        set_slot8(g, slot, OBJ_PARAM, 0x9Du);
        set_slot8(g, slot, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | 0x0Au));
        uint8_t touch = obj8(g, OBJ_TERRAIN_TOUCH);
        set_slot16(g, slot, 5u, (uint16_t)(away_from_wall(touch, 0x01u, 0x02u) + obj16(g, OBJ_X)));
        set_slot16(g, slot, 8u, (uint16_t)(away_from_wall(touch, 0x04u, 0x08u) + obj16(g, OBJ_Y)));
    }
    narrow_index(g);
}

ROUTINE(violen_ball_hit_wall) {
    set_a8(g, 0x1Eu);
    start_shake_x(g);
    burst(g);
}

ROUTINE(violen_ball_hit_floor) {
    set_a8(g, 0x1Eu);
    start_shake_y(g);
    burst(g);
}

ROUTINE(violen_ball_vector_home) {
    uint16_t owner = obj16(g, CHAIN_OWNER);
    reg_write16(g, CX4_VECTOR_X, (uint16_t)(slot16(g, owner, 5u) - obj16(g, OBJ_X)));
    reg_write16(g, CX4_VECTOR_Y, (uint16_t)(slot16(g, owner, 8u) - obj16(g, OBJ_Y)));
    reg_write16(g, CX4_VECTOR_SPEED, 0x0400u);
    g->x = owner & 0xFFu;
    g->y &= 0xFFu;
    reg_write8(g, CX4_VECTOR_SPEED_HIGH, 0u);
}

static void solve_home(Game *g, uint8_t command) {
    violen_ball_vector_home(g);
    set_a8(g, 2u);
    g->y = command;
    cx4_run(g);
}

ROUTINE(violen_ball_aim_home) {
    solve_home(g, 0x0Du);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, CX4_RESULT_X));
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)(0u - reg_read16(g, CX4_RESULT_Y)));
}

ROUTINE(violen_ball_check_home) {
    solve_home(g, 0x15u);
    g->c = reg_read16(g, CX4_VECTOR_X) >= 8u;
}

ROUTINE(violen_ball_random_y_speed) {
    random(g);
    uint16_t speed = (uint16_t)(((g->a & 3u) + 1u) << 8);
    uint16_t player = ram16(g, WRAM_PLAYER_Y);
    if (player >= obj16(g, OBJ_Y)) {
        speed = (uint16_t)(0u - speed);
    }
    g->x = player & 0xFFu;
    set_obj16(g, OBJ_Y_SPEED, speed);
}

ROUTINE(violen_ball_set_curve_speed) {
    g->x = (uint8_t)(obj8(g, BALL_HEADING) * 4u);
    set_obj16(g, OBJ_X_SPEED, (uint16_t)(table16(g, SINE_TABLE, g->x) << 2));
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)(table16(g, COSINE_TABLE, g->x) << 2));
}

ROUTINE(violen_ball_reverse_curve) {
    set_obj8(g, BALL_HEADING, (uint8_t)((obj8(g, BALL_HEADING) + 0x0Fu) & 0x1Fu));
}

ROUTINE(violen_start_last_talk) {
    set_obj8(g, OBJ_SUB_STATE, 8u);
    set_a8(g, 0x0Bu);
    violen_set_anim_ball_held(g);
    hunter_face_player(g);
    set_a8(g, 0x1Du);
    open_message_window(g);
    set_ram8(g, WRAM_MESSAGE_STATE, (uint8_t)(ram8(g, WRAM_MESSAGE_STATE) | 1u));
}

ROUTINE(violen_spawn_smoke) {
    if (ram8(g, WRAM_FRAME_COUNTER) & 3u) {
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        count_slot(g, slot, 0x10u);
        set_slot8(g, slot, OBJ_PARAM, 0x26u);
        set_slot8(g, slot, OBJ_ATTR, obj8(g, OBJ_ATTR));
        copy_position(g);
    }
    narrow_index(g);
}

ROUTINE(violen_ball_copy_palette) {
    uint16_t owner = obj16(g, CHAIN_OWNER);
    take_palette(g, owner);
    g->x = owner & 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, BALL_FLASH, 0x1Eu);
}

ROUTINE(violen_flash_walls) {
    g->x = obj8(g, ROOM_BLOCKS);
    if (obj8(g, BALL_FLASH) & 1u) {
        g->x = (uint8_t)(g->x + 1u);
    }
    set_a8(g, (uint8_t)g->x);
    change_blocks(g);
}

ROUTINE(violen_set_weakness) {
    g->x = ram8(g, WRAM_STAGE);
    set_obj8(g, OBJ_WEAKNESS, g->x == 9u ? 0x1Fu : 0x0Eu);
}
