#include "helpers.h"
#include "../enemy_shots/cx4.h"

#define BEAM_TIMER 0x33u
#define FLASH_TIMER 0x34u
#define COLOUR_STEP 0x35u
#define BASE_ATTR 0x36u
#define WINGS 0x38u
#define WING_FRAME 0x3Au
#define WING_SCRIPT 0x3Bu
#define BEAM_ANGLE 0x3Cu
#define DYING_STEP 0x3Eu
#define LOADING_FLAG 0x0040u
#define MIRROR 0x40u
#define BEAM_ANGLE_PARAM 0x7F8Cu
#define BEAM_ANGLE_PARAM_2 0x7F8Fu
#define BEAM_LENGTH_PARAM 0x7F92u
#define WINDOW_LOGIC_COPY 0x1FAAu
#define OBJ_WINDOW_LOGIC_COPY 0x1FABu
#define WH0 0x2126u
#define WH1 0x2127u
#define WBGLOG 0x212Au
#define WOBJLOG 0x212Bu
#define TMW 0x212Eu
#define TSW 0x212Fu

static void set_attr_bits(Game *g, uint8_t bits) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | bits));
}

static void clear_attr_bits(Game *g, uint8_t bits) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~bits));
}

static void face_hit_side(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & ~MIRROR) | ram8(g, WRAM_HIT_SIDE)));
}

static void go_sub_state(Game *g, uint8_t sub_state) {
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static void stop_speeds(Game *g) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

static void turn_x_speed(Game *g) {
    set_obj16(g, OBJ_X_SPEED, (uint16_t)(0u - obj16(g, OBJ_X_SPEED)));
}

static bool player_is_right(const Game *g) {
    return ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X);
}

static void flap_sound(Game *g) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x1Fu) == 0u) {
        play_sound_here(g, 0x73u);
    }
}

static void show_beam_window(Game *g) {
    set_ram8(g, WRAM_HDMA_CHANNELS + 14u, 1u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 21u, 1u);
    set_ram8(g, WRAM_MESSAGE_STATE, (uint8_t)(ram8(g, WRAM_MESSAGE_STATE) | 0x80u));
}

static void draw_beam(Game *g) {
    flying_moth_beam_colours(g);
    flying_moth_build_beam(g);
    flying_moth_copy_beam_window(g);
}

ROUTINE(update_flying_moth) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: flying_moth_enter(g); break;
    case 2u: flying_moth_fight(g); break;
    case 4u: flying_moth_dying(g); break;
    default: break;
    }
}

ROUTINE(flying_moth_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: flying_moth_load(g); break;
    case 2u: flying_moth_start(g); break;
    default: break;
    }
}

ROUTINE(flying_moth_load) {
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)FLYING_MOTH_HOVER_HITBOX);
    g->x = 0x0Fu;
    check_stage_12(g);
    if (g->z) {
        g->x = 0x01u;
    }
    set_ram8(g, WRAM_SECTION_DATA, (uint8_t)g->x);
    start_load_section_sprites_long(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(flying_moth_start) {
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_WEAKNESS, 0x16u);
    set_obj8(g, BASE_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, BEAM_TIMER, 0u);
    set_obj8(g, OBJ_DAMAGE, 8u);
    start_anim(g, 1u);
    find_effect_slot(g);
    uint16_t wings = g->x;
    set_obj16(g, WINGS, wings);
    add_ram8(g, wings + OBJ_ACTIVE, 1);
    set_ram8(g, wings + OBJ_TYPE, 0x10u);
    set_ram8(g, wings + OBJ_PARAM, 0x21u);
    set_ram8(g, wings + OBJ_STATE, 0u);
    set_ram8(g, wings + OBJ_SUB_STATE, 0x1Eu);
    set_ram8(g, wings + OBJ_STEP, 0x1Eu);
    set_ram8(g, wings + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & 0xF1u));
    set_ram16(g, wings + OBJ_SPAWN_FLAG, g->dp);
    set_ram16(g, wings + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, wings + OBJ_Y, obj16(g, OBJ_Y));
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    check_stage_12(g);
    if (!g->z) {
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0620u);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0700u);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x1400u);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x1400u);
    } else {
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0400u);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0500u);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0400u);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x0400u);
    }
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, WING_FRAME, 1u);
    set_obj8(g, FLASH_TIMER, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    go_sub_state(g, 0u);
}

