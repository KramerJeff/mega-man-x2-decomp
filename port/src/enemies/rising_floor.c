#include "helpers.h"

#define FLOOR_TIMER 0x33u
#define FLOOR_STOOD_ON 0x34u
#define FLOOR_LAYER_DONE 0x35u
#define ROOM_REQUEST 0x1E98u
#define ROOM_REQUEST_BUSY 0x1EAAu

static void shake_now_and_then(Game *g) {
    set_a8(g, (uint8_t)(ram8(g, WRAM_FRAME_COUNTER) & 0x1Fu));
    if ((uint8_t)g->a == 0u) {
        set_a8(g, 0x20u);
        start_shake_y(g);
    }
}

static void burst(Game *g) {
    set_ram16(g, 0x0000u, 0xFFE0u);
    set_ram16(g, 0x0002u, 0xFFC0u);
    set_ram16(g, 0x0004u, 0x003Fu);
    set_ram16(g, 0x0006u, 0x007Fu);
    set_ram16(g, 0x0008u, 0x0003u);
    spawn_random_explosions(g);
}

ROUTINE(update_rising_floor) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: rising_floor_start(g); break;
    case 2u: rising_floor_run(g); break;
    case 4u: rising_floor_remove(g); break;
    default: break;
    }
}

ROUTINE(rising_floor_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: rising_floor_wait_near(g); break;
    case 2u: rising_floor_load(g); break;
    default: break;
    }
}

ROUTINE(rising_floor_wait_near) {
    if (ram16(g, WRAM_PLAYER_X) < 0x1D00u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Au);
    set_ram8(g, ROOM_REQUEST_BUSY, 0x0Au);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x1E00u);
    set_obj16(g, OBJ_X, 0x1E80u);
    set_obj16(g, OBJ_Y, 0x1380u);
    set_obj16(g, OBJ_LAYER, 0x0580u);
    set_obj16(g, OBJ_ANIM_STEP, 0x01F0u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_VISIBLE, 3u);
    set_obj8(g, OBJ_HEALTH, 0x7Fu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_CONTACT, 0u);
    set_obj8(g, FLOOR_STOOD_ON, 0u);
    set_obj8(g, FLOOR_LAYER_DONE, 0u);
    set_obj8(g, FLOOR_TIMER, 0x21u);
    set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) & ~2u));
}

ROUTINE(rising_floor_load) {
    back_layer_follow_object(g);
    add_obj8(g, FLOOR_TIMER, -1);
    if (obj8(g, FLOOR_TIMER) == 0u) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) | 2u));
    }
}

ROUTINE(rising_floor_run) {
    set_obj8(g, OBJ_CONTACT, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)RISING_FLOOR_RUN_HITBOX_2);
    push_player_out(g);
    touch_player(g);
    if (obj8(g, OBJ_CONTACT) & 1u) {
        set_obj8(g, FLOOR_STOOD_ON, obj8(g, OBJ_CONTACT));
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)RISING_FLOOR_RUN_HITBOX);
    push_player_out(g);
    touch_player(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: rising_floor_wait_step_on(g); break;
    case 2u: rising_floor_rumble(g); break;
    case 4u: rising_floor_take_off(g); break;
    case 6u: rising_floor_climb(g); break;
    case 8u: rising_floor_change_area(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (g->n) {
        set_obj8(g, OBJ_HEALTH, 0x7Fu);
    }
    if (obj8(g, OBJ_CONTACT) & 1u) {
        carry_player(g);
    }
    if (!(obj8(g, FLOOR_LAYER_DONE) & 0x40u)) {
        back_layer_follow_object(g);
    }
}

ROUTINE(rising_floor_wait_step_on) {
    if (obj8(g, FLOOR_STOOD_ON) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_ram8(g, WRAM_PLAYER_LOOK, 0x30u);
        set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) | 4u));
        player_enter_door(g);
        set_a8(g, 0x78u);
        set_obj8(g, FLOOR_TIMER, 0x78u);
        start_shake_y(g);
        g->x = ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X) ? 0u : 0x40u;
        set_ram8(g, WRAM_PLAYER_FACING, (uint8_t)g->x);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0u);
    }
    if (ram16(g, WRAM_PLAYER_X) > 0x1E00u) {
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x1E00u);
    }
}

