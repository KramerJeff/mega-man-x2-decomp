#include "helpers.h"

#define COUNTER 0x33u
#define SCRIPT_AT 0x34u
#define NEXT_AFTER_STOMP 0x36u
#define FLASHES_LEFT 0x34u
#define WHITE_WIDTH 0x37u
#define WHITE_SPEED 0x39u
#define WHITE_CENTRE 0x3Bu
#define HEAD_FLASH 0x33u
#define HEAD_ATTR 0x34u
#define HEAD_PHASE 0x35u
#define HEAD_FLIP 0x36u
#define HEAD_TIMER 0x37u

#define DONE WRAM_SCENE_VARS
#define RIGHT_ARM_ORDER (WRAM_SCENE_VARS + 1u)
#define LEFT_ARM_ORDER (WRAM_SCENE_VARS + 2u)
#define RIGHT_LEG_ORDER (WRAM_SCENE_VARS + 3u)
#define LEFT_LEG_ORDER (WRAM_SCENE_VARS + 4u)
#define HEAD_ORDER (WRAM_SCENE_VARS + 5u)
#define SHOULDERS_ORDER (WRAM_SCENE_VARS + 6u)
#define BODY_EVENT (WRAM_SCENE_VARS + 7u)
#define LEGS_HELD (WRAM_SCENE_VARS + 8u)
#define LANDED (WRAM_SCENE_VARS + 9u)

#define MOVE_SCRIPT 0x0885DDu
#define WINDOW_LEFT 0x2128u
#define WINDOW_RIGHT 0x2129u

typedef enum {
    IDLE = 0x00,
    FALL = 0x02,
    FIRST_STEP = 0x04,
    STOMP = 0x06,
    CROUCH = 0x08,
    SECOND_STEP = 0x0A,
    RECOVER = 0x0C,
    JUMP = 0x0E,
    DOUBLE_PUNCH = 0x10,
    PUNCH = 0x12,
    WAIT_COUNTER = 0x14,
    FILL_HEALTH = 0x16,
} Move;

static void sub_state(Game *g, uint8_t state) {
    set_a8(g, state);
    cf0_set_sub_state(g);
}

static bool timer_ran_out(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

static void set_bits(Game *g, uint32_t at, uint8_t bits) {
    set_ram8(g, at, (uint8_t)(ram8(g, at) | bits));
}

static void clear_bits(Game *g, uint32_t at, uint8_t bits) {
    set_ram8(g, at, (uint8_t)(ram8(g, at) & ~bits));
}

static bool both_legs_done(const Game *g) {
    return (ram8(g, DONE) & 0x0Cu) == 0x0Cu;
}

static void shake(Game *g, uint8_t frames) {
    set_a8(g, frames);
    start_shake_y(g);
}

static void reverse_x_speed(Game *g) {
    g->a = (uint16_t)(0u - obj16(g, OBJ_X_SPEED));
    set_obj16(g, OBJ_X_SPEED, g->a);
}

static void load_script(Game *g, uint16_t entry, uint16_t skip) {
    uint16_t table = rom16(g, MOVE_SCRIPT);
    uint16_t offset = mem16(g, 0x080000u | (uint16_t)(table + entry));
    set_obj16(g, SCRIPT_AT, (uint16_t)(offset + skip + table));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void begin_move(Game *g, uint16_t entry, uint16_t skip) {
    load_script(g, entry, skip);
    cf0_next_move(g);
}

static void advance_script(Game *g) {
    if (timer_ran_out(g, COUNTER)) {
        cf0_next_move(g);
    }
}

static void order_parts(Game *g, uint8_t order, bool shoulders_and_head) {
    set_ram8(g, RIGHT_LEG_ORDER, order);
    set_ram8(g, LEFT_LEG_ORDER, order);
    set_ram8(g, RIGHT_ARM_ORDER, order);
    set_ram8(g, LEFT_ARM_ORDER, order);
    if (shoulders_and_head) {
        set_ram8(g, HEAD_ORDER, order);
        set_ram8(g, SHOULDERS_ORDER, order);
    }
    set_a8(g, order);
}

static void walk_x(Game *g) {
    move_object_x(g);
    cf0_keep_in_arena(g);
    if (timer_ran_out(g, COUNTER)) {
        cf0_next_move(g);
        cf0_flip_x_speed(g);
    }
}

static void walk_off(Game *g) {
    set_obj8(g, OBJ_X_SUB, 0u);
    cf0_next_move(g);
    cf0_flip_x_speed(g);
    move_object_x(g);
}

static void limit_fall(Game *g, uint8_t fastest) {
    uint8_t high = obj8(g, OBJ_Y_SPEED + 1u);
    set_a8(g, fastest);
    g->c = fastest >= high;
    if (((uint8_t)(fastest - high) & 0x80u) == 0u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, fastest);
    }
}

ROUTINE(update_cf0) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0x0u: cf0_body(g); break;
    case 0x2u: cf0_right_leg(g); break;
    case 0x4u: cf0_left_leg(g); break;
    case 0x6u: cf0_right_arm(g); break;
    case 0x8u: cf0_left_arm(g); break;
    case 0xAu: cf0_head(g); break;
    case 0xCu: cf0_shoulders(g); break;
    default: break;
    }
}

ROUTINE(cf0_body) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x0u: cf0_body_load(g); break;
    case 0x2u: cf0_body_place(g); break;
    case 0x4u: cf0_body_wait(g); break;
    case 0x6u: cf0_body_next(g); break;
    case 0x8u: cf0_spawn_parts(g); break;
    case 0xAu: cf0_body_run(g); break;
    case 0xCu: cf0_destroyed(g); break;
    default: break;
    }
}

ROUTINE(cf0_body_load) {
    set_obj8(g, OBJ_STATE, 2u);
    set_bits(g, WRAM_PLAYER_LOOK, 0x30u);
    set_ram8(g, WRAM_SECTION_DATA, 0x0Au);
    set_ram8(g, WRAM_SECTION_DATA + 2u, 0x05u);
    set_a8(g, 0x05u);
    start_load_section_sprites_long(g);
    set_ram8(g, WRAM_BG_MODE, 0x02u);
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x26u);
        sound_play_song_long(g);
    }
    load_section_palettes_long(g);
}

ROUTINE(cf0_body_place) {
    if (ram8(g, 0x0040u) != 0u) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_STATE, 4u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Au);
    set_ram8(g, 0x1EAAu, 0x0Au);
    set_ram8(g, WRAM_PLAYER_FACING, 0x40u);
    for (uint32_t at = 1u; at <= 6u; at++) {
        set_ram16(g, WRAM_SCENE_VARS + at, 0u);
    }
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_PLAYER_X) + 0x0078u));
    set_obj16(g, OBJ_Y, 0x02B0u);
    set_obj16(g, OBJ_LAYER, 0x0670u);
    set_obj16(g, OBJ_ANIM_STEP, 0x0758u);
    set_ram16(g, 0x1E62u, 0xE6D0u);
    set_ram16(g, 0x1E62u, 0x00A8u);
    set_a8(g, 0x21u);
    set_obj8(g, COUNTER, 0x21u);
    clear_bits(g, WRAM_MAIN_LAYERS, 0x02u);
}

