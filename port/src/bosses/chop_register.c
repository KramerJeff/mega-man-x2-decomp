#include "helpers.h"

#define SPIN_KIND OBJ_SPRITE_SET
#define SPIN_STEP OBJ_ANIM_FLAGS
#define FLIGHT_BEHIND OBJ_ANIM_TIMER
#define SPIN_DIRECTION OBJ_TILE_BASE
#define STATE_TIMER OBJ_FRAME
#define DEATH_TIMER OBJ_LAYER
#define TRACK_SPEED OBJ_WALL_TILE
#define SPEED_STEP_X OBJ_PROBE_X
#define SPEED_STEP_Y OBJ_WALL_TILE
#define OFFSET_X OBJ_TILE_SET
#define OFFSET_Y OBJ_GROUP
#define TURN_X 0x33u
#define TURN_Y 0x34u
#define TURN_Z 0x35u
#define SPOT_X_SUB 0x36u
#define SPOT_X 0x37u
#define SPOT_Y_SUB 0x39u
#define SPOT_Y 0x3Au
#define TURN_SPEED 0x3Cu
#define LOCKED 0x3Eu

#define AIM_X (WRAM_FADE_PALETTE)
#define AIM_Y (WRAM_FADE_PALETTE + 2u)
#define FLY_SPEED (WRAM_FADE_PALETTE + 4u)
#define TURN_RATE_X (WRAM_FADE_PALETTE + 6u)
#define TURN_RATE_Y (WRAM_FADE_PALETTE + 7u)
#define TURN_RATE_Z (WRAM_FADE_PALETTE + 8u)
#define TURN_LEFT_X (WRAM_FADE_PALETTE + 9u)
#define TURN_LEFT_Y (WRAM_FADE_PALETTE + 10u)
#define TURN_LEFT_Z (WRAM_FADE_PALETTE + 11u)
#define SPIN_RATE (WRAM_FADE_PALETTE + 12u)
#define SAVED_MAX_X (WRAM_FADE_PALETTE + 14u)
#define SAVED_MAX_Y (WRAM_FADE_PALETTE + 16u)
#define SAVED_MIN_Y (WRAM_FADE_PALETTE + 18u)
#define SIZE (WRAM_FADE_PALETTE + 20u)
#define PART (WRAM_FADE_PALETTE + 23u)
#define FLASH (WRAM_FADE_PALETTE + 26u)
#define ATTACK_COUNT (WRAM_FADE_PALETTE + 27u)

#define SURFACE_ANGLES 0x1E28u
#define SURFACE_COUNT 0x1F69u
#define CX4_WINDOW 0x7F80u

static void add_step(Game *g, uint32_t field) {
    add_obj8(g, field, 2);
}