ROUTINE(flying_moth_fight) {
    end_if_player_dead(g);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    flying_moth_flash(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: flying_moth_hover(g); break;
    case 2u: flying_moth_swoop(g); break;
    case 4u: flying_moth_beam(g); break;
    case 6u: flying_moth_flinch(g); break;
    default: break;
    }
    flying_moth_place_wings(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            play_sound_here(g, 0x21u);
            set_obj8(g, OBJ_STATE, 4u);
            go_sub_state(g, 0u);
            set_obj8(g, DYING_STEP, 0u);
            return;
        }
        play_sound_here(g, 0x21u);
        flying_moth_beam_off(g);
        set_obj8(g, FLASH_TIMER, 0x3Cu);
        set_obj8(g, OBJ_WEAKNESS, 0x05u);
        uint8_t shot = ram8(g, WRAM_HIT_SHOT_TYPE);
        if (shot == 0x0Eu || shot == 0x17u || shot == 0x23u) {
            go_sub_state(g, 6u);
        }
    }
    hurt_player_on_touch(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(flying_moth_hover) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        start_anim(g, 1u);
        set_obj8(g, WING_SCRIPT, 0x80u);
        set_obj16(g, OBJ_X_SPEED, 0xFF00u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)FLYING_MOTH_HOVER_HITBOX);
        set_obj8(g, OBJ_Y_ACCEL, 0x10u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        clear_attr_bits(g, MIRROR);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x1Fu) == 0u) {
        play_sound_here(g, 0x73u);
        clear_attr_bits(g, MIRROR);
        set_obj16(g, OBJ_X_SPEED, 0xFF00u);
        if (player_is_right(g)) {
            set_obj16(g, OBJ_X_SPEED, 0x0100u);
            set_attr_bits(g, MIRROR);
        }
    }
    uint16_t player_y = ram16(g, WRAM_PLAYER_Y);
    uint16_t target = (uint16_t)(player_y - 0x80u);
    uint16_t away = (uint16_t)(target - obj16(g, OBJ_Y) - (player_y >= 0x80u ? 0u : 1u));
    if ((away & 0x8000u) != 0u) {
        away = (uint16_t)(0u - away);
    }
    if (away < 0x10u) {
        go_sub_state(g, 2u);
        return;
    }
    if (target >= obj16(g, OBJ_Y)) {
        move_brake_both(g);
    } else {
        move_speed_y_brake_x(g);
    }
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) != 0u) {
        turn_x_speed(g);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) ^ MIRROR));
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
}

ROUTINE(flying_moth_swoop) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: flying_moth_swoop_start(g); break;
    case 2u: flying_moth_swoop_open(g); break;
    case 4u: flying_moth_swoop_turn(g); break;
    case 6u: flying_moth_swoop_fly(g); break;
    case 8u: flying_moth_swoop_end(g); break;
    default: break;
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x07u) == 0u) {
        flying_moth_drop_dust(g);
    }
}

ROUTINE(flying_moth_swoop_start) {
    set_obj8(g, OBJ_X_ACCEL, 0x20u);
    set_obj8(g, OBJ_Y_ACCEL, 0x01u);
    clear_attr_bits(g, MIRROR);
    set_obj16(g, OBJ_HITBOX, (uint16_t)FLYING_MOTH_SWOOP_START_HITBOX);
    set_obj16(g, OBJ_Y_SPEED, 0xFE80u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    if (player_is_right(g)) {
        set_attr_bits(g, MIRROR);
    }
    set_obj8(g, WING_SCRIPT, 0x83u);
    start_anim(g, 2u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(flying_moth_swoop_open) {
    flying_moth_move(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj16(g, OBJ_HITBOX, 0xD611u);
        set_obj8(g, WING_FRAME, 0u);
        start_anim(g, 4u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(flying_moth_swoop_turn) {
    flying_moth_move(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        start_anim(g, 5u);
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(flying_moth_swoop_fly) {
    flying_moth_move(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) == 0u) {
        return;
    }
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0x30u);
    probe_terrain_long(g);
    if ((uint8_t)g->a >= 0x33u) {
        go_sub_state(g, 0u);
        return;
    }
    if (obj8(g, OBJ_VISIBLE) != 0u && (random8(g) & 1u) == 0u) {
        go_sub_state(g, 4u);
        return;
    }
    uint16_t above = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y));
    if ((above & 0x8000u) != 0u || above < 0x30u) {
        return;
    }
    set_obj8(g, WING_FRAME, 1u);
    set_obj8(g, WING_SCRIPT, 0x83u);
    start_anim(g, 2u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)FLYING_MOTH_SWOOP_START_HITBOX);
    set_obj8(g, OBJ_STEP, 8u);
}

ROUTINE(flying_moth_swoop_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        go_sub_state(g, 0u);
    }
}

ROUTINE(flying_moth_beam) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: flying_moth_beam_start(g); break;
    case 2u: flying_moth_beam_open(g); break;
    case 4u: flying_moth_beam_drift(g); break;
    case 6u: flying_moth_beam_charge(g); break;
    case 8u: flying_moth_beam_fire(g); break;
    default: break;
    }
}