ROUTINE(cf0_body_wait) {
    back_layer_follow_object(g);
    if (timer_ran_out(g, COUNTER)) {
        set_obj8(g, OBJ_STATE, 6u);
    }
}

ROUTINE(cf0_body_next) {
    set_obj8(g, OBJ_STATE, 8u);
}

ROUTINE(cf0_spawn_parts) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    sub_state(g, 2u);
    for (g->y = 6u; g->y != 0u; g->y--) {
        find_enemy_slot(g);
        if (!g->z) {
            break;
        }
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x0Eu);
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)(g->y * 2u));
        set_ram8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_ram8(g, LEGS_HELD, 0u);
    set_ram8(g, BODY_EVENT, 0u);
    set_bits(g, WRAM_MAIN_LAYERS, 0x02u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, NEXT_AFTER_STOMP, 0u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_a8(g, 1u);
    set_obj8(g, OBJ_VISIBLE, 1u);
}

ROUTINE(cf0_body_run) {
    set_a8(g, ram8(g, BODY_EVENT));
    if (ram8(g, BODY_EVENT) != 0u) {
        set_obj8(g, OBJ_STATE, 0x0Cu);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_a8(g, 0x0Cu);
        set_ram8(g, WRAM_PAUSE_OFF, 0x0Cu);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case IDLE: cf0_idle(g); break;
    case FALL: cf0_fall(g); break;
    case FIRST_STEP: cf0_first_step(g); break;
    case STOMP: cf0_stomp(g); break;
    case CROUCH: cf0_crouch(g); break;
    case SECOND_STEP: cf0_second_step(g); break;
    case RECOVER: cf0_recover(g); break;
    case JUMP: cf0_jump(g); break;
    case DOUBLE_PUNCH: cf0_double_punch(g); break;
    case PUNCH: cf0_punch(g); break;
    case WAIT_COUNTER: cf0_wait_counter(g); break;
    case FILL_HEALTH: cf0_fill_health(g); break;
    default: break;
    }
    back_layer_follow_object(g);
}

ROUTINE(cf0_fill_health) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        set_a8(g, ram8(g, LANDED));
        if (ram8(g, LANDED) == 2u) {
            add_obj8(g, OBJ_STEP, 1);
            set_obj8(g, COUNTER, 2u);
            set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
        }
        return;
    }
    if (!timer_ran_out(g, COUNTER)) {
        return;
    }
    set_obj8(g, COUNTER, 2u);
    uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
    if (health != 0x20u) {
        set_obj8(g, OBJ_HEALTH, (uint8_t)((health + 1u) | 0x80u));
        play_sound_here(g, 0x15u);
        return;
    }
    player_leave_door(g);
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x1Bu);
        sound_play_song_long(g);
    }
    sub_state(g, 4u);
}

ROUTINE(cf0_wait_counter) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_ram8(g, DONE, 0u);
        set_a8(g, 0x94u);
        set_ram8(g, HEAD_ORDER, 0x94u);
        return;
    }
    set_a8(g, ram8(g, DONE) & 0x10u);
    if ((ram8(g, DONE) & 0x10u) != 0u) {
        cf0_choose_attack(g);
        if ((uint8_t)g->a == WAIT_COUNTER) {
            set_a8(g, PUNCH);
            set_obj8(g, OBJ_SUB_STATE, PUNCH);
        }
    }
}

ROUTINE(cf0_fall) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_fall_begin(g); break;
    case 2u: cf0_fall_step(g); break;
    case 4u: cf0_land(g); break;
    default: break;
    }
}

ROUTINE(cf0_fall_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_ram8(g, DONE, 0u);
    set_a8(g, 0x80u);
    clear_bits(g, LEGS_HELD, 0x80u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    cf0_idle(g);
}

ROUTINE(cf0_idle) {
    (void)g;
}

ROUTINE(cf0_fall_step) {
    move_brake_both(g);
    cf0_keep_in_arena(g);
    limit_fall(g, 0xF8u);
    cf0_keep_in_arena(g);
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) == 0u) {
        return;
    }
    set_obj8(g, OBJ_STEP, 4u);
    play_sound_here(g, 0x25u);
    shake(g, 0x48u);
    set_a8(g, 0x82u);
    set_ram8(g, LEFT_LEG_ORDER, 0x82u);
    set_ram8(g, RIGHT_LEG_ORDER, 0x82u);
    begin_move(g, 0x00u, 0x1Bu);
}

ROUTINE(cf0_land) {
    set_bits(g, LEGS_HELD, 0x83u);
    set_a8(g, ram8(g, DONE) & 0x0Cu);
    if (both_legs_done(g)) {
        if (ram8(g, LANDED) == 0u) {
            add_ram8(g, LANDED, 1);
            sub_state(g, FILL_HEALTH);
            return;
        }
        cf0_choose_attack(g);
    }
    move_object_y(g);
    advance_script(g);
}

ROUTINE(cf0_jump) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_jump_crouch(g); break;
    case 2u: cf0_jump_push_off(g); break;
    case 4u: cf0_jump_rise(g); break;
    default: break;
    }
}

ROUTINE(cf0_jump_crouch) {
    set_obj8(g, OBJ_STEP, 2u);
    set_ram8(g, DONE, 0u);
    order_parts(g, 0x8Eu, false);
    clear_bits(g, LEGS_HELD, 0x80u);
    begin_move(g, 0x16u, 0x1Bu);
}

static void leap_at_player(Game *g) {
    set_ram16(g, 0x0000u, 0x8000u);
    uint16_t across = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    if ((across & 0x8000u) == 0u) {
        set_ram16(g, 0x0000u, 0u);
    }
    uint16_t sign = ram16(g, 0x0000u);
    for (int i = 0; i < 6; i++) {
        across = (uint16_t)((across >> 1) | sign);
    }
    if (across == 0u) {
        across = 0x8000u;
    }
    g->a = (uint16_t)((across << 8) | (across >> 8));
    set_obj16(g, OBJ_X_SPEED, g->a);
    g->a = 0x0A00u;
    set_obj16(g, OBJ_Y_SPEED, g->a);
}

ROUTINE(cf0_jump_push_off) {
    set_bits(g, LEGS_HELD, 0x80u);
    set_a8(g, ram8(g, DONE) & 0x0Cu);
    if (both_legs_done(g)) {
        set_obj8(g, OBJ_STEP, 4u);
        move_object_y(g);
        leap_at_player(g);
        return;
    }
    move_object_y(g);
    advance_script(g);
}