static bool count_down(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

static void restart_choice(Game *g, uint8_t sub_state) {
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static void run_cx4(Game *g, uint8_t function) {
    set_a8(g, 2u);
    g->y = function;
    cx4_run(g);
}

static void set_palette(Game *g, uint32_t row) {
    set_ram16(g, WRAM_PALETTE + 2u, rom16(g, CHOP_REGISTER_WAIT_FOR_PLAYER_PALETTE + row));
    set_ram16(g, WRAM_PALETTE + 4u, rom16(g, CHOP_REGISTER_WAIT_FOR_PLAYER_PALETTE_2 + row));
    set_ram16(g, WRAM_PALETTE + 6u, rom16(g, CHOP_REGISTER_WAIT_FOR_PLAYER_PALETTE_3 + row));
}

ROUTINE(update_chop_register) {
    uint8_t final_stage = ram8(g, WRAM_FINAL_STAGE);
    set_a8(g, final_stage);
    if (final_stage == 4u) {
        set_obj8(g, OBJ_TYPE, 0x68u);
        set_a8(g, 0x68u);
        return;
    }
    g->x = obj8(g, OBJ_STATE);
    bool dying = g->x == 4u;
    switch (g->x) {
    case 0u: chop_register_enter(g); break;
    case 2u: chop_register_fight(g); break;
    case 4u: chop_register_dying(g); break;
    default: break;
    }
    if (!dying && obj8(g, OBJ_STATE) != 4u) {
        chop_register_touch_parts(g);
    }
}

ROUTINE(chop_register_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: chop_register_wait_for_player(g); break;
    case 0x2u: chop_register_load_graphics(g); break;
    case 0x4u: chop_register_enter_wait(g); break;
    case 0x6u: chop_register_grow(g); break;
    case 0x8u: chop_register_spin_in(g); break;
    case 0xAu: chop_register_enter_settle(g); break;
    case 0xCu: chop_register_enter_end(g); break;
    default: break;
    }
}

ROUTINE(chop_register_wait_for_player) {
    if (ram16(g, WRAM_PLAYER_X) < 0x0E20u) {
        return;
    }
    set_ram16(g, SAVED_MAX_X, ram16(g, WRAM_CAMERA_TARGET_MAX_X));
    set_ram16(g, SAVED_MAX_Y, ram16(g, WRAM_CAMERA_TARGET_MAX_Y));
    set_ram16(g, SAVED_MIN_Y, ram16(g, WRAM_CAMERA_TARGET_MIN_Y));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0E00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x0E00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0118u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0118u);
    set_a8(g, 0x18u);
    player_enter_door(g);
    restart_choice(g, 0u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    set_obj8(g, OBJ_HEALTH, 0x20u);
    set_obj8(g, OBJ_HITBOX, 0xFCu);
    set_obj8(g, OBJ_HITBOX + 1u, 0xC0u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_palette(g, 0u);
    g->y = 0xA2u;
    queue_uploads_long(g);
    set_ram8(g, WRAM_BG_MODE, 9u);
    set_ram8(g, WRAM_BG3_MAP, 9u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, FLASH, 0u);
    set_ram8(g, ATTACK_COUNT, 0u);
    set_obj8(g, TURN_X, 0x20u);
    set_obj8(g, TURN_Y, 0u);
    set_obj8(g, TURN_Z, 0u);
    set_obj8(g, SPIN_KIND, 0u);
    set_obj8(g, SPIN_STEP, 0u);
    set_ram8(g, TURN_LEFT_X, 0u);
    set_ram8(g, TURN_LEFT_Y, 0u);
    set_ram8(g, TURN_LEFT_Z, 0u);
    chop_register_stop(g);
    set_ram16(g, SIZE, 0u);
    set_obj16(g, SPOT_X, obj16(g, OBJ_X));
    set_obj16(g, SPOT_Y, obj16(g, OBJ_Y));
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    add_obj8(g, OBJ_SUB_STATE, 2);
}

ROUTINE(chop_register_load_graphics) {
    g->y = 0xA4u;
    queue_uploads_long(g);
    set_obj8(g, STATE_TIMER, 0x7Eu);
    add_obj8(g, OBJ_SUB_STATE, 2);
}

ROUTINE(chop_register_enter_wait) {
    if (count_down(g, STATE_TIMER)) {
        add_obj8(g, OBJ_SUB_STATE, 2);
        set_obj8(g, TURN_SPEED + 1u, 0xFAu);
        chop_register_build_surface(g);
    }
}

ROUTINE(chop_register_grow) {
    uint8_t size = (uint8_t)(ram8(g, SIZE) + 1u);
    if (size >= 0x48u) {
        add_obj8(g, OBJ_SUB_STATE, 2);
        size = 0x48u;
    }
    set_ram8(g, SIZE, size);
    chop_register_update(g);
}

ROUTINE(chop_register_spin_in) {
    uint16_t speed = (uint16_t)(obj16(g, TURN_SPEED) + 0x10u);
    set_obj16(g, TURN_SPEED, speed);
    if (speed >= 0xFF00u) {
        set_obj8(g, TURN_SPEED, 0u);
        set_obj8(g, TURN_SPEED + 1u, 0u);
        unsigned sum = (unsigned)obj8(g, TURN_Z) + obj8(g, OBJ_X_ACCEL);
        set_ram8(g, TURN_LEFT_Z, (uint8_t)((sum - 0x40u - (sum > 0xFFu ? 0u : 1u)) & 0x7Fu));
        set_ram8(g, TURN_RATE_Z, 0xFFu);
        add_obj8(g, OBJ_SUB_STATE, 2);
    }
    chop_register_update(g);
}

ROUTINE(chop_register_enter_settle) {
    if (ram8(g, TURN_LEFT_Z) == 0u) {
        set_obj8(g, TURN_Z, 0x40u);
        chop_register_stop(g);
        set_obj8(g, STATE_TIMER, 0x3Fu);
        add_obj8(g, OBJ_SUB_STATE, 2);
    }
    chop_register_update(g);
}

ROUTINE(chop_register_enter_end) {
    if (count_down(g, STATE_TIMER)) {
        player_leave_door(g);
        add_obj8(g, OBJ_STATE, 2);
        restart_choice(g, 0u);
        player_leave_door(g);
    }
    chop_register_update(g);
}

ROUTINE(chop_register_fight) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: chop_register_choose(g); break;
    case 2u: chop_register_spin(g); break;
    case 4u: chop_register_stab(g); break;
    case 6u: chop_register_stab_and_sweep(g); break;
    default: break;
    }
    chop_register_flash(g);
    chop_register_update(g);
}