ROUTINE(flying_moth_beam_start) {
    clear_attr_bits(g, MIRROR);
    set_obj16(g, OBJ_X_SPEED, 0xFE00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    if (player_is_right(g)) {
        turn_x_speed(g);
        set_attr_bits(g, MIRROR);
    }
    set_obj8(g, WING_FRAME, 1u);
    set_obj8(g, WING_SCRIPT, 0x83u);
    start_anim(g, 2u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 14u, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 21u, 0u);
    for (uint32_t i = 0u; i < 14u; i++) {
        set_ram8(g, 0x08DFu + i, rom8(g, FLYING_MOTH_BEAM_START_DATA + i));
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)FLYING_MOTH_SWOOP_START_HITBOX);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, BEAM_TIMER, 0x30u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(flying_moth_beam_open) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, WING_FRAME, 1u);
        set_obj8(g, WING_SCRIPT, 0x80u);
        start_anim(g, 1u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)FLYING_MOTH_HOVER_HITBOX);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(flying_moth_beam_drift) {
    flap_sound(g);
    add_obj8(g, BEAM_TIMER, -1);
    if (obj8(g, BEAM_TIMER) == 0u) {
        set_obj8(g, WING_FRAME, 0x81u);
        start_anim(g, 7u);
        set_obj8(g, OBJ_STEP, 6u);
        return;
    }
    move_object(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) != 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
    }
}

ROUTINE(flying_moth_beam_charge) {
    flap_sound(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    start_anim(g, 8u);
    set_obj8(g, BEAM_TIMER, 0x10u);
    set_ram8(g, WRAM_SCENE_VARS, ram8(g, WRAM_FIXED_RED));
    set_ram8(g, WRAM_SCENE_VARS + 1u, ram8(g, WRAM_FIXED_GREEN));
    set_ram8(g, WRAM_SCENE_VARS + 2u, ram8(g, WRAM_FIXED_BLUE));
    set_ram8(g, WRAM_FIXED_RED, 0xFFu);
    set_ram8(g, WRAM_FIXED_GREEN, 0xFFu);
    set_ram8(g, WRAM_FIXED_BLUE, 0xFFu);
    flying_moth_angle_to_player(g);
    bool right = (obj8(g, OBJ_ATTR) & MIRROR) != 0u;
    uint16_t angle = reg_read16(g, CX4_SPEED) & 0x01FFu;
    if (!right) {
        if (angle >= 0x00E0u) {
            angle = 0x00E0u;
        } else if (angle < 0x0080u) {
            angle = 0x0080u;
        }
    } else {
        if (angle < 0x0020u) {
            angle = 0x0020u;
        } else if (angle >= 0x0080u) {
            angle = 0x0080u;
        }
    }
    set_obj16(g, BEAM_ANGLE, angle);
    draw_beam(g);
    show_beam_window(g);
    set_obj8(g, COLOUR_STEP, 0u);
    play_sound_here(g, 0x74u);
    set_obj8(g, OBJ_STEP, 8u);
}

ROUTINE(flying_moth_beam_fire) {
    draw_beam(g);
    show_beam_window(g);
    add_obj8(g, BEAM_TIMER, -1);
    if (obj8(g, BEAM_TIMER) == 0u) {
        flying_moth_beam_off(g);
        set_obj8(g, WING_FRAME, 1u);
        go_sub_state(g, 0u);
        return;
    }
    if (ram8(g, WRAM_PLAYER_HURT_OFF) != 0u) {
        return;
    }
    flying_moth_beam_hits_player(g);
    if (g->z) {
        set_ram8(g, WRAM_PLAYER_DAMAGE, 2u);
        damage_player_knockback(g);
    }
}

ROUTINE(flying_moth_flinch) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        start_anim(g, 9u);
        face_hit_side(g);
        set_obj8(g, WING_FRAME, 1u);
        set_obj8(g, WING_SCRIPT, 0x86u);
        stop_speeds(g);
        set_obj8(g, OBJ_WEAKNESS, 0x05u);
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    if (obj8(g, FLASH_TIMER) < 0x1Eu) {
        go_sub_state(g, 0u);
    }
}

ROUTINE(flying_moth_dying) {
    g->x = obj8(g, DYING_STEP);
    switch (g->x) {
    case 0u: flying_moth_dying_start(g); break;
    case 2u: flying_moth_dying_fall(g); break;
    case 4u: flying_moth_dying_explode(g); break;
    case 6u: flying_moth_dying_end(g); break;
    default: break;
    }
    if (obj8(g, DYING_STEP) < 6u) {
        draw_on_screen(g);
    }
}