ROUTINE(cf0_jump_rise) {
    set_a8(g, 0x80u);
    clear_bits(g, LEGS_HELD, 0x80u);
    move_brake_both(g);
    cf0_keep_in_arena(g);
    set_a8(g, obj8(g, OBJ_Y_SPEED + 1u));
    if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        sub_state(g, FALL);
    }
}

ROUTINE(cf0_first_step) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        clear_bits(g, LEGS_HELD, 0x80u);
        set_ram8(g, DONE, 0u);
        order_parts(g, 0x84u, true);
        load_script(g, 0x06u, 0x03u);
        walk_off(g);
        return;
    }
    set_a8(g, ram8(g, DONE) & 0x0Cu);
    if (both_legs_done(g)) {
        set_obj8(g, NEXT_AFTER_STOMP, 0x0Au);
        sub_state(g, STOMP);
        return;
    }
    walk_x(g);
}

ROUTINE(cf0_recover) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_ram8(g, DONE, 0u);
        clear_bits(g, LEGS_HELD, 0x80u);
        order_parts(g, 0x8Cu, true);
        begin_move(g, 0x30u, 0x1Bu);
        move_object_x(g);
        return;
    }
    set_bits(g, LEGS_HELD, 0x80u);
    set_a8(g, ram8(g, DONE) & 0x13u);
    if ((ram8(g, DONE) & 0x13u) == 0x13u) {
        cf0_choose_attack(g);
        return;
    }
    move_object_x(g);
    advance_script(g);
}

ROUTINE(cf0_double_punch) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_ram8(g, DONE, 0u);
        set_a8(g, 0x90u);
        set_ram8(g, LEFT_ARM_ORDER, 0x90u);
        set_ram8(g, RIGHT_ARM_ORDER, 0x90u);
        return;
    }
    set_a8(g, ram8(g, DONE) & 0x03u);
    if ((ram8(g, DONE) & 0x03u) == 0x03u) {
        sub_state(g, RECOVER);
    }
}

ROUTINE(cf0_punch) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_ram8(g, DONE, 0u);
        set_a8(g, 0x92u);
        set_ram8(g, RIGHT_ARM_ORDER, 0x92u);
        return;
    }
    set_a8(g, ram8(g, DONE) & 0x01u);
    if ((ram8(g, DONE) & 0x01u) != 0u) {
        cf0_choose_attack(g);
    }
}

ROUTINE(cf0_second_step) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        clear_bits(g, LEGS_HELD, 0x80u);
        set_ram8(g, DONE, 0u);
        order_parts(g, 0x8Au, false);
        load_script(g, 0x06u, 0x03u);
        walk_off(g);
        return;
    }
    set_a8(g, ram8(g, DONE) & 0x0Cu);
    if (both_legs_done(g)) {
        sub_state(g, STOMP);
        g->x = ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X) ? 0x00u : 0x10u;
        set_a8(g, (uint8_t)g->x);
        set_obj8(g, NEXT_AFTER_STOMP, (uint8_t)g->x);
    }
    walk_x(g);
}

ROUTINE(cf0_stomp) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_stomp_begin(g); break;
    case 2u: cf0_stomp_move(g); break;
    case 4u: cf0_stomp_end(g); break;
    default: break;
    }
}

ROUTINE(cf0_stomp_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    clear_bits(g, LEGS_HELD, 0x80u);
    set_ram8(g, DONE, 0u);
    set_ram8(g, RIGHT_LEG_ORDER, 0x86u);
    set_ram8(g, LEFT_LEG_ORDER, 0x86u);
    play_sound_here(g, 0x25u);
    shake(g, 0x3Cu);
    begin_move(g, 0x08u, 0x1Bu);
}

ROUTINE(cf0_stomp_move) {
    set_bits(g, LEGS_HELD, 0x80u);
    set_a8(g, ram8(g, DONE) & 0x0Cu);
    if (both_legs_done(g)) {
        set_obj8(g, OBJ_STEP, 4u);
    }
    move_object_y(g);
    advance_script(g);
}

ROUTINE(cf0_stomp_end) {
    set_a8(g, ram8(g, LEGS_HELD) & 0x3Fu);
    if ((ram8(g, LEGS_HELD) & 0x3Fu) != 0u) {
        return;
    }
    uint8_t next = obj8(g, NEXT_AFTER_STOMP);
    sub_state(g, next != 0u ? next : RECOVER);
}

ROUTINE(cf0_crouch) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_ram8(g, DONE, 0u);
        clear_bits(g, LEGS_HELD, 0x80u);
        order_parts(g, 0x88u, false);
        begin_move(g, 0x12u, 0x1Bu);
        return;
    }
    set_bits(g, LEGS_HELD, 0x80u);
    set_a8(g, ram8(g, DONE) & 0x0Cu);
    if (both_legs_done(g)) {
        sub_state(g, JUMP);
    }
    move_object_y(g);
    advance_script(g);
}

ROUTINE(cf0_unused_nothing) {
    (void)g;
}

ROUTINE(cf0_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: cf0_destroyed_freeze(g); break;
    case 0x02u: cf0_destroyed_wait(g); break;
    case 0x04u: cf0_destroyed_fall(g); break;
    case 0x06u: cf0_destroyed_flash(g); break;
    case 0x08u: cf0_destroyed_white_out(g); break;
    case 0x0Au: cf0_destroyed_hold(g); break;
    case 0x0Cu: cf0_destroyed_fade(g); break;
    case 0x0Eu: cf0_end_stage(g); break;
    case 0x10u: cf0_destroyed_fast_flash(g); break;
    default: break;
    }
    back_layer_follow_object(g);
}

ROUTINE(cf0_destroyed_freeze) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, COUNTER, 0x3Cu);
    set_ram8(g, WRAM_FREEZE_SHOTS, 1u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 1u);
    set_a8(g, 1u);
    player_hold_for_scene(g);
}