ROUTINE(chop_register_choose) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: chop_register_choose_start(g); break;
    case 2u: chop_register_choose_attack(g); break;
    default: break;
    }
}

ROUTINE(chop_register_choose_start) {
    set_obj8(g, STATE_TIMER, 0x20u);
    add_step(g, OBJ_STEP);
}

ROUTINE(chop_register_choose_attack) {
    if (!count_down(g, STATE_TIMER)) {
        return;
    }
    uint8_t count = (uint8_t)(ram8(g, ATTACK_COUNT) + 1u);
    set_ram8(g, ATTACK_COUNT, count);
    if (count == 3u) {
        set_ram8(g, ATTACK_COUNT, 0u);
        restart_choice(g, 6u);
        return;
    }
    g->x = random8(g) & 0x0Fu;
    restart_choice(g, rom8(g, CHOP_REGISTER_CHOOSE_ATTACK_SUB_STATE + g->x));
}

ROUTINE(chop_register_wait) {
    if (count_down(g, STATE_TIMER)) {
        add_step(g, OBJ_STEP);
    }
}

ROUTINE(chop_register_spin) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: chop_register_spin_start(g); break;
    case 0x2u: chop_register_spin_wait(g); break;
    case 0x4u: chop_register_spin_move_y(g); break;
    case 0x6u: chop_register_wait(g); break;
    case 0x8u: chop_register_swing_aim(g); break;
    case 0xAu: chop_register_swing_turn(g); break;
    case 0xCu: chop_register_swing_move_x(g); break;
    default: break;
    }
}

ROUTINE(chop_register_spin_start) {
    set_obj8(g, SPIN_KIND, 1u);
    set_obj8(g, SPIN_STEP, 0u);
    set_obj8(g, FLIGHT_BEHIND, 0u);
    if (obj16(g, OBJ_Y) < ram16(g, WRAM_PLAYER_Y)) {
        add_obj8(g, FLIGHT_BEHIND, 1);
    }
    add_step(g, OBJ_STEP);
    set_obj8(g, STATE_TIMER, 0xBDu);
}

ROUTINE(chop_register_spin_wait) {
    if (count_down(g, STATE_TIMER)) {
        add_step(g, OBJ_STEP);
    }
}

ROUTINE(chop_register_spin_move_y) {
    g->x = 0u;
    chop_register_move_by_table(g);
    chop_register_keep_in_room(g);
    if (g->z) {
        uint16_t player = ram16(g, WRAM_PLAYER_Y);
        g->x = obj8(g, FLIGHT_BEHIND);
        bool past = player >= obj16(g, SPOT_Y);
        if (g->x == 0u ? !past : past) {
            return;
        }
    }
    set_obj8(g, STATE_TIMER, 0x14u);
    add_step(g, OBJ_STEP);
}

ROUTINE(chop_register_swing_aim) {
    set_obj8(g, SPIN_KIND, 0u);
    set_obj16(g, TURN_SPEED, 0u);
    uint8_t behind = ram16(g, WRAM_PLAYER_X) < obj16(g, SPOT_X) ? 1u : 0u;
    set_obj8(g, FLIGHT_BEHIND, behind);
    g->x = (uint8_t)(behind * 2u);
    set_obj16(g, OBJ_ANIM_STEP, rom16(g, CHOP_REGISTER_SWING_AIM_ANIM_STEP + g->x));
    chop_register_turn_to_aim(g);
    add_step(g, OBJ_STEP);
}

