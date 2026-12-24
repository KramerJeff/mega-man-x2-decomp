#include "helpers.h"

#define CORE_TIMER 0x33u
#define CORE_MOVES 0x34u
#define ARM_LENGTH 0x35u
#define CORE_FLASH 0x36u
#define CORE_RAMMING 0x37u
#define CORE_AT_TOP 0x38u
#define ARM_REST_Y 0x39u
#define CORE_LEFT_ARM 0x39u
#define ARM_SHAKE_STEP 0x3Bu
#define CORE_RIGHT_ARM 0x3Bu
#define ARM_SHAKE_TIMER 0x3Cu
#define ARM_CORE 0x3Du
#define ARM_CRUSHES 0x3Fu

#define LEFT_ARM_STEP (WRAM_SCENE_VARS)
#define RIGHT_ARM_STEP (WRAM_SCENE_VARS + 1u)
#define FLOOR_Y (WRAM_SCENE_VARS + 2u)
#define SHOTS_STATE (WRAM_SCENE_VARS + 4u)
#define ARMS_DEFEATED (WRAM_SCENE_VARS + 11u)

#define BACK_LAYER_BOSS 0x1EAAu
#define LOADING_FLAG 0x0040u
#define BLOCK_X 0x002Cu
#define BLOCK_Y 0x002Eu
#define PLAYER_OBJECT 0x09D8u
#define SOLID_BOXES 0xD92Fu
#define CRUSH_BOXES 0xD989u

static void set_state(Game *g, uint8_t state) {
    set_obj8(g, OBJ_STATE, state);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

static void next_sub_state(Game *g, uint8_t sub_state) {
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static void set_glow(Game *g, uint8_t level) {
    set_ram8(g, WRAM_FIXED_RED, level);
    set_ram8(g, WRAM_FIXED_GREEN, level);
    set_ram8(g, WRAM_FIXED_BLUE, level);
}

static bool count_down(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

static void set_arm_step(Game *g, uint8_t step) {
    set_a8(g, step);
    set_ram8(g, obj8(g, OBJ_PARAM) == 2u ? LEFT_ARM_STEP : RIGHT_ARM_STEP, step);
}

static void change_floor(Game *g, uint8_t blocks) {
    set_a8(g, blocks);
    change_blocks_at(g);
}

static void start_side_speed(Game *g) {
    set_obj16(g, OBJ_X_SPEED, ram16(g, WRAM_PLAYER_X) >= 0x0C80u ? 0x0200u : 0xFE00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

ROUTINE(update_agile_machine) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: agile_machine_core(g); break;
    case 2u: agile_machine_arm(g); break;
    case 4u: agile_machine_arm(g); break;
    default: break;
    }
}

ROUTINE(agile_machine_core) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: agile_machine_intro(g); break;
    case 2u: agile_machine_fight(g); break;
    case 4u: agile_machine_defeated(g); break;
    case 6u: agile_machine_explode(g); break;
    default: break;
    }
}

ROUTINE(agile_machine_intro) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: agile_machine_lock_room(g); break;
    case 0x2u: agile_machine_start(g); break;
    case 0x4u: agile_machine_spawn_arms(g); break;
    case 0x6u: agile_machine_enter(g); break;
    case 0x8u: agile_machine_fade_in(g); break;
    case 0xAu: agile_machine_fill_health(g); break;
    default: break;
    }
}

static void play_song_if_boss_music(Game *g, uint8_t song) {
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    if ((uint8_t)g->a != 0u) {
        set_a8(g, song);
        sound_play_song_long(g);
    }
}

ROUTINE(agile_machine_lock_room) {
    set_ram8(g, WRAM_PLAYER_LOOK, 0x30u);
    set_a8(g, 0x30u);
    player_enter_door(g);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0C00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x0C00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0C00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0C00u);
    set_ram8(g, WRAM_SECTION_DATA, 2u);
    set_a8(g, 0x62u);
    sound_upload_long(g);
    play_song_if_boss_music(g, 0x26u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_a8(g, 2u);
    start_load_section_sprites_long(g);
}