ROUTINE(cf0_destroyed_wait) {
    if (!timer_ran_out(g, COUNTER)) {
        return;
    }
    set_ram8(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 0u);
    player_resume(g);
    player_enter_door(g);
    g->a = (uint16_t)(obj16(g, OBJ_Y) + 0x0110u);
    g->x = g->a >= 0x05C0u ? 6u : 4u;
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->x);
    set_a8(g, 0x14u);
    set_obj8(g, COUNTER, 0x14u);
    set_obj8(g, FLASHES_LEFT, 0x14u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

ROUTINE(cf0_destroyed_fall) {
    move_brake_both(g);
    limit_fall(g, 0xFBu);
    cf0_keep_in_arena(g);
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
        return;
    }
    play_sound_here(g, 0x25u);
    shake(g, 0x3Cu);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

static void flash_body(Game *g) {
    set_bits(g, BODY_EVENT, 0x80u);
    play_sound_here(g, 0x75u);
    cf0_flash_palette(g);
}

static void end_flash(Game *g) {
    set_a8(g, 0x80u);
    clear_bits(g, BODY_EVENT, 0x80u);
    load_section_palettes_long(g);
}

ROUTINE(cf0_destroyed_flash) {
    end_flash(g);
    if (!timer_ran_out(g, COUNTER)) {
        return;
    }
    set_obj8(g, COUNTER, obj8(g, FLASHES_LEFT));
    flash_body(g);
    if (timer_ran_out(g, FLASHES_LEFT)) {
        set_obj8(g, OBJ_SUB_STATE, 0x10u);
        set_a8(g, 0x3Cu);
        set_obj8(g, COUNTER, 0x3Cu);
    }
}

ROUTINE(cf0_destroyed_fast_flash) {
    end_flash(g);
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) >> 1);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        flash_body(g);
    }
    if (!timer_ran_out(g, COUNTER)) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 8u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0x80u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0x10u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x37u);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    uint16_t centre = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X));
    if ((centre & 0x8000u) != 0u) {
        centre = 0u;
    }
    if (centre >= 0x00FFu) {
        centre = 0x00FFu;
    }
    set_obj16(g, WHITE_CENTRE, centre);
    set_obj16(g, WHITE_WIDTH, 0u);
    set_obj16(g, WHITE_SPEED, 1u);
    g->a = 1u;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    play_sound_here(g, 0x29u);
}

static void open_white_window(Game *g) {
    set_ram16(g, 0x0000u, 0u);
    uint16_t left = (uint16_t)(obj16(g, WHITE_CENTRE) - obj16(g, WHITE_WIDTH));
    if ((left & 0x8000u) != 0u) {
        add_ram16(g, 0x0000u, 1);
        left = 0u;
    }
    reg_write8(g, WINDOW_LEFT, (uint8_t)left);
    uint16_t right = (uint16_t)(obj16(g, WHITE_CENTRE) + obj16(g, WHITE_WIDTH));
    if (right >= 0x00FFu) {
        add_ram16(g, 0x0000u, 1);
        right = 0x00FFu;
    }
    reg_write8(g, WINDOW_RIGHT, (uint8_t)right);
}

ROUTINE(cf0_destroyed_white_out) {
    open_white_window(g);
    if (ram8(g, 0x0000u) == 2u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_ram8(g, DONE, 0u);
        clear_bits(g, WRAM_MAIN_LAYERS, 0x02u);
        set_bits(g, BODY_EVENT, 0x40u);
        set_obj8(g, COUNTER, 0x78u);
    }
    uint32_t width = (uint32_t)obj16(g, WHITE_WIDTH) + obj16(g, WHITE_SPEED);
    uint16_t wide = (uint16_t)width;
    set_obj16(g, WHITE_WIDTH, wide);
    uint16_t speed = (uint16_t)(obj16(g, WHITE_SPEED) + 2u);
    if (speed >= 0x0010u) {
        speed = 0x0010u;
    }
    set_obj16(g, WHITE_SPEED, speed);
    uint8_t shade = (uint8_t)(ram8(g, WRAM_FIXED_RED) + 2u);
    if (shade >= 0x20u) {
        shade = 0x1Fu;
    }
    g->a = (uint16_t)((speed & 0xFF00u) | shade);
    set_ram8(g, WRAM_FIXED_RED, shade);
    set_ram8(g, WRAM_FIXED_GREEN, shade);
    set_ram8(g, WRAM_FIXED_BLUE, shade);
}

ROUTINE(cf0_destroyed_hold) {
    if (timer_ran_out(g, COUNTER)) {
        set_obj8(g, COUNTER, 1u);
        set_a8(g, 0x0Cu);
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    }
}

ROUTINE(cf0_destroyed_fade) {
    add_ram8(g, WRAM_FIXED_RED, -1);
    add_ram8(g, WRAM_FIXED_GREEN, -1);
    add_ram8(g, WRAM_FIXED_BLUE, -1);
    if (ram8(g, WRAM_FIXED_BLUE) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
        set_a8(g, 0xFFu);
        set_obj8(g, COUNTER, 0xFFu);
    }
}

ROUTINE(cf0_end_stage) {
    if (timer_ran_out(g, COUNTER)) {
        set_a8(g, 1u);
        set_ram8(g, WRAM_STAGE_END, 1u);
        set_ram8(g, WRAM_OPENING_DONE, 1u);
    }
}

static void start_part(Game *g, uint8_t part) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0u);
    set_a8(g, part);
    spawn_parts(g);
}

static bool take_order(Game *g, uint32_t order) {
    if (ram8(g, BODY_EVENT) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return false;
    }
    uint8_t given = ram8(g, order);
    if ((given & 0x80u) != 0u) {
        sub_state(g, given & 0x7Fu);
        clear_bits(g, order, 0x80u);
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    return true;
}

static void move_with_body(Game *g, uint8_t count) {
    cf0_follow_body(g);
    set_a8(g, count);
    move_parts(g);
}

static void move_leg(Game *g) {
    set_a8(g, ram8(g, LEGS_HELD));
    if ((ram8(g, LEGS_HELD) & 0x80u) == 0u) {
        cf0_follow_body(g);
    }
    set_a8(g, 4u);
    move_parts(g);
}

static void part_anim(Game *g, uint8_t animation) {
    set_a8(g, animation);
    set_part_anim(g);
}

static void part_place(Game *g, uint8_t place) {
    set_a8(g, place);
    place_parts(g);
}

static void begin_part(Game *g, uint8_t animation) {
    set_obj8(g, OBJ_STEP, 2u);
    part_anim(g, animation);
}

static void begin_placed_part(Game *g, uint8_t place, uint8_t animation) {
    set_obj8(g, OBJ_STEP, 2u);
    part_place(g, place);
    part_anim(g, animation);
}

static void finish_part(Game *g, bool finished, uint32_t order, uint8_t bit) {
    if (!finished) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_ram8(g, order, 0u);
    set_a8(g, bit);
    set_bits(g, DONE, bit);
}

static void animate_leg(Game *g, uint32_t order, uint8_t bit) {
    step_part_anim(g);
    uint8_t timer = obj8(g, OBJ_ANIM_TIMER);
    set_a8(g, timer);
    finish_part(g, timer == obj8(g, OBJ_ANIM_FLAGS), order, bit);
}

static void animate_upper(Game *g, uint32_t order, uint8_t bit, uint8_t mask) {
    step_part_anim(g);
    uint8_t flags = obj8(g, OBJ_ANIM_FLAGS) & mask;
    set_a8(g, flags);
    finish_part(g, flags == obj8(g, OBJ_ANIM_TIMER), order, bit);
}

ROUTINE(cf0_right_leg) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cf0_right_leg_start(g); break;
    case 2u: cf0_right_leg_run(g); break;
    case 4u: cf0_right_leg_destroyed(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_leg_start) {
    set_obj8(g, OBJ_LAYER, 0u);
    start_part(g, 0u);
}

ROUTINE(cf0_right_leg_run) {
    if (take_order(g, RIGHT_LEG_ORDER)) {
        switch (g->x) {
        case IDLE: cf0_right_leg_idle(g); break;
        case FALL: cf0_right_leg_land(g); break;
        case FIRST_STEP: cf0_right_leg_first_step(g); break;
        case STOMP: cf0_right_leg_stomp(g); break;
        case CROUCH: cf0_right_leg_crouch(g); break;
        case SECOND_STEP: cf0_right_leg_second_step(g); break;
        case RECOVER: cf0_right_leg_recover(g); break;
        case JUMP: cf0_right_leg_jump(g); break;
        case DOUBLE_PUNCH:
        case PUNCH: cf0_right_leg_nothing(g); break;
        default: break;
        }
    }
    move_leg(g);
}

ROUTINE(cf0_right_leg_nothing) {
    (void)g;
}

ROUTINE(cf0_right_leg_recover) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_leg_recover_begin(g); break;
    case 2u: cf0_right_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_leg_land) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_leg_land_begin(g); break;
    case 2u: cf0_right_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_leg_jump) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_leg_jump_begin(g); break;
    case 2u: cf0_right_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_leg_first_step) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_leg_first_step_begin(g); break;
    case 2u: cf0_right_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_leg_second_step) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_leg_second_step_begin(g); break;
    case 2u: cf0_right_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_leg_stomp) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_leg_stomp_begin(g); break;
    case 2u: cf0_right_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_leg_crouch) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_leg_crouch_begin(g); break;
    case 2u: cf0_right_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_leg_recover_begin) {
    begin_placed_part(g, 5u, 0x18u);
}