ROUTINE(chop_register_swing_turn) {
    if (ram8(g, TURN_LEFT_Z) == 0u) {
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, TURN_SPEED, 0u);
        set_obj8(g, TURN_SPEED + 1u, 0u);
        g->x = obj8(g, FLIGHT_BEHIND);
        set_obj8(g, TURN_Z, rom8(g, CHOP_REGISTER_SWING_TURN_DATA + g->x));
        add_step(g, OBJ_STEP);
    }
}

ROUTINE(chop_register_swing_move_x) {
    g->x = 2u;
    chop_register_move_by_table(g);
    chop_register_keep_in_room(g);
    if ((uint8_t)g->a != 1u) {
        bool past = ram16(g, WRAM_PLAYER_X) >= obj16(g, SPOT_X);
        g->x = obj8(g, FLIGHT_BEHIND);
        if (g->x == 0u ? past : !past) {
            return;
        }
    }
    restart_choice(g, 0u);
}

ROUTINE(chop_register_stab) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: chop_register_stab_start(g); break;
    case 0x2u: chop_register_stab_aim(g); break;
    case 0x4u: chop_register_stab_fly(g); break;
    case 0x6u: chop_register_wait(g); break;
    case 0x8u: chop_register_return_aim(g); break;
    case 0xAu: chop_register_return_fly(g); break;
    default: break;
    }
}

ROUTINE(chop_register_stab_start) {
    set_obj8(g, SPIN_KIND, 2u);
    set_obj8(g, SPIN_STEP, 0u);
    set_obj8(g, LOCKED, 0u);
    add_step(g, OBJ_STEP);
}

ROUTINE(chop_register_stab_aim) {
    if (obj8(g, LOCKED) != 0u) {
        chop_register_aim_at_player(g);
        set_obj8(g, FLIGHT_BEHIND, (uint8_t)g->a);
        set_ram8(g, FLY_SPEED, 0u);
        set_ram8(g, FLY_SPEED + 1u, 0u);
        add_step(g, OBJ_STEP);
    }
}

ROUTINE(chop_register_stab_fly) {
    reg_write16(g, CX4_WINDOW, obj16(g, OBJ_ANIM_STEP));
    uint16_t speed = (uint16_t)(ram16(g, FLY_SPEED) + 0x20u);
    if (speed < 0x0280u) {
        set_ram16(g, FLY_SPEED, speed);
    }
    reg_write16(g, CX4_WINDOW + 3u, ram16(g, FLY_SPEED));
    chop_register_move_by_angle(g);
    set_ram16(g, 0x0000u, obj16(g, SPOT_X));
    set_ram16(g, 0x0002u, ram16(g, AIM_X));
    chop_register_keep_in_room(g);
    if ((uint8_t)g->a != 1u) {
        g->x = 0u;
        point_in_range(g);
        if (g->c) {
            return;
        }
    }
    set_obj8(g, STATE_TIMER, 0x14u);
    add_step(g, OBJ_STEP);
}

ROUTINE(chop_register_return_aim) {
    set_obj8(g, SPIN_KIND, 0u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    chop_register_aim_at_player(g);
    chop_register_turn_to_aim(g);
    set_obj8(g, STATE_TIMER, 0x16u);
    add_step(g, OBJ_STEP);
}

ROUTINE(chop_register_return_fly) {
    if (ram8(g, TURN_LEFT_Z) != 0u) {
        return;
    }
    reg_write16(g, CX4_WINDOW, obj16(g, OBJ_ANIM_STEP));
    reg_write16(g, CX4_WINDOW + 3u, 0x0500u);
    chop_register_move_by_angle(g);
    chop_register_keep_in_room(g);
    if ((uint8_t)g->a != 1u && !count_down(g, STATE_TIMER)) {
        return;
    }
    restart_choice(g, 0u);
}

ROUTINE(chop_register_stab_and_sweep) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: chop_register_stab_start(g); break;
    case 0x2u: chop_register_stab_aim(g); break;
    case 0x4u: chop_register_stab_fly(g); break;
    case 0x6u: chop_register_wait(g); break;
    case 0x8u: chop_register_sweep_start(g); break;
    case 0xAu: chop_register_sweep_swing(g); break;
    case 0xCu: chop_register_sweep_end(g); break;
    default: break;
    }
}