ROUTINE(agile_machine_start) {
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, CORE_AT_TOP, 0u);
    set_ram8(g, ARMS_DEFEATED, 0u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_WEAKNESS, 0x1Eu);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Au);
    set_ram8(g, BACK_LAYER_BOSS, 0x0Au);
    set_obj8(g, CORE_FLASH, 0u);
    set_obj8(g, CORE_RAMMING, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 2u);
    set_glow(g, 0x1Fu);
    set_obj16(g, OBJ_X, 0x0C78u);
    set_obj16(g, OBJ_Y, 0x0B40u);
    set_obj16(g, OBJ_LAYER, 0x0668u);
    set_obj16(g, OBJ_ANIM_STEP, 0x0538u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    back_layer_follow_object(g);
}

ROUTINE(agile_machine_spawn_arms) {
    set_obj16(g, OBJ_X, 0x0C78u);
    set_obj16(g, OBJ_Y, 0x0BE8u);
    set_ram16(g, FLOOR_Y, 0x0CB0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)AGILE_MACHINE_SPAWN_ARMS_HITBOX);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_a8(g, 2u);
    spawn_agile_machine_arm(g);
    set_obj16(g, CORE_LEFT_ARM, g->x);
    set_a8(g, 4u);
    spawn_agile_machine_arm(g);
    set_obj16(g, CORE_RIGHT_ARM, g->x);
    g->x &= 0xFFu;
    set_ram8(g, LEFT_ARM_STEP, 0u);
    set_ram8(g, RIGHT_ARM_STEP, 0u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(agile_machine_enter) {
    uint16_t height = (uint16_t)(obj16(g, OBJ_Y) + 2u);
    set_obj16(g, OBJ_Y, height);
    if (height == 0x0C28u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
    back_layer_follow_object(g);
}

ROUTINE(agile_machine_fade_in) {
    if (ram8(g, WRAM_FRAME_COUNTER) & 1u) {
        uint8_t level = (uint8_t)(ram8(g, WRAM_FIXED_RED) - 1u);
        set_glow(g, level);
        if (level == 0u) {
            set_obj8(g, CORE_TIMER, 2u);
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        }
    }
    back_layer_follow_object(g);
}

ROUTINE(agile_machine_fill_health) {
    if (count_down(g, CORE_TIMER)) {
        set_obj8(g, CORE_TIMER, 2u);
        uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
        if (health != 0x20u) {
            set_obj8(g, OBJ_HEALTH, (uint8_t)((health + 1u) | 0x80u));
            play_sound_here(g, 0x15u);
            return;
        }
        player_leave_door(g);
        play_song_if_boss_music(g, 0x1Bu);
        set_state(g, 2u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    back_layer_follow_object(g);
}

static void take_core_hits(Game *g) {
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            play_sound_here(g, 0x21u);
            set_ram8(g, WRAM_BOSS_BEATEN, 1u);
            set_ram8(g, WRAM_COLOUR_SELECT, 0u);
            set_ram8(g, WRAM_COLOUR_MATH, 0u);
            set_glow(g, 0u);
            set_obj8(g, CORE_RAMMING, 0u);
            set_state(g, 4u);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
        play_sound_here(g, 0x21u);
        set_obj8(g, CORE_FLASH, 0x3Cu);
        set_obj8(g, OBJ_WEAKNESS, 5u);
    }
    if (obj8(g, CORE_FLASH) != 0u) {
        if (count_down(g, CORE_FLASH)) {
            set_obj8(g, OBJ_WEAKNESS, 0x1Eu);
        }
        if (ram8(g, WRAM_FRAME_COUNTER) & 2u) {
            set_glow(g, 0x1Fu);
        }
    }
    back_layer_follow_object(g);
}

ROUTINE(agile_machine_fight) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        set_obj8(g, OBJ_INVULNERABLE, 1u);
    }
    if (obj8(g, CORE_RAMMING) == 0u) {
        set_glow(g, 0u);
    }
    uint16_t below = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y));
    if (!(below & 0x8000u) && below >= 0x80u) {
        set_ram16(g, WRAM_PLAYER_Y, (uint16_t)(obj16(g, OBJ_Y) - 0x80u));
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: agile_machine_drift(g); break;
    case 0x2u: agile_machine_choose_attack(g); break;
    case 0x4u: agile_machine_extend_arms(g); break;
    case 0x6u: agile_machine_after_extend(g); break;
    case 0x8u: agile_machine_drop_arms(g); break;
    case 0xAu: agile_machine_ram(g); break;
    case 0xCu: agile_machine_six_shots(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    take_core_hits(g);
}

static void pick_moves(Game *g, uint32_t table) {
    g->x = random8(g) & 7u;
    set_obj8(g, CORE_MOVES, rom8(g, table + g->x));
    set_obj8(g, CORE_TIMER, 1u);
}

ROUTINE(agile_machine_drift) {
    if (obj8(g, OBJ_STEP) == 0u) {
        pick_moves(g, AGILE_MACHINE_DRIFT_DATA);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    if (count_down(g, CORE_TIMER)) {
        if (count_down(g, CORE_MOVES)) {
            next_sub_state(g, 2u);
            return;
        }
        agile_machine_pick_drift(g);
    }
    move_object(g);
}

ROUTINE(agile_machine_choose_attack) {
    if (obj8(g, CORE_AT_TOP) == 0u) {
        uint8_t roll = random8(g);
        g->x = roll < 0x6Cu ? 0x04u : roll < 0xAAu ? 0x0Au : 0x0Cu;
    } else {
        g->x = random8(g) < 0x30u ? 0x0Au : 0x0Cu;
    }
    next_sub_state(g, (uint8_t)g->x);
}

static void place_arms(Game *g) {
    uint16_t left = obj16(g, CORE_LEFT_ARM);
    uint16_t right = obj16(g, CORE_RIGHT_ARM);
    uint16_t across = (uint16_t)(obj16(g, OBJ_X) - 0x20u);
    set_ram16(g, left + OBJ_X, across);
    set_ram16(g, right + OBJ_X, (uint16_t)(across + 0x40u));
    uint16_t down = (uint16_t)(obj16(g, OBJ_Y) + 3u);
    set_ram16(g, left + OBJ_Y, down);
    set_ram16(g, right + OBJ_Y, down);
    g->x = left & 0xFFu;
    g->y = right & 0xFFu;
}

ROUTINE(agile_machine_extend_arms) {
    if (obj8(g, OBJ_STEP) == 0u) {
        set_ram8(g, LEFT_ARM_STEP, 2u);
        set_ram8(g, RIGHT_ARM_STEP, 2u);
        add_obj8(g, OBJ_STEP, 1);
        place_arms(g);
        return;
    }
    if (ram8(g, LEFT_ARM_STEP) == 4u && ram8(g, RIGHT_ARM_STEP) == 4u) {
        next_sub_state(g, 6u);
    }
}

ROUTINE(agile_machine_after_extend) {
    next_sub_state(g, 8u);
}

ROUTINE(agile_machine_drop_arms) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: agile_machine_drop_start(g); break;
    case 2u: agile_machine_drop_drift(g); break;
    case 4u: agile_machine_drop_wait(g); break;
    case 6u: agile_machine_climb(g); break;
    default: break;
    }
}