ROUTINE(cf0_right_leg_animate) {
    animate_leg(g, RIGHT_LEG_ORDER, 0x04u);
}

ROUTINE(cf0_right_leg_land_begin) {
    begin_placed_part(g, 0u, 0x00u);
    cf0_right_leg_idle(g);
}

ROUTINE(cf0_right_leg_idle) {
    (void)g;
}

ROUTINE(cf0_right_leg_jump_begin) {
    begin_part(g, 0x0Cu);
}

ROUTINE(cf0_right_leg_first_step_begin) {
    begin_placed_part(g, 0u, 0x02u);
}

ROUTINE(cf0_right_leg_second_step_begin) {
    begin_placed_part(g, 1u, 0x06u);
}

ROUTINE(cf0_right_leg_stomp_begin) {
    begin_part(g, 0x04u);
}

ROUTINE(cf0_right_leg_crouch_begin) {
    begin_placed_part(g, 0u, 0x0Au);
}

ROUTINE(cf0_right_leg_destroyed) {
    move_with_body(g, 4u);
}

ROUTINE(cf0_left_leg) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cf0_left_leg_start(g); break;
    case 2u: cf0_left_leg_run(g); break;
    case 4u: cf0_left_leg_destroyed(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_leg_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    start_part(g, 1u);
}

ROUTINE(cf0_left_leg_run) {
    if (take_order(g, LEFT_LEG_ORDER)) {
        switch (g->x) {
        case IDLE: cf0_left_leg_idle(g); break;
        case FALL: cf0_left_leg_land(g); break;
        case FIRST_STEP: cf0_left_leg_first_step(g); break;
        case STOMP: cf0_left_leg_stomp(g); break;
        case CROUCH: cf0_left_leg_crouch(g); break;
        case SECOND_STEP: cf0_left_leg_second_step(g); break;
        case RECOVER: cf0_left_leg_recover(g); break;
        case JUMP: cf0_left_leg_jump(g); break;
        case DOUBLE_PUNCH:
        case PUNCH: cf0_left_leg_nothing(g); break;
        default: break;
        }
    }
    move_leg(g);
}

ROUTINE(cf0_left_leg_nothing) {
    (void)g;
}

ROUTINE(cf0_left_leg_recover) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_left_leg_recover_begin(g); break;
    case 2u: cf0_left_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_leg_land) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_left_leg_land_begin(g); break;
    case 2u: cf0_left_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_leg_jump) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_left_leg_jump_begin(g); break;
    case 2u: cf0_left_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_leg_first_step) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_left_leg_first_step_begin(g); break;
    case 2u: cf0_left_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_leg_second_step) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_left_leg_second_step_begin(g); break;
    case 2u: cf0_left_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_leg_stomp) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_left_leg_stomp_begin(g); break;
    case 2u: cf0_left_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_leg_crouch) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_left_leg_crouch_begin(g); break;
    case 2u: cf0_left_leg_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_leg_recover_begin) {
    begin_placed_part(g, 1u, 0x17u);
}

ROUTINE(cf0_left_leg_animate) {
    animate_leg(g, LEFT_LEG_ORDER, 0x08u);
}

ROUTINE(cf0_left_leg_land_begin) {
    begin_placed_part(g, 1u, 0x01u);
    cf0_left_leg_idle(g);
}

ROUTINE(cf0_left_leg_idle) {
    (void)g;
}

ROUTINE(cf0_left_leg_jump_begin) {
    begin_part(g, 0x0Bu);
}

ROUTINE(cf0_left_leg_first_step_begin) {
    begin_placed_part(g, 1u, 0x03u);
}

ROUTINE(cf0_left_leg_second_step_begin) {
    begin_placed_part(g, 0u, 0x07u);
}

ROUTINE(cf0_left_leg_stomp_begin) {
    begin_part(g, 0x05u);
}

ROUTINE(cf0_left_leg_crouch_begin) {
    begin_placed_part(g, 1u, 0x09u);
}

ROUTINE(cf0_left_leg_unused_nothing) {
    (void)g;
}

ROUTINE(cf0_left_leg_destroyed) {
    move_with_body(g, 4u);
}

ROUTINE(cf0_right_arm) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cf0_right_arm_start(g); break;
    case 2u: cf0_right_arm_run(g); break;
    case 4u: cf0_right_arm_destroyed(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_arm_start) {
    set_obj8(g, OBJ_LAYER, 0u);
    start_part(g, 2u);
}

ROUTINE(cf0_right_arm_run) {
    if (take_order(g, RIGHT_ARM_ORDER)) {
        switch (g->x) {
        case IDLE:
        case FALL:
        case STOMP: cf0_right_arm_nothing(g); break;
        case FIRST_STEP: cf0_right_arm_first_step(g); break;
        case CROUCH: cf0_right_arm_crouch(g); break;
        case SECOND_STEP: cf0_right_arm_second_step(g); break;
        case RECOVER: cf0_right_arm_recover(g); break;
        case JUMP: cf0_right_arm_jump(g); break;
        case DOUBLE_PUNCH: cf0_right_arm_double_punch(g); break;
        case PUNCH: cf0_right_arm_punch(g); break;
        case WAIT_COUNTER:
        case FILL_HEALTH: cf0_right_arm_counter(g); break;
        default: break;
        }
    }
    move_with_body(g, 5u);
}