ROUTINE(chop_register_sweep_start) {
    set_obj8(g, SPIN_KIND, 0u);
    chop_register_stop(g);
    g->x = ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X) ? 0u : 2u;
    set_obj8(g, TURN_Z, rom8(g, CHOP_REGISTER_SWEEP_START_DATA + g->x));
    set_ram8(g, TURN_RATE_Z, rom8(g, CHOP_REGISTER_SWEEP_START_FADE_PALETTE + g->x));
    set_obj8(g, STATE_TIMER, 0x0Fu);
    add_step(g, OBJ_STEP);
}

ROUTINE(chop_register_sweep_swing) {
    if (count_down(g, STATE_TIMER)) {
        play_sound_here(g, 0x74u);
        set_ram8(g, TURN_LEFT_Z, 0x18u);
        set_obj8(g, STATE_TIMER, 0x0Fu);
        add_step(g, OBJ_STEP);
    }
}

ROUTINE(chop_register_sweep_end) {
    if (ram8(g, TURN_LEFT_Z) == 0u && count_down(g, STATE_TIMER)) {
        restart_choice(g, 0u);
    }
}

ROUTINE(chop_register_dying) {
    place_surface_layer(g);
    if ((ram8(g, WRAM_MAIN_LAYERS) & 4u) && (ram8(g, WRAM_MISSED_FRAMES) & 2u)) {
        set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    }
    set_ram16(g, 0x0000u, 0u);
    set_ram16(g, 0x0002u, 0u);
    set_ram16(g, 0x0004u, 0x20u);
    set_ram16(g, 0x0006u, 0x20u);
    set_ram16(g, 0x0008u, 7u);
    set_a8(g, 7u);
    spawn_random_explosions(g);
    if (!count_down(g, DEATH_TIMER)) {
        return;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, SAVED_MAX_X));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, SAVED_MAX_Y));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, SAVED_MIN_Y));
    set_a8(g, 1u);
    drop_random_item(g);
    remove_object(g);
}

ROUTINE(chop_register_update_spin) {
    g->x = (uint8_t)(obj8(g, SPIN_KIND) * 2u);
    switch (g->x) {
    case 0x0u: chop_register_spin_none(g); break;
    case 0x2u: chop_register_spin_up(g); break;
    case 0x4u: chop_register_spin_track(g); break;
    case 0x6u:
    case 0x8u:
    case 0xAu: chop_register_spin_none(g); break;
    default: break;
    }
}

ROUTINE(chop_register_spin_none) {
    (void)g;
}

ROUTINE(chop_register_spin_up) {
    g->x = (uint8_t)(obj8(g, SPIN_STEP) * 2u);
    switch (g->x) {
    case 0u: chop_register_spin_up_start(g); break;
    case 2u: chop_register_spin_up_run(g); break;
    default: break;
    }
}

ROUTINE(chop_register_spin_up_start) {
    set_obj8(g, SPIN_DIRECTION, 0u);
    set_obj16(g, TURN_SPEED, 0u);
    set_ram16(g, SPIN_RATE, 0u);
    if (ram16(g, WRAM_PLAYER_X) < obj16(g, OBJ_X)) {
        add_obj8(g, SPIN_DIRECTION, 1);
    }
    add_obj8(g, SPIN_STEP, 1);
}

ROUTINE(chop_register_spin_up_run) {
    uint16_t rate = (uint16_t)(ram16(g, SPIN_RATE) + 8u);
    if (rate >= 0x0800u) {
        rate = 0x0800u;
    }
    set_ram16(g, SPIN_RATE, rate);
    g->x = obj8(g, SPIN_DIRECTION);
    if (g->x == 0u) {
        rate = (uint16_t)(0u - rate);
    }
    set_obj16(g, TURN_SPEED, rate);
}

ROUTINE(chop_register_spin_track) {
    g->x = (uint8_t)(obj8(g, SPIN_STEP) * 2u);
    switch (g->x) {
    case 0u: chop_register_spin_track_start(g); break;
    case 2u: chop_register_spin_track_run(g); break;
    default: break;
    }
}

ROUTINE(chop_register_spin_track_start) {
    set_obj16(g, OBJ_X_SPEED, 0x1000u);
    set_obj16(g, TRACK_SPEED, 0u);
    add_obj8(g, SPIN_STEP, 1);
}