ROUTINE(flying_moth_dying_start) {
    set_ram8(g, WRAM_BOSS_BEATEN, 1u);
    player_enter_door(g);
    flying_moth_beam_off(g);
    face_hit_side(g);
    set_obj8(g, WING_SCRIPT, 0x86u);
    set_obj8(g, WING_FRAME, 1u);
    flying_moth_place_wings(g);
    start_anim(g, 9u);
    set_attr_bits(g, obj8(g, BASE_ATTR));
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    stop_speeds(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)FLYING_MOTH_DYING_START_HITBOX);
    set_obj8(g, DYING_STEP, 2u);
}

ROUTINE(flying_moth_dying_fall) {
    boss_explode(g);
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        return;
    }
    move_brake_both(g);
    if (obj16(g, OBJ_Y_SPEED) <= 0xFC00u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
    }
    flying_moth_place_wings(g);
    collide_terrain(g);
    uint8_t touch = obj8(g, OBJ_TERRAIN_TOUCH);
    if ((touch & 0x03u) != 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
    }
    if ((touch & 0x04u) != 0u) {
        set_obj8(g, DYING_STEP, 4u);
        set_obj8(g, BEAM_TIMER, 0u);
    }
}

ROUTINE(flying_moth_dying_explode) {
    boss_explode(g);
    if (obj8(g, BEAM_TIMER) != 0u) {
        set_obj8(g, WING_FRAME, 0u);
        flying_moth_place_wings(g);
        set_obj8(g, DYING_STEP, 6u);
    }
}

ROUTINE(flying_moth_dying_end) {
    boss_explode(g);
    if ((obj8(g, BEAM_TIMER) & 0x80u) == 0u) {
        return;
    }
    uint16_t wings = obj16(g, WINGS);
    set_ram16(g, wings, 0u);
    set_ram16(g, (uint16_t)(wings + 2u), 0u);
    g->x = (uint8_t)wings;
    g->y &= 0xFFu;
    check_stage_12(g);
    if (!g->z) {
        set_ram8(g, WRAM_WEAPON_ENERGY + 4u, 0xFFu);
        set_ram8(g, WRAM_STAGE_END, 1u);
    } else {
        play_boss_music(g);
        set_ram8(g, WRAM_REMATCHES_WON, (uint8_t)(ram8(g, WRAM_REMATCHES_WON) | 1u));
    }
    remove_object(g);
}

ROUTINE(flying_moth_flash) {
    uint8_t left = obj8(g, FLASH_TIMER);
    if (left == 0u) {
        return;
    }
    left = (uint8_t)(left - 1u);
    set_obj8(g, FLASH_TIMER, left);
    set_attr_bits(g, obj8(g, BASE_ATTR));
    if (left == 0u) {
        set_obj8(g, OBJ_WEAKNESS, 0x16u);
    } else if ((ram8(g, WRAM_MISSED_FRAMES) & 0x02u) != 0u) {
        clear_attr_bits(g, 0x0Eu);
    }
}

ROUTINE(flying_moth_place_wings) {
    uint16_t wings = obj16(g, WINGS);
    set_ram16(g, (uint16_t)(wings + 5u), obj16(g, OBJ_X));
    set_ram16(g, (uint16_t)(wings + 8u), obj16(g, OBJ_Y));
    set_ram8(g, (uint16_t)(wings + 3u), (uint8_t)(obj8(g, WING_FRAME) & 0x7Fu));
    uint8_t script = obj8(g, WING_SCRIPT);
    if (script != 0u) {
        set_ram8(g, (uint16_t)(wings + 0x0Bu), script);
        set_obj8(g, WING_SCRIPT, 0u);
    }
    set_ram8(g, (uint16_t)(wings + 0x11u), obj8(g, OBJ_ATTR));
    g->x = (uint8_t)wings;
    g->y &= 0xFFu;
}

ROUTINE(flying_moth_drop_dust) {
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t dust = g->x;
        add_ram8(g, dust + OBJ_ACTIVE, 1);
        set_ram8(g, dust + OBJ_TYPE, 0x23u);
        set_ram8(g, dust + OBJ_PARAM, 0u);
        set_ram8(g, dust + OBJ_STATE, 0u);
        set_ram16(g, dust + OBJ_SUB_STATE, 0u);
        set_ram16(g, dust + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, dust + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(flying_moth_move) {
    if ((obj8(g, OBJ_ATTR) & MIRROR) != 0u) {
        move_speed_both(g);
    } else {
        move_speed_y_brake_x(g);
    }
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) != 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0xFE80u);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) ^ MIRROR));
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
}