ROUTINE(cf0_right_arm_nothing) {
    (void)g;
}

ROUTINE(cf0_right_arm_jump) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_arm_jump_begin(g); break;
    case 2u: cf0_right_arm_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_arm_crouch) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_arm_crouch_begin(g); break;
    case 2u: cf0_right_arm_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_arm_counter) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_arm_counter_begin(g); break;
    case 2u: cf0_right_arm_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_arm_punch) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_arm_punch_begin(g); break;
    case 2u: cf0_right_arm_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_arm_double_punch) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_arm_double_punch_begin(g); break;
    case 2u: cf0_right_arm_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_arm_recover) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_arm_recover_begin(g); break;
    case 2u: cf0_right_arm_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_arm_first_step) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_arm_first_step_begin(g); break;
    case 2u: cf0_right_arm_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_arm_second_step) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_right_arm_second_step_begin(g); break;
    case 2u: cf0_right_arm_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_right_arm_jump_begin) {
    begin_part(g, 0x25u);
}

ROUTINE(cf0_right_arm_animate) {
    animate_upper(g, RIGHT_ARM_ORDER, 0x01u, 0xFFu);
}

ROUTINE(cf0_right_arm_crouch_begin) {
    begin_placed_part(g, 2u, 0x24u);
}

static void counter_pose(Game *g, uint8_t place, uint8_t waiting, uint8_t filling) {
    part_place(g, place);
    g->x = obj8(g, OBJ_SUB_STATE);
    part_anim(g, g->x == WAIT_COUNTER ? waiting : filling);
}

ROUTINE(cf0_right_arm_counter_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    counter_pose(g, 2u, 0x1Cu, 0x1Eu);
}

ROUTINE(cf0_right_arm_punch_begin) {
    begin_placed_part(g, 2u, 0x1Bu);
}

ROUTINE(cf0_right_arm_double_punch_begin) {
    begin_placed_part(g, 7u, 0x19u);
}

ROUTINE(cf0_right_arm_recover_begin) {
    begin_placed_part(g, 7u, 0x14u);
}

ROUTINE(cf0_right_arm_first_step_begin) {
    begin_placed_part(g, 2u, 0x0Du);
}

ROUTINE(cf0_right_arm_second_step_begin) {
    begin_placed_part(g, 6u, 0x0Fu);
}

ROUTINE(cf0_right_arm_destroyed) {
    move_with_body(g, 5u);
}

ROUTINE(cf0_left_arm) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cf0_left_arm_start(g); break;
    case 2u: cf0_left_arm_run(g); break;
    case 4u: cf0_left_arm_destroyed(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_arm_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    start_part(g, 3u);
}

ROUTINE(cf0_left_arm_run) {
    if (take_order(g, LEFT_ARM_ORDER)) {
        switch (g->x) {
        case IDLE:
        case FALL:
        case STOMP:
        case PUNCH: cf0_left_arm_nothing(g); break;
        case FIRST_STEP: cf0_left_arm_first_step(g); break;
        case CROUCH: cf0_left_arm_crouch(g); break;
        case SECOND_STEP: cf0_left_arm_second_step(g); break;
        case RECOVER: cf0_left_arm_recover(g); break;
        case JUMP: cf0_left_arm_jump(g); break;
        case DOUBLE_PUNCH: cf0_left_arm_double_punch(g); break;
        case WAIT_COUNTER:
        case FILL_HEALTH: cf0_left_arm_counter(g); break;
        default: break;
        }
    }
    move_with_body(g, 5u);
}

ROUTINE(cf0_left_arm_nothing) {
    (void)g;
}

ROUTINE(cf0_left_arm_jump) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_left_arm_jump_begin(g); break;
    case 2u: cf0_left_arm_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_arm_crouch) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_left_arm_crouch_begin(g); break;
    case 2u: cf0_left_arm_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_arm_counter) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_left_arm_counter_begin(g); break;
    case 2u: cf0_left_arm_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_arm_recover) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_left_arm_recover_begin(g); break;
    case 2u: cf0_left_arm_animate_masked(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_arm_first_step) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_left_arm_first_step_begin(g); break;
    case 2u: cf0_left_arm_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_arm_second_step) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_left_arm_second_step_begin(g); break;
    case 2u: cf0_left_arm_animate_masked(g); break;
    default: break;
    }
}

ROUTINE(cf0_left_arm_jump_begin) {
    begin_part(g, 0x23u);
}

ROUTINE(cf0_left_arm_animate) {
    animate_upper(g, LEFT_ARM_ORDER, 0x02u, 0xFFu);
}

ROUTINE(cf0_left_arm_crouch_begin) {
    begin_placed_part(g, 3u, 0x22u);
}

ROUTINE(cf0_left_arm_counter_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    counter_pose(g, 3u, 0x1Du, 0x1Fu);
}

ROUTINE(cf0_left_arm_double_punch) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        cf0_left_arm_animate_masked(g);
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    part_place(g, 6u);
    part_anim(g, 0x1Au);
}

ROUTINE(cf0_left_arm_animate_masked) {
    animate_upper(g, LEFT_ARM_ORDER, 0x02u, 0x0Fu);
}

ROUTINE(cf0_left_arm_recover_begin) {
    begin_placed_part(g, 6u, 0x15u);
}

ROUTINE(cf0_left_arm_first_step_begin) {
    begin_placed_part(g, 3u, 0x0Eu);
}

ROUTINE(cf0_left_arm_second_step_begin) {
    begin_placed_part(g, 7u, 0x12u);
}

ROUTINE(cf0_left_arm_destroyed) {
    move_with_body(g, 5u);
}

ROUTINE(cf0_head) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cf0_head_start(g); break;
    case 2u: cf0_head_run(g); break;
    case 4u: cf0_head_destroyed(g); break;
    default: break;
    }
}

ROUTINE(cf0_head_start) {
    init_object(g);
    set_obj16(g, OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0xFF99u));
    set_obj16(g, OBJ_TILE_SET, (uint16_t)CF0_HEAD_START_TILE_SET);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CF0_HEAD_START_HITBOX);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, HEAD_FLIP, 0u);
    set_obj8(g, HEAD_PHASE, 0u);
    set_obj8(g, OBJ_HEALTH, 0x20u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_GROUP, 6u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~1u));
    set_obj8(g, HEAD_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, HEAD_FLASH, 0u);
    set_obj8(g, HEAD_PHASE, 0u);
    set_obj8(g, HEAD_TIMER, 0u);
    set_a8(g, obj8(g, HEAD_ATTR));
    cf0_spawn_eyes(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Au);
    start_anim(g, 0u);
}