ROUTINE(chop_register_spin_track_run) {
    if ((ram8(g, WRAM_MISSED_FRAMES) & 0x0Fu) == 0u && obj8(g, LOCKED) == 0u) {
        chop_register_aim_at_player(g);
        chop_register_turn_to_aim(g);
    }
    uint16_t speed = (uint16_t)(obj16(g, TRACK_SPEED) + 6u);
    set_obj16(g, TRACK_SPEED, speed);
    if (speed > 0x0800u) {
        set_obj16(g, TRACK_SPEED, 0x0800u);
        set_obj8(g, LOCKED, 1u);
    }
}

static void step_turn(Game *g, uint32_t left, uint32_t rate, uint32_t angle) {
    if (ram8(g, left) != 0u) {
        add_ram8(g, left, -1);
        add_obj8(g, angle, ram8(g, rate));
    }
}

ROUTINE(chop_register_step_turns) {
    step_turn(g, TURN_LEFT_X, TURN_RATE_X, TURN_X);
    step_turn(g, TURN_LEFT_Y, TURN_RATE_Y, TURN_Y);
    step_turn(g, TURN_LEFT_Z, TURN_RATE_Z, TURN_Z);
}

ROUTINE(chop_register_aim_at_player) {
    uint16_t player_x = ram16(g, WRAM_PLAYER_X);
    set_ram16(g, AIM_X, player_x);
    reg_write16(g, CX4_WINDOW, (uint16_t)(player_x - obj16(g, SPOT_X)));
    uint16_t player_y = ram16(g, WRAM_PLAYER_Y);
    set_ram16(g, AIM_Y, player_y);
    reg_write16(g, CX4_WINDOW + 3u, (uint16_t)(player_y - obj16(g, SPOT_Y)));
    run_cx4(g, 0x1Fu);
    uint16_t angle = reg_read16(g, CX4_WINDOW + 6u);
    set_obj16(g, OBJ_ANIM_STEP, angle);
    g->a = angle >> 2;
}

ROUTINE(chop_register_turn_to_aim) {
    uint8_t heading = (uint8_t)(obj16(g, OBJ_ANIM_STEP) >> 2);
    uint8_t target = (uint8_t)(((heading ^ 0xFFu) + 0x20u) & 0x7Fu);
    set_ram8(g, 0x0000u, target);
    uint8_t forward = (uint8_t)((target - obj8(g, TURN_Z)) & 0x7Fu);
    set_ram8(g, 0x0002u, forward);
    uint8_t distance = (uint8_t)((obj8(g, TURN_Z) - target) & 0x7Fu);
    uint8_t rate = 0xFCu;
    if (distance >= forward) {
        distance = forward;
        rate = 4u;
    }
    g->x = rate;
    set_ram8(g, TURN_RATE_Z, rate);
    set_a8(g, distance >> 2);
    set_ram8(g, TURN_LEFT_Z, distance >> 2);
}

static void send_shape(Game *g) {
    reg_write8(g, CX4_WINDOW, 0u);
    reg_write8(g, CX4_WINDOW + 3u, 0u);
    reg_write8(g, CX4_WINDOW + 6u, 0u);
    reg_write8(g, CX4_WINDOW + 9u, obj8(g, OBJ_LAST_X));
    reg_write8(g, CX4_WINDOW + 10u, obj8(g, OBJ_LAST_X + 1u));
    reg_write8(g, CX4_WINDOW + 11u, obj8(g, OBJ_LAST_Y));
    reg_write8(g, CX4_WINDOW + 15u, 0u);
    reg_write8(g, CX4_WINDOW + 16u, ram8(g, SIZE));
    reg_write8(g, CX4_WINDOW + 17u, ram8(g, SIZE + 1u));
    set_a8(g, 0x10u);
    reg_write8(g, CX4_WINDOW + 12u, 0u);
    reg_write8(g, CX4_WINDOW + 13u, 0x10u);
    reg_write8(g, CX4_WINDOW + 14u, 0u);
    run_cx4(g, 0x2Du);
}