ROUTINE(flying_moth_beam_hits_player) {
    flying_moth_angle_to_player(g);
    uint16_t angle = reg_read16(g, CX4_SPEED);
    bool hit = false;
    if (angle < 0x0100u) {
        uint8_t at = (uint8_t)angle;
        uint8_t edge = (uint8_t)(obj8(g, BEAM_ANGLE) - 4u);
        hit = edge < at && (uint8_t)(edge + 8u) >= at;
    }
    g->z = hit;
}

ROUTINE(flying_moth_angle_to_player) {
    g->x &= 0xFFu;
    reg_write16(g, CX4_X, (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)));
    reg_write16(g, CX4_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y)));
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    call_cx4(g, 0x1Fu);
}

ROUTINE(flying_moth_build_beam) {
    g->x &= 0xFFu;
    uint16_t angle = (uint16_t)((0x80u - obj16(g, BEAM_ANGLE)) & 0x01FFu);
    reg_write16(g, BEAM_ANGLE_PARAM, angle);
    reg_write16(g, BEAM_ANGLE_PARAM_2, angle);
    reg_write16(g, BEAM_LENGTH_PARAM, 0x0F00u);
    reg_write16(g, CX4_X, ram16(g, WRAM_CAMERA_X));
    reg_write16(g, CX4_Y, ram16(g, WRAM_CAMERA_Y));
    uint16_t mouth = (obj8(g, OBJ_ATTR) & MIRROR) != 0u ? 0x0006u : 0xFFECu;
    reg_write16(g, CX4_SPEED, (uint16_t)(mouth + obj16(g, OBJ_X)));
    reg_write16(g, CX4_X_SPEED, (uint16_t)(obj16(g, OBJ_Y) + 6u));
    for (int at = 0x12; at >= 0; at -= 3) {
        reg_write8(g, CX4_X_HIGH + (uint32_t)at, 0u);
    }
    g->x = 0xFDu;
    call_cx4(g, 0x22u);
}

ROUTINE(flying_moth_beam_off) {
    set_ram8(g, WRAM_HDMA_CHANNELS + 14u, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 21u, 0u);
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    reg_write8(g, WH0, 0xFFu);
    reg_write8(g, WH1, 0u);
    set_ram8(g, WRAM_MESSAGE_STATE, (uint8_t)(ram8(g, WRAM_MESSAGE_STATE) & 0x7Fu));
}

static void copy_window_table(Game *g, uint32_t from, uint32_t to) {
    for (uint32_t i = 0u; i < 0xE2u; i++) {
        set_ram8(g, to + i, reg_read8(g, from + i));
    }
}

ROUTINE(flying_moth_copy_beam_window) {
    bool odd = (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
    uint32_t to = odd ? 0x1E200u : 0x1E000u;
    uint32_t table = odd ? FLYING_MOTH_COPY_BEAM_WINDOW_DATA_2 : FLYING_MOTH_COPY_BEAM_WINDOW_DATA;
    copy_window_table(g, 0x6800u, to);
    copy_window_table(g, 0x6900u, to + 0x100u);
    for (uint32_t i = 0u; i < 14u; i++) {
        set_ram8(g, 0x095Cu + i, rom8(g, table + i));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(flying_moth_beam_colours) {
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0x20u);
    reg_write8(g, WBGLOG, 0u);
    set_ram8(g, WINDOW_LOGIC_COPY, 0u);
    reg_write8(g, WOBJLOG, 0u);
    set_ram8(g, OBJ_WINDOW_LOGIC_COPY, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0x10u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x17u);
    uint8_t step = obj8(g, COLOUR_STEP);
    set_ram8(g, WRAM_FIXED_RED, rom8(g, FLYING_MOTH_BEAM_COLOURS_FIXED_RED + step));
    set_ram8(g, WRAM_FIXED_GREEN, rom8(g, FLYING_MOTH_BEAM_COLOURS_FIXED_GREEN + step));
    set_ram8(g, WRAM_FIXED_BLUE, rom8(g, FLYING_MOTH_BEAM_COLOURS_FIXED_BLUE + step));
    step = (uint8_t)(step + 3u);
    if (step >= 0x15u) {
        step = 0u;
    }
    g->x = step;
    set_obj8(g, COLOUR_STEP, step);
    reg_write8(g, TMW, 0x17u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0x17u);
    reg_write8(g, TSW, 0u);
    set_ram8(g, WRAM_WINDOW_SUB, 0u);
}