static void head_flash(Game *g) {
    if (obj8(g, HEAD_FLASH) == 0u) {
        return;
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, HEAD_ATTR));
    } else {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    if (timer_ran_out(g, HEAD_FLASH)) {
        set_obj8(g, OBJ_ATTR, obj8(g, HEAD_ATTR));
        set_obj8(g, OBJ_WEAKNESS, 3u);
    }
}

static void draw_head(Game *g) {
    load_frame_tiles(g);
    set_a8(g, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, HEAD_FLIP)));
    set_obj8(g, OBJ_ATTR, (uint8_t)g->a);
    draw_near_screen(g);
}

ROUTINE(cf0_head_run) {
    uint8_t order = ram8(g, HEAD_ORDER);
    if ((order & 0x80u) != 0u) {
        sub_state(g, order & 0x7Fu);
        clear_bits(g, HEAD_ORDER, 0x80u);
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case IDLE:
    case FALL:
    case STOMP:
    case CROUCH:
    case SECOND_STEP:
    case JUMP:
    case DOUBLE_PUNCH:
    case PUNCH: cf0_head_nothing(g); break;
    case FIRST_STEP: cf0_head_first_step(g); break;
    case RECOVER: cf0_head_recover(g); break;
    case WAIT_COUNTER: cf0_head_wait_counter(g); break;
    default: break;
    }
    cf0_follow_body(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_ram8(g, BODY_EVENT, 2u);
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            play_sound_here(g, 0x21u);
            draw_head(g);
            return;
        }
        set_obj8(g, HEAD_FLASH, 0x3Cu);
        set_obj8(g, OBJ_WEAKNESS, 5u);
        play_sound_here(g, 0x21u);
        if (obj8(g, OBJ_SUB_STATE) == WAIT_COUNTER) {
            set_obj8(g, HEAD_PHASE, 2u);
            draw_head(g);
            return;
        }
    }
    head_flash(g);
    hurt_player_on_touch(g);
    draw_head(g);
}

ROUTINE(cf0_head_nothing) {
    (void)g;
}

ROUTINE(cf0_head_wait_counter) {
    g->x = obj8(g, HEAD_PHASE);
    switch (g->x) {
    case 0u: cf0_head_wait_begin(g); break;
    case 2u: cf0_head_counter_begin(g); break;
    case 4u: cf0_head_counter(g); break;
    case 6u: cf0_head_wait(g); break;
    default: break;
    }
}

ROUTINE(cf0_head_wait_begin) {
    set_obj8(g, HEAD_PHASE, 6u);
    set_a8(g, 0x3Cu);
    set_obj8(g, HEAD_TIMER, 0x3Cu);
}

static void end_head_move(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_ram8(g, HEAD_ORDER, 0u);
    set_a8(g, 0x10u);
    set_bits(g, DONE, 0x10u);
}

ROUTINE(cf0_head_wait) {
    if (timer_ran_out(g, HEAD_TIMER)) {
        end_head_move(g);
        set_obj8(g, HEAD_PHASE, 0u);
    }
}

ROUTINE(cf0_head_counter_begin) {
    set_obj8(g, HEAD_PHASE, 4u);
    uint16_t player = ram16(g, WRAM_PLAYER_X);
    bool behind = player < obj16(g, OBJ_X);
    uint8_t order = behind ? 0x96u : 0x94u;
    set_ram8(g, RIGHT_ARM_ORDER, order);
    set_ram8(g, LEFT_ARM_ORDER, order);
    set_ram8(g, SHOULDERS_ORDER, order);
    set_obj8(g, HEAD_FLIP, behind ? 0x00u : 0x40u);
    set_obj16(g, OBJ_X_SPEED, behind ? 0x0100u : 0xFF00u);
    g->x = 0u;
    g->y = (uint8_t)player;
    set_obj8(g, HEAD_TIMER, 0x10u);
    start_anim(g, 5u);
}

ROUTINE(cf0_head_counter) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        end_head_move(g);
        set_obj8(g, HEAD_PHASE, 0u);
        set_obj8(g, HEAD_FLIP, 0u);
        uint16_t body = obj16(g, OBJ_SPAWN_FLAG);
        set_obj16(g, OBJ_X, ram16(g, (uint16_t)(body + OBJ_X)));
        g->x = (uint8_t)body;
        g->y &= 0xFFu;
        start_anim(g, 0u);
    }
    step_anim(g);
    if (timer_ran_out(g, HEAD_TIMER)) {
        reverse_x_speed(g);
    }
    move_object_x(g);
}

ROUTINE(cf0_head_recover) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_head_recover_begin(g); break;
    case 2u: cf0_head_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_head_recover_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 6u);
}

ROUTINE(cf0_head_animate) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        end_head_move(g);
    }
    step_anim(g);
}

ROUTINE(cf0_head_first_step) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_head_first_step_begin(g); break;
    case 2u: cf0_head_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_head_first_step_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 2u);
    g->a = g->dp;
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
}

ROUTINE(cf0_head_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: cf0_head_wait_white_out(g); break;
    case 2u: cf0_head_drop(g); break;
    case 4u: cf0_head_bounce(g); break;
    default: break;
    }
}

static void release_head(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_SPRITE_SET_ATTR + 5u) & 0xFEu) | 0x80u));
    start_anim(g, 7u);
    load_frame_tiles(g);
    set_obj16(g, OBJ_X_SPEED, 0u);
    random(g);
    g->a &= 0x0007u;
    set_obj16(g, OBJ_Y_SPEED, g->a);
    g->a = 0x0040u;
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
}

ROUTINE(cf0_head_wait_white_out) {
    if ((ram8(g, BODY_EVENT) & 0x40u) != 0u) {
        random(g);
        set_obj16(g, OBJ_X, (uint16_t)((g->a & 0x00FFu) + ram16(g, WRAM_CAMERA_X)));
        g->a = (uint16_t)(ram16(g, WRAM_CAMERA_Y) - 0x0020u);
        set_obj16(g, OBJ_Y, g->a);
        if (ram8(g, 0x0040u) == 0u) {
            release_head(g);
            return;
        }
    }
    set_obj8(g, OBJ_ATTR, obj8(g, HEAD_ATTR));
    set_a8(g, ram8(g, BODY_EVENT));
    if ((ram8(g, BODY_EVENT) & 0x80u) != 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    cf0_follow_body(g);
    draw_near_screen(g);
}

static void flicker_head(Game *g) {
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) >> 1);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        draw_near_screen(g);
    }
}