ROUTINE(chop_register_build_surface) {
    set_ram8(g, SURFACE_ANGLES, 0u);
    uint8_t first = (uint8_t)(obj8(g, TURN_X) + obj8(g, OBJ_X_SPEED + 1u));
    set_obj8(g, OBJ_LAST_X, first);
    set_ram8(g, SURFACE_ANGLES + 1u, first);
    uint8_t second = (uint8_t)(obj8(g, TURN_Y) + obj8(g, OBJ_Y_SPEED + 1u));
    set_obj8(g, OBJ_LAST_X + 1u, second);
    set_ram8(g, SURFACE_ANGLES + 2u, second);
    uint8_t third = (uint8_t)(obj8(g, TURN_Z) + obj8(g, OBJ_X_ACCEL));
    set_obj8(g, OBJ_LAST_Y, third);
    set_ram8(g, SURFACE_ANGLES + 3u, third);
    set_ram8(g, SURFACE_ANGLES + 4u, ram8(g, SIZE));
    set_ram8(g, SURFACE_ANGLES + 5u, ram8(g, SIZE + 1u));
    set_ram8(g, SURFACE_ANGLES + 6u, 0x10u);
    set_ram8(g, SURFACE_ANGLES + 7u, rom8(g, CHOP_REGISTER_BUILD_SURFACE_DATA));
    set_ram8(g, WRAM_BIG_UPLOAD_VRAM, 0u);
    set_ram8(g, WRAM_BIG_UPLOAD_VRAM + 1u, 0u);
    add_ram8(g, SURFACE_COUNT, 8);
    reg_write16(g, CX4_WINDOW + 1u, 0u);
    reg_write16(g, CX4_WINDOW + 4u, 0u);
    reg_write16(g, CX4_WINDOW + 7u, 0xFF80u);
    send_shape(g);
    uint16_t offset_x = reg_read16(g, CX4_WINDOW);
    set_obj16(g, OBJ_X, (uint16_t)(obj16(g, SPOT_X) - offset_x));
    uint16_t offset_y = reg_read16(g, CX4_WINDOW + 3u);
    set_obj16(g, OBJ_Y, (uint16_t)(obj16(g, SPOT_Y) - offset_y));
    set_obj16(g, OFFSET_X, reg_read16(g, CX4_WINDOW));
    g->a = reg_read16(g, CX4_WINDOW + 3u);
    set_obj16(g, OFFSET_Y, g->a);
}

ROUTINE(place_surface_layer_long) {
    place_surface_layer(g);
}

static bool near_camera(Game *g, uint32_t camera, uint32_t position) {
    return (uint16_t)(ram16(g, camera) + 0x80u - obj16(g, position) + 0xE0u) < 0x1C0u;
}

ROUTINE(place_surface_layer) {
    uint8_t layers = 0x13u;
    if (near_camera(g, WRAM_CAMERA_X, OBJ_X) && near_camera(g, WRAM_CAMERA_Y, OBJ_Y)) {
        set_ram16(g, WRAM_BG3_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) - obj16(g, OBJ_X) + 0x30u));
        set_ram16(g, WRAM_BG3_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) - obj16(g, OBJ_Y) + 0x30u));
        layers = 0x17u;
    }
    set_a8(g, layers);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_ram8(g, WRAM_MAIN_LAYERS, layers);
}

ROUTINE(chop_register_touch_parts) {
    uint8_t saved[6];
    for (uint32_t i = 0u; i < 6u; i++) {
        saved[i] = obj8(g, OBJ_X_SUB + i);
    }
    set_ram8(g, PART, 6u);
    for (;;) {
        reg_write16(g, CX4_WINDOW + 1u, 0u);
        reg_write16(g, CX4_WINDOW + 4u, 0u);
        g->x = (uint8_t)(ram16(g, PART) * 2u);
        reg_write16(g, CX4_WINDOW + 7u, rom16(g, CHOP_REGISTER_TOUCH_PARTS_DATA + g->x));
        send_shape(g);
        set_obj16(g, OBJ_X, (uint16_t)(obj16(g, SPOT_X) + reg_read16(g, CX4_WINDOW) - obj16(g, OFFSET_X)));
        set_obj16(g, OBJ_Y, (uint16_t)(obj16(g, SPOT_Y) + reg_read16(g, CX4_WINDOW + 3u) - obj16(g, OFFSET_Y)));
        if (ram8(g, PART) < 3u) {
            set_obj8(g, OBJ_WEAKNESS, 0u);
            take_shot_hits(g);
            hurt_player_on_touch(g);
        } else {
            set_obj8(g, OBJ_WEAKNESS, 6u);
            take_shot_hits(g);
            if (!g->z) {
                set_ram8(g, FLASH, 0x1Eu);
                if (g->n) {
                    set_obj8(g, OBJ_STATE, 4u);
                    set_obj8(g, DEATH_TIMER, 0xFFu);
                    set_ram8(g, FLASH, 0u);
                    break;
                }
            }
        }
        add_ram8(g, PART, -1);
        if (ram8(g, PART) & 0x80u) {
            break;
        }
    }
    for (uint32_t i = 6u; i-- != 0u;) {
        set_obj8(g, OBJ_X_SUB + i, saved[i]);
    }
    set_a8(g, saved[0]);
}