ROUTINE(rising_floor_rumble) {
    add_obj8(g, FLOOR_TIMER, -1);
    if (obj8(g, FLOOR_TIMER) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        play_sound_here(g, 0x79u);
        force_new_power(g);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_Y_ACCEL, 0x0010u);
    } else if ((obj8(g, FLOOR_TIMER) & 0x0Fu) == 0u) {
        play_sound_here(g, 0x78u);
    }
}

ROUTINE(rising_floor_take_off) {
    move_speed_y_brake_x(g);
    if (obj16(g, OBJ_Y_SPEED) > 0x0900u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0900u);
        g->x = 6u;
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
    shake_now_and_then(g);
    rising_floor_scroll_layer_3(g);
}

ROUTINE(rising_floor_climb) {
    move_brake_both(g);
    if (obj16(g, OBJ_Y_SPEED) <= 0x0400u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    }
    if (obj16(g, OBJ_Y) < 0x0A80u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    shake_now_and_then(g);
    rising_floor_scroll_layer_3(g);
    burst(g);
}

ROUTINE(rising_floor_change_area) {
    rising_floor_scroll_layer_3(g);
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: rising_floor_white_begin(g); break;
    case 2u: rising_floor_white_wait(g); break;
    case 4u: rising_floor_white_out(g); break;
    case 6u: rising_floor_drop_player(g); break;
    case 8u: rising_floor_fade_back(g); break;
    default: break;
    }
}

ROUTINE(rising_floor_white_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, FLOOR_TIMER, 2u);
}

ROUTINE(rising_floor_white_wait) {
    set_obj8(g, OBJ_STEP, 4u);
}

static void move_to_next_area(Game *g) {
    set_obj8(g, OBJ_STEP, 6u);
    set_obj8(g, FLOOR_LAYER_DONE, (uint8_t)(obj8(g, FLOOR_LAYER_DONE) | 0x40u));
    set_a8(g, 1u);
    set_ram8(g, WRAM_CHECKPOINT, 1u);
    g->y = 0x6Eu;
    load_palette_set(g);
    set_a8(g, 2u);
    set_ram8(g, WRAM_SECTION_DATA + 2u, 2u);
    load_section_palettes_long(g);
    set_ram16(g, WRAM_PLAYER_X,
              (uint16_t)(ram16(g, WRAM_PLAYER_X) - ram16(g, WRAM_CAMERA_X) + 0x1760u));
    set_ram16(g, WRAM_PLAYER_Y, 0x0060u);
    set_ram16(g, WRAM_CAMERA_X, 0x1760u);
    set_ram16(g, WRAM_CAMERA_Y, 0u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x17A0u);
    set_ram16(g, WRAM_CAMERA_MIN_X, 0u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x1E00u);
    set_ram16(g, WRAM_CAMERA_MAX_X, 0x1E00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0u);
    set_ram16(g, WRAM_CAMERA_MIN_Y, 0u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0318u);
    set_ram16(g, WRAM_CAMERA_MAX_Y, 0x0318u);
}

ROUTINE(rising_floor_white_out) {
    add_obj8(g, FLOOR_TIMER, -1);
    if (obj8(g, FLOOR_TIMER) == 0u) {
        set_obj8(g, FLOOR_TIMER, 2u);
        add_ram8(g, WRAM_FIXED_RED, 1);
        add_ram8(g, WRAM_FIXED_GREEN, 1);
        add_ram8(g, WRAM_FIXED_BLUE, 1);
        if (ram8(g, WRAM_FIXED_RED) == 0x1Fu) {
            move_to_next_area(g);
        }
    }
    burst(g);
}

ROUTINE(rising_floor_drop_player) {
    if (ram16(g, WRAM_PLAYER_Y) >= 0x0300u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_ram8(g, WRAM_PLAYER_FACING, 0x40u);
    }
}

ROUTINE(rising_floor_fade_back) {
    add_ram8(g, WRAM_FIXED_RED, -1);
    add_ram8(g, WRAM_FIXED_GREEN, -1);
    add_ram8(g, WRAM_FIXED_BLUE, -1);
    if (ram8(g, WRAM_FIXED_BLUE) == 0u) {
        set_ram8(g, WRAM_COLOUR_MATH, 0u);
        set_obj8(g, OBJ_STATE, 4u);
        set_ram8(g, ROOM_REQUEST, 1u);
        set_ram8(g, ROOM_REQUEST_BUSY, 0u);
    }
}

ROUTINE(rising_floor_remove) {
    remove_object(g);
}

ROUTINE(rising_floor_scroll_layer_3) {
    add_ram16(g, WRAM_BG3_Y, -8);
}