ROUTINE(cf0_head_drop) {
    set_a8(g, ram8(g, WRAM_FIXED_RED));
    if (ram8(g, WRAM_FIXED_RED) == 0u) {
        move_brake_both(g);
        limit_fall(g, 0xFBu);
        if (obj16(g, OBJ_Y) > 0x05B0u) {
            set_obj16(g, OBJ_Y, 0x05B0u);
            random(g);
            uint16_t drift = g->a & 0x0007u;
            set_obj16(g, OBJ_X_SPEED, (uint16_t)((drift << 8) + 0xFC00u));
            g->a = 0x0500u;
            set_obj16(g, OBJ_Y_SPEED, 0x0500u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            play_sound_here(g, 0x34u);
            shake(g, 0x10u);
        }
    }
    flicker_head(g);
}

ROUTINE(cf0_head_bounce) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_object(g);
        return;
    }
    move_brake_both(g);
    flicker_head(g);
}

ROUTINE(cf0_spawn_eyes) {
    find_effect_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x1Du);
        set_ram8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(cf0_shoulders) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cf0_shoulders_start(g); break;
    case 2u: cf0_shoulders_run(g); break;
    case 4u: cf0_shoulders_destroyed(g); break;
    default: break;
    }
}

ROUTINE(cf0_shoulders_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    start_part(g, 4u);
}

ROUTINE(cf0_shoulders_run) {
    if (take_order(g, SHOULDERS_ORDER)) {
        switch (g->x) {
        case IDLE:
        case FALL:
        case STOMP:
        case CROUCH:
        case SECOND_STEP:
        case JUMP:
        case DOUBLE_PUNCH:
        case PUNCH: cf0_shoulders_nothing(g); break;
        case FIRST_STEP: cf0_shoulders_first_step(g); break;
        case RECOVER: cf0_shoulders_recover(g); break;
        case WAIT_COUNTER:
        case FILL_HEALTH: cf0_shoulders_counter(g); break;
        default: break;
        }
    }
    move_with_body(g, 2u);
}

ROUTINE(cf0_shoulders_nothing) {
    (void)g;
}

ROUTINE(cf0_shoulders_counter) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        cf0_shoulders_animate(g);
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    counter_pose(g, 4u, 0x20u, 0x21u);
}

ROUTINE(cf0_shoulders_animate) {
    animate_leg(g, SHOULDERS_ORDER, 0x20u);
}

ROUTINE(cf0_shoulders_recover) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_shoulders_recover_begin(g); break;
    case 2u: cf0_shoulders_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_shoulders_first_step) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: cf0_shoulders_first_step_begin(g); break;
    case 2u: cf0_shoulders_animate(g); break;
    default: break;
    }
}

ROUTINE(cf0_shoulders_recover_begin) {
    begin_part(g, 0x16u);
}

ROUTINE(cf0_shoulders_first_step_begin) {
    begin_placed_part(g, 4u, 0x13u);
}

ROUTINE(cf0_shoulders_destroyed) {
    move_with_body(g, 2u);
}

ROUTINE(cf0_set_sub_state) {
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->a);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(cf0_follow_body) {
    uint16_t body = obj16(g, OBJ_SPAWN_FLAG);
    uint16_t across = (uint16_t)(ram16(g, (uint16_t)(body + OBJ_X)) - ram16(g, (uint16_t)(body + 0x22u)));
    set_obj16(g, OBJ_X, (uint16_t)(across + obj16(g, OBJ_X)));
    uint16_t down = (uint16_t)(ram16(g, (uint16_t)(body + OBJ_Y)) - ram16(g, (uint16_t)(body + 0x24u)));
    g->a = (uint16_t)(down + obj16(g, OBJ_Y));
    set_obj16(g, OBJ_Y, g->a);
    g->x = (uint8_t)body;
    g->y &= 0xFFu;
}

ROUTINE(cf0_keep_in_arena) {
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    g->a = (uint16_t)(obj16(g, OBJ_X) + 0x0050u + (g->c ? 1u : 0u));
    if (g->a >= 0x1DC0u) {
        set_obj16(g, OBJ_X, 0x1D70u);
        g->a = 1u;
        set_obj16(g, OBJ_TERRAIN_TOUCH, (uint16_t)(obj16(g, OBJ_TERRAIN_TOUCH) | g->a));
    }
    g->a = (uint16_t)(obj16(g, OBJ_X) + 0xFFB0u);
    if (g->a < 0x1A40u) {
        set_obj16(g, OBJ_X, 0x1A90u);
        g->a = 2u;
        set_obj16(g, OBJ_TERRAIN_TOUCH, (uint16_t)(obj16(g, OBJ_TERRAIN_TOUCH) | g->a));
    }
    g->a = (uint16_t)(obj16(g, OBJ_Y) + 0x0110u);
    g->c = g->a >= 0x05C0u;
    if (g->c) {
        set_obj16(g, OBJ_Y, 0x04B0u);
        g->a = 4u;
        set_obj16(g, OBJ_TERRAIN_TOUCH, (uint16_t)(obj16(g, OBJ_TERRAIN_TOUCH) | g->a));
    }
}

ROUTINE(cf0_next_move) {
    uint16_t at = obj16(g, SCRIPT_AT);
    set_obj8(g, COUNTER, mem8(g, 0x080000u | at));
    set_obj16(g, OBJ_X_SPEED, mem16(g, 0x080000u | (uint16_t)(at + 4u)));
    set_obj16(g, OBJ_Y_SPEED, mem16(g, 0x080000u | (uint16_t)(at + 6u)));
    g->a = (uint16_t)(at + 6u + 0x001Du);
    set_obj16(g, SCRIPT_AT, g->a);
    g->y = 6u;
}

ROUTINE(cf0_flip_x_speed) {
    reverse_x_speed(g);
}

ROUTINE(cf0_choose_attack) {
    set_obj8(g, OBJ_HITBOX, (uint8_t)CF0_CHOOSE_ATTACK_HITBOX);
    set_obj8(g, OBJ_HITBOX + 1u, (uint8_t)(CF0_CHOOSE_ATTACK_HITBOX >> 8));
    hurt_player_on_touch(g);
    uint8_t attack;
    if (!g->z && (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) >= 0x0080u) {
        attack = PUNCH;
    } else if (obj16(g, OBJ_X) < 0x1AA0u) {
        attack = CROUCH;
    } else {
        attack = ram16(g, WRAM_PLAYER_X) < obj16(g, OBJ_X) ? FIRST_STEP : CROUCH;
    }
    g->x = attack;
    sub_state(g, attack);
    set_a8(g, random8(g) & 0x01u);
    if ((uint8_t)g->a == 0u) {
        set_a8(g, WAIT_COUNTER);
        set_obj8(g, OBJ_SUB_STATE, WAIT_COUNTER);
    }
}

ROUTINE(cf0_flash_palette) {
    for (uint32_t x = 0x20u; x != 0u; x -= 2u) {
        g->a = ram16(g, WRAM_PALETTE + 256u + x - 2u);
        set_ram16(g, WRAM_PALETTE + 160u + x - 2u, g->a);
    }
    g->x = 0xFEu;
}