ROUTINE(agile_machine_drop_start) {
    pick_moves(g, AGILE_MACHINE_DROP_START_DATA);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(agile_machine_drop_drift) {
    if (count_down(g, CORE_TIMER)) {
        if (count_down(g, CORE_MOVES)) {
            set_ram8(g, LEFT_ARM_STEP, 6u);
            set_ram8(g, RIGHT_ARM_STEP, 6u);
            set_obj8(g, OBJ_STEP, 4u);
            return;
        }
        agile_machine_pick_drift(g);
    }
    move_object(g);
}

ROUTINE(agile_machine_drop_wait) {
    uint8_t left = ram8(g, LEFT_ARM_STEP);
    uint8_t right = ram8(g, RIGHT_ARM_STEP);
    if (left == 8u && right == 8u) {
        next_sub_state(g, 0u);
        return;
    }
    if ((left | right) == 0u) {
        set_ram16(g, BLOCK_X, 0x0C10u);
        set_ram16(g, BLOCK_Y, (uint16_t)(ram16(g, FLOOR_Y) - 0x0100u));
        change_floor(g, 8u);
        set_obj8(g, CORE_MOVES, 8u);
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(agile_machine_climb) {
    add_obj16(g, OBJ_Y, -2);
    add_ram16(g, FLOOR_Y, -2);
    uint16_t camera = (uint16_t)(ram16(g, WRAM_CAMERA_TARGET_MIN_Y) - 2u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, camera);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, camera);
    if (!count_down(g, CORE_MOVES)) {
        return;
    }
    set_ram16(g, BLOCK_X, 0x0C10u);
    set_ram16(g, BLOCK_Y, (uint16_t)(ram16(g, FLOOR_Y) + 0x40u));
    change_floor(g, 9u);
    set_obj16(g, OBJ_CONTACT, 0x0C10u);
    set_ram16(g, BLOCK_Y, (uint16_t)(ram16(g, FLOOR_Y) + 0x50u));
    change_floor(g, 8u);
    if (ram16(g, WRAM_CAMERA_TARGET_MIN_Y) == 0x0200u) {
        add_obj8(g, CORE_AT_TOP, 1);
    }
    next_sub_state(g, 0u);
}

ROUTINE(agile_machine_ram) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: agile_machine_ram_start(g); break;
    case 2u: agile_machine_ram_glow(g); break;
    case 4u: agile_machine_ram_rush(g); break;
    case 6u: agile_machine_ram_return(g); break;
    case 8u: agile_machine_ram_end(g); break;
    default: break;
    }
}