static void add_position(Game *g, uint32_t field, uint32_t amount) {
    uint32_t value = obj16(g, field) | ((uint32_t)obj8(g, field + 2u) << 16);
    value += amount;
    set_obj16(g, field, (uint16_t)value);
    set_obj8(g, field + 2u, (uint8_t)(value >> 16));
}

ROUTINE(chop_register_move_by_table) {
    g->x = (uint8_t)(obj8(g, FLIGHT_BEHIND) * 8u + rom8(g, CHOP_REGISTER_MOVE_BY_TABLE_DATA + g->x));
    add_position(g, SPOT_X_SUB, rom24(g, CHOP_REGISTER_MOVE_BY_TABLE_DATA + g->x));
    add_position(g, SPOT_Y_SUB, rom24(g, CHOP_REGISTER_MOVE_BY_TABLE_DATA_4 + g->x));
}

static uint32_t read_step(Game *g, uint32_t address) {
    uint32_t low = reg_read8(g, address);
    uint32_t middle = reg_read8(g, address + 1u);
    return low | (middle << 8) | ((uint32_t)reg_read8(g, address + 2u) << 16);
}

ROUTINE(chop_register_move_by_angle) {
    run_cx4(g, 0x10u);
    add_position(g, SPOT_X_SUB, read_step(g, CX4_WINDOW + 6u));
    add_position(g, SPOT_Y_SUB, read_step(g, CX4_WINDOW + 9u));
}

ROUTINE(chop_register_stop) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj16(g, SPEED_STEP_X, 0u);
    set_obj16(g, SPEED_STEP_Y, 0u);
    set_obj16(g, TURN_SPEED, 0u);
}

ROUTINE(chop_register_step_speeds) {
    add_obj16(g, OBJ_X_SPEED, obj16(g, SPEED_STEP_X));
    add_obj16(g, OBJ_Y_SPEED, obj16(g, SPEED_STEP_Y));
    add_obj16(g, OBJ_Y_ACCEL, obj16(g, TURN_SPEED));
}

ROUTINE(chop_register_flash) {
    if (ram8(g, FLASH) == 0u) {
        return;
    }
    add_ram8(g, FLASH, -1);
    g->x = (uint8_t)((ram8(g, FLASH) & 2u) * 4u);
    set_palette(g, g->x);
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
}

ROUTINE(chop_register_update) {
    chop_register_update_spin(g);
    chop_register_step_turns(g);
    chop_register_step_speeds(g);
    chop_register_build_surface(g);
    place_surface_layer(g);
}

static bool clamp_spot(Game *g, uint32_t field, uint16_t low, uint16_t high) {
    uint16_t value = obj16(g, field);
    if (value < low) {
        set_obj16(g, field, (uint16_t)(low + 1u));
    } else if (value >= high) {
        set_obj16(g, field, (uint16_t)(high - 1u));
    } else {
        return false;
    }
    return true;
}

ROUTINE(chop_register_keep_in_room) {
    uint8_t clamped = clamp_spot(g, SPOT_X, 0x0E20u, 0x0EE0u) ? 1u : 0u;
    bool below = obj16(g, SPOT_Y) >= 0x01D8u;
    if (clamp_spot(g, SPOT_Y, 0x0138u, 0x01D8u)) {
        clamped++;
    }
    g->x = clamped;
    set_a8(g, clamped);
    g->c = below;
    g->z = clamped == 0u;
}