ROUTINE(agile_machine_ram_start) {
    start_side_speed(g);
    set_obj8(g, OBJ_X_ACCEL, 0x20u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_glow(g, 0u);
    add_obj8(g, CORE_RAMMING, 1);
    set_obj8(g, CORE_FLASH, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    g->x &= 0xFFu;
}

ROUTINE(agile_machine_ram_glow) {
    uint8_t level = (uint8_t)(ram8(g, WRAM_FIXED_RED) + 2u);
    set_ram8(g, WRAM_FIXED_RED, level);
    if (level == 0x20u) {
        add_ram8(g, WRAM_FIXED_RED, -1);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(agile_machine_ram_rush) {
    if (obj8(g, OBJ_X_SPEED + 1u) & 0x80u) {
        move_brake_both(g);
    } else {
        move_brake_y_speed_x(g);
    }
    get_x_speed_size(g);
    if (g->a >= 0x0400u) {
        set_obj8(g, OBJ_X_ACCEL, 0u);
    }
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        set_a8(g, 0x1Eu);
        start_shake_x(g);
        play_sound_here(g, 0x22u);
        set_obj16(g, OBJ_X_SPEED, (uint16_t)(0u - obj16(g, OBJ_X_SPEED)));
        set_obj8(g, OBJ_X_ACCEL, 0x20u);
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(agile_machine_ram_return) {
    if (obj8(g, OBJ_X_SPEED + 1u) & 0x80u) {
        move_brake_y_speed_x(g);
    } else {
        move_brake_both(g);
    }
    get_x_speed_size(g);
    if (g->a < 0x0200u) {
        g->x = 0u;
        set_obj8(g, OBJ_X_ACCEL, 0u);
    }
    uint16_t away = (uint16_t)(obj16(g, OBJ_X) - 0x0C78u);
    if (away & 0x8000u) {
        away = (uint16_t)(0u - away);
    }
    if (away < 4u) {
        set_obj16(g, OBJ_X, 0x0C78u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_STEP, 8u);
    }
}

ROUTINE(agile_machine_ram_end) {
    uint8_t level = (uint8_t)(ram8(g, WRAM_FIXED_RED) - 2u);
    set_ram8(g, WRAM_FIXED_RED, level);
    if (level & 0x80u) {
        set_ram8(g, WRAM_FIXED_RED, 0u);
        set_obj8(g, CORE_RAMMING, 0u);
        set_obj8(g, OBJ_WEAKNESS, 0x1Eu);
        g->x = obj8(g, CORE_AT_TOP);
        next_sub_state(g, g->x != 0u ? 0u : 4u);
    }
}

ROUTINE(agile_machine_six_shots) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: agile_machine_six_shots_start(g); break;
    case 2u: agile_machine_six_shots_fire(g); break;
    case 4u: agile_machine_six_shots_wait(g); break;
    default: break;
    }
}

ROUTINE(agile_machine_six_shots_start) {
    set_ram8(g, SHOTS_STATE, 0u);
    find_enemy_slot(g);
    if (g->z) {
        set_ram8(g, g->x + OBJ_ACTIVE, (uint8_t)(ram8(g, g->x + OBJ_ACTIVE) + 1u));
        set_ram8(g, g->x + OBJ_TYPE, 0x5Du);
        set_obj8(g, OBJ_STEP, 2u);
    } else {
        next_sub_state(g, 0u);
    }
    g->x &= 0xFFu;
}

ROUTINE(agile_machine_six_shots_fire) {
    if (ram8(g, SHOTS_STATE) == 0u) {
        return;
    }
    uint8_t row = (uint8_t)((random8(g) & 7u) * 6u);
    for (uint32_t i = 0u; i < 6u; i++) {
        g->x = 0u;
        set_a8(g, 6u);
        spawn_agile_machine_shot(g);
        if (g->x != 0u) {
            g->y = (uint8_t)(row + i);
            set_ram8(g, g->x + 0x37u, rom8(g, AGILE_MACHINE_SIX_SHOTS_FIRE_DATA + g->y));
        }
    }
    start_side_speed(g);
    set_obj8(g, CORE_TIMER, 1u);
    set_obj8(g, OBJ_STEP, 4u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(agile_machine_six_shots_wait) {
    if (count_down(g, CORE_TIMER)) {
        if (ram8(g, SHOTS_STATE) & 0x80u) {
            next_sub_state(g, 0u);
            return;
        }
        agile_machine_pick_drift(g);
    }
    move_object(g);
}

ROUTINE(agile_machine_defeated) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: agile_machine_defeat_start(g); break;
    case 2u: agile_machine_defeat_talk(g); break;
    case 4u: agile_machine_defeat_drop_arms(g); break;
    case 6u: agile_machine_defeat_wait_arms(g); break;
    default: break;
    }
    back_layer_follow_object(g);
}

ROUTINE(agile_machine_defeat_start) {
    freeze_for_boss_death(g);
    set_obj8(g, CORE_TIMER, 0x1Eu);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(agile_machine_defeat_talk) {
    if (count_down(g, CORE_TIMER)) {
        unfreeze_after_boss_death(g);
        set_a8(g, 0x38u);
        open_message_window(g);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(agile_machine_defeat_drop_arms) {
    if (!(ram8(g, WRAM_MESSAGE_STATE) & 0x80u)) {
        set_ram8(g, ARMS_DEFEATED, 1u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(agile_machine_defeat_wait_arms) {
    if (ram8(g, ARMS_DEFEATED) & 0x80u) {
        set_obj8(g, CORE_TIMER, 0u);
        set_state(g, 6u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(agile_machine_explode) {
    if (!(obj8(g, CORE_TIMER) & 0x80u)) {
        boss_explode(g);
        return;
    }
    add_ram8(g, WRAM_STAGE_END, 1);
    set_ram8(g, WRAM_FINAL_STAGE, 3u);
    set_a8(g, 3u);
    remove_object(g);
}

ROUTINE(agile_machine_pick_drift) {
    set_obj8(g, CORE_TIMER, 8u);
    uint8_t roll = random8(g) & 0x0Fu;
    uint16_t across = obj16(g, OBJ_X);
    uint16_t speed = across == 0x0CA8u ? 0xFE00u : 0x0200u;
    if (roll >= 6u) {
        speed = across == 0x0C58u ? 0x0200u : 0xFE00u;
        if (roll >= 0x0Cu) {
            speed = 0u;
        }
    }
    set_obj16(g, OBJ_X_SPEED, speed);
    g->x = speed & 0xFFu;
    g->y = across & 0xFFu;
}

ROUTINE(spawn_agile_machine_arm) {
    uint8_t param = (uint8_t)g->a;
    set_ram8(g, 0x0000u, param);
    find_enemy_slot(g);
    if (g->z) {
        set_ram8(g, g->x + OBJ_ACTIVE, (uint8_t)(ram8(g, g->x + OBJ_ACTIVE) + 1u));
        set_ram8(g, g->x + OBJ_TYPE, 0x59u);
        set_ram8(g, g->x + OBJ_PARAM, param);
        set_ram16(g, g->x + ARM_CORE, g->dp);
    }
}

ROUTINE(get_x_speed_size) {
    uint16_t speed = obj16(g, OBJ_X_SPEED);
    g->a = (speed & 0x8000u) ? (uint16_t)(0u - speed) : speed;
}

ROUTINE(agile_machine_arm) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: agile_arm_start(g); break;
    case 2u: agile_arm_run(g); break;
    case 4u: agile_arm_destroyed(g); break;
    default: break;
    }
}

ROUTINE(agile_arm_start) {
    init_object(g);
    add_obj8(g, OBJ_ATTR, 4);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | (uint8_t)((obj8(g, OBJ_PARAM) & 4u) << 4)));
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 4u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, ARM_LENGTH, 0xFFu);
    set_state(g, 2u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(agile_arm_run) {
    if (ram8(g, ARMS_DEFEATED) != 0u) {
        set_state(g, 4u);
        if (!(obj8(g, ARM_LENGTH) & 0x80u)) {
            draw_on_screen(g);
        }
        return;
    }
    g->x = ram8(g, obj8(g, OBJ_PARAM) == 2u ? LEFT_ARM_STEP : RIGHT_ARM_STEP);
    switch (g->x) {
    case 0u: agile_arm_hidden(g); break;
    case 2u: agile_arm_extend(g); break;
    case 4u: agile_arm_hold(g); break;
    case 6u: agile_arm_drop(g); break;
    case 8u: agile_arm_hidden(g); break;
    default: break;
    }
}

ROUTINE(agile_arm_hidden) {
    set_obj8(g, ARM_LENGTH, 0xFFu);
}

static void arm_body(Game *g) {
    uint8_t length = obj8(g, ARM_LENGTH);
    if (!(length & 0x80u)) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)(length * 5u + CRUSH_BOXES));
        hurt_player_on_touch(g);
        if (obj8(g, ARM_CRUSHES) != 0u && !(obj8(g, OBJ_TERRAIN_TOUCH) & 4u)) {
            g->x = PLAYER_OBJECT;
            check_overlap(g);
            g->x &= 0xFFu;
            if (g->c) {
                agile_arm_shatter(g);
            }
        }
        if (obj8(g, OBJ_CONTACT) & 0x7Fu) {
            carry_player(g);
        }
    }
    draw_on_screen(g);
}

ROUTINE(agile_arm_extend) {
    agile_arm_push_player(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: agile_arm_extend_start(g); break;
    case 2u: agile_arm_extend_step(g); break;
    default: break;
    }
    set_obj8(g, ARM_CRUSHES, 0u);
    arm_body(g);
}

ROUTINE(agile_arm_extend_start) {
    set_obj8(g, ARM_LENGTH, 0u);
    start_anim(g, 0u);
    g->x = obj8(g, OBJ_PARAM);
    set_obj16(g, OBJ_X_SPEED, g->x == 2u ? 0xFC00u : 0x0400u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, CORE_TIMER, 4u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(agile_arm_extend_step) {
    move_object(g);
    if (!count_down(g, CORE_TIMER)) {
        return;
    }
    set_obj8(g, CORE_TIMER, 4u);
    g->x = obj8(g, OBJ_PARAM);
    if ((g->x == 2u ? 0x0C18u : 0x0CE8u) != obj16(g, OBJ_X)) {
        add_obj8(g, ARM_LENGTH, 1);
        start_anim(g, obj8(g, ARM_LENGTH));
        return;
    }
    set_a8(g, 0u);
    spawn_agile_machine_shot(g);
    g->x &= 0xFFu;
    set_a8(g, 0x1Eu);
    start_shake_x(g);
    play_sound_here(g, 0x22u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_arm_step(g, 4u);
}

ROUTINE(agile_arm_hold) {
    set_obj8(g, ARM_LENGTH, 6u);
    start_anim(g, 6u);
    agile_arm_push_player(g);
    set_obj8(g, ARM_CRUSHES, 0u);
    arm_body(g);
}

ROUTINE(agile_arm_drop) {
    agile_arm_push_player(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: agile_arm_drop_start(g); break;
    case 2u: agile_arm_drop_shake(g); break;
    case 4u: agile_arm_drop_fall(g); break;
    default: break;
    }
    set_obj8(g, ARM_CRUSHES, 1u);
    arm_body(g);
}

ROUTINE(agile_arm_drop_start) {
    set_obj16(g, ARM_REST_Y, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xFDC0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, ARM_SHAKE_STEP, 0u);
    set_obj8(g, ARM_SHAKE_TIMER, 0x1Eu);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    agile_arm_set_length(g);
}

ROUTINE(agile_arm_drop_shake) {
    if (count_down(g, ARM_SHAKE_TIMER)) {
        set_obj16(g, OBJ_Y, obj16(g, ARM_REST_Y));
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    g->x = obj8(g, ARM_SHAKE_STEP);
    uint16_t offset = (uint16_t)(int16_t)(int8_t)rom8(g, AGILE_ARM_DROP_SHAKE_DATA + g->x);
    set_ram16(g, 0x0000u, offset);
    set_obj16(g, OBJ_Y, (uint16_t)(offset + obj16(g, ARM_REST_Y)));
    g->x = (uint8_t)(g->x + 1u);
    if (g->x == 8u) {
        g->x = 0u;
    }
    set_obj8(g, ARM_SHAKE_STEP, (uint8_t)g->x);
}

ROUTINE(agile_arm_drop_fall) {
    g->x = obj8(g, OBJ_PARAM);
    if (ram8(g, g->x == 2u ? RIGHT_ARM_STEP : LEFT_ARM_STEP) == 8u) {
        agile_arm_shatter(g);
        return;
    }
    move_fall(g);
    agile_arm_set_solid_box(g);
    collide_terrain(g);
    if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 4u)) {
        return;
    }
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_a8(g, 0x1Eu);
    start_shake_y(g);
    play_sound_here(g, 0x34u);
    agile_arm_become_floor(g);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_ram8(g, obj8(g, OBJ_PARAM) == 2u ? LEFT_ARM_STEP : RIGHT_ARM_STEP, 0u);
}

ROUTINE(agile_arm_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: agile_arm_destroy_start(g); break;
    case 2u: agile_arm_destroy_wait(g); break;
    case 4u: agile_arm_destroy_end(g); break;
    default: break;
    }
}

ROUTINE(agile_arm_destroy_start) {
    set_obj8(g, OBJ_SUB_STATE, 4u);
    if (obj8(g, ARM_LENGTH) & 0x80u) {
        return;
    }
    agile_arm_set_length(g);
    spawn_agile_arm_explosions(g);
    set_obj8(g, CORE_TIMER, 0x1Eu);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(agile_arm_destroy_wait) {
    if (count_down(g, CORE_TIMER)) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(agile_arm_destroy_end) {
    set_ram8(g, ARMS_DEFEATED, 0xFFu);
    set_a8(g, 0xFFu);
    remove_object(g);
}

ROUTINE(agile_arm_set_length) {
    uint16_t core = obj16(g, ARM_CORE);
    uint16_t climbed = (uint16_t)(mem16(g, 0x060000u + core + OBJ_X) - 0x0C58u);
    g->x = (uint8_t)(climbed >> 4);
    uint8_t length = rom8(g, AGILE_ARM_SET_LENGTH_DATA + g->x);
    g->y = obj8(g, OBJ_PARAM);
    if (g->y != 2u) {
        length = rom8(g, AGILE_ARM_SET_LENGTH_DATA_2 + g->x);
    }
    set_obj8(g, ARM_LENGTH, length);
    start_anim(g, length);
}

ROUTINE(agile_arm_become_floor) {
    uint16_t across = 0x0C10u;
    g->x = obj8(g, OBJ_PARAM);
    if (g->x != 2u) {
        uint16_t width = (uint16_t)(obj8(g, ARM_LENGTH) * 16u);
        set_ram16(g, 0x0000u, width);
        across = (uint16_t)(0x0CE0u - width);
    }
    set_ram16(g, BLOCK_X, across);
    set_ram16(g, BLOCK_Y, ram16(g, FLOOR_Y));
    g->a = across;
    change_floor(g, obj8(g, ARM_LENGTH));
}

ROUTINE(spawn_agile_machine_shot) {
    uint8_t param = (uint8_t)g->a;
    set_ram8(g, 0x0000u, param);
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_ram8(g, slot + OBJ_ACTIVE, (uint8_t)(ram8(g, slot + OBJ_ACTIVE) + 1u));
        set_ram8(g, slot + OBJ_TYPE, 0x2Au);
        set_ram8(g, slot + OBJ_PARAM, param);
        set_ram8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram8(g, slot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_ram8(g, slot + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) - 2u));
        set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
    }
}

ROUTINE(agile_arm_push_player) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    if (!(obj8(g, ARM_LENGTH) & 0x80u)) {
        agile_arm_set_solid_box(g);
        push_player_out(g);
        touch_player(g);
    }
}

ROUTINE(agile_arm_set_solid_box) {
    uint16_t length = obj8(g, ARM_LENGTH);
    set_ram16(g, 0x0000u, length);
    g->a = (uint16_t)(length * 10u + SOLID_BOXES);
    set_obj16(g, OBJ_HITBOX, g->a);
}

ROUTINE(agile_arm_shatter) {
    spawn_agile_arm_explosions(g);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->x = obj8(g, OBJ_PARAM);
    set_arm_step(g, 8u);
}

ROUTINE(spawn_agile_arm_explosions) {
    uint8_t column = 0xFFu;
    do {
        column = (uint8_t)(column + 2u);
        uint16_t offset = (uint16_t)(column * 16u - 8u);
        g->y = obj8(g, OBJ_PARAM);
        if (g->y != 2u) {
            offset = (uint16_t)(0u - offset);
        }
        set_ram16(g, 0x0000u, (uint16_t)(offset + obj16(g, OBJ_X)));
        set_ram16(g, 0x0002u, obj16(g, OBJ_Y));
        set_ram16(g, 0x0004u, 0x0508u);
        g->a = 0x0508u;
        g->x = column;
        spawn_effect_at(g);
        g->x = column;
    } while (column < obj8(g, ARM_LENGTH));
}
