#include "helpers.h"

#define PALETTE 0x33u
#define TIMER 0x34u
#define FLASH_TIMER 0x35u
#define HOP_PHASE 0x36u
#define HOPS 0x37u
#define PUSH_TIME 0x38u
#define PUSH 0x39u
#define PUSH_HIGH 0x3Au
#define WEAKNESS_MASK 0x3Bu
#define REPEATS 0x3Cu
#define LAST_ATTACK 0x3Du
#define LEAPS_LEFT 0x3Eu
#define LOADING_FLAG 0x0040u
#define MIRROR 0x40u
#define GROUP_MIRROR 0x4000u
#define ARRIVED (WRAM_BOSS_VARS + 64u)
#define LEAPER_X (WRAM_BOSS_VARS + 65u)
#define LEAPER_Y (WRAM_BOSS_VARS + 67u)
#define LEAPER_ATTR (WRAM_BOSS_VARS + 69u)
#define ON_SCREEN (WRAM_BOSS_VARS + 70u)
#define FAR_FRACTION (WRAM_BOSS_VARS + 71u)
#define FAR_X (WRAM_BOSS_VARS + 72u)
#define FAR_X_HIGH (WRAM_BOSS_VARS + 73u)
#define FAR_CAMERA (WRAM_BOSS_VARS + 74u)
#define OSTRICH_TYPE 0x35u
#define SLICER_TYPE 0x17u
#define DUST_TYPE 0x24u
#define DEBRIS_TYPE 0x37u
#define RUNNER_SET 79u
#define LEAPER_SET 78u
#define DIVIDEND 0x4204u
#define DIVISOR 0x4206u
#define QUOTIENT 0x4214u

static void sound(Game *g, uint8_t number) {
    play_sound_here(g, number);
}

static void next_step(Game *g, uint8_t step) {
    set_a8(g, step);
    set_obj8(g, OBJ_STEP, step);
}

static void start_over(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

static bool ran_out(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

static bool animation_ended(Game *g) {
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    return obj8(g, OBJ_FRAME_FLAGS) >= 0x80u;
}

static bool animation_cue(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u;
}

static bool mirrored(const Game *g) {
    return (obj16(g, OBJ_GROUP) & GROUP_MIRROR) != 0u;
}

static bool negative16(uint32_t value) {
    return (value & 0x8000u) != 0u;
}

static uint16_t negate16(uint16_t value) {
    return (uint16_t)(0u - value);
}

static void hitbox(Game *g, uint32_t table) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)table);
    g->a = (uint16_t)table;
}

static void short_index(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void stop_x(Game *g) {
    set_obj16(g, OBJ_X_SPEED, 0u);
}

static void stop_y(Game *g) {
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

static bool on_floor(Game *g) {
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH) & 4u);
    return (uint8_t)g->a != 0u;
}

static void turn_around(Game *g) {
    set_a8(g, obj8(g, OBJ_ATTR) ^ MIRROR);
    set_obj8(g, OBJ_ATTR, (uint8_t)g->a);
}

static void face_hit_side(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & ~MIRROR) | ram8(g, WRAM_HIT_SIDE)));
}

static void use_palette(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | obj8(g, PALETTE)));
}

static void freeze_colour(Game *g) {
    set_a8(g, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | 0x0Cu));
    set_obj8(g, OBJ_ATTR, (uint8_t)g->a);
}

static void claim(Game *g, uint16_t slot, uint8_t type) {
    add_ram8(g, slot + OBJ_ACTIVE, 1);
    set_ram8(g, slot + OBJ_TYPE, type);
}

static void copy_place(Game *g, uint16_t slot) {
    set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
}

ROUTINE(update_overdrive_ostrich) {
    g->x = obj8(g, OBJ_PARAM) & 0x7Fu;
    set_a8(g, (uint8_t)g->x);
    switch (g->x) {
    case 0u: ostrich_boss(g); break;
    case 2u: ostrich_far_leaper(g); break;
    case 4u: ostrich_far_runner(g); break;
    default: break;
    }
}

ROUTINE(ostrich_boss) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: ostrich_enter(g); break;
    case 2u: ostrich_fight(g); break;
    case 4u: ostrich_dying(g); break;
    case 6u: ostrich_draw_only(g); break;
    default: break;
    }
}

ROUTINE(ostrich_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: ostrich_wait_for_player(g); break;
    case 2u: ostrich_load(g); break;
    case 4u: ostrich_start(g); break;
    case 6u: ostrich_run_in(g); break;
    default: break;
    }
}

ROUTINE(ostrich_wait_for_player) {
    set_a8(g, ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u);
    if ((uint8_t)g->a == 0u) {
        return;
    }
    set_a8(g, ram8(g, WRAM_STAGE));
    if (ram8(g, WRAM_STAGE) != 7u) {
        set_a8(g, ram8(g, WRAM_PLAYER_SUB_STATE));
        if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0u) {
            return;
        }
    }
    player_enter_door(g);
    check_stage_12(g);
    if (!g->z) {
        set_a8(g, 0u);
        set_ram8(g, WRAM_SECTION_DATA, 0u);
        start_load_section_sprites_long(g);
    }
    set_a8(g, 2u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

static void defeated(Game *g) {
    check_stage_12(g);
    if (!g->z) {
        set_a8(g, 0xFFu);
        set_ram8(g, WRAM_WEAPON_ENERGY + 8u, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
    } else {
        play_boss_music(g);
        set_a8(g, 0x40u);
        set_ram8(g, WRAM_REMATCHES_WON, (uint8_t)(ram8(g, WRAM_REMATCHES_WON) | 0x40u));
    }
    remove_object(g);
}

ROUTINE(ostrich_load) {
    set_a8(g, ram8(g, LOADING_FLAG));
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    check_stage_12(g);
    if (!g->z && (ram8(g, WRAM_WEAPON_ENERGY + 8u) & 0x40u) != 0u) {
        defeated(g);
        return;
    }
    set_a8(g, ram8(g, WRAM_VRAM_QUEUE_LOAD));
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        return;
    }
    set_a8(g, ram8(g, WRAM_STAGE));
    if (ram8(g, WRAM_STAGE) != 7u) {
        g->y = 0x0182u;
        g->x = 0x0050u;
        load_palette_set_at(g);
        short_index(g);
    } else {
        set_a8(g, 3u);
        set_ram8(g, WRAM_CHECKPOINT, 3u);
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_ram8(g, WRAM_TILEMAP_DIRTY, 4u);
    set_a8(g, 0x5Eu);
    sound_upload_long(g);
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x27u);
        sound_play_song_long(g);
    }
    ostrich_start(g);
}

ROUTINE(ostrich_start) {
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, PALETTE, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, FLASH_TIMER, 0u);
    set_obj8(g, REPEATS, 0u);
    set_obj8(g, LAST_ATTACK, 0u);
    set_obj8(g, LEAPS_LEFT, 0xFFu);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, PUSH_TIME, 0u);
    set_obj8(g, WEAKNESS_MASK, 0xFFu);
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) - 0x0080u));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x0080u));
    stop_x(g);
    stop_y(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRROR));
    hitbox(g, OSTRICH_START_HITBOX);
    short_index(g);
    set_ram8(g, WRAM_BG_MODE, 2u);
    start_anim(g, 0x0Cu);
    set_obj8(g, TIMER, 0x14u);
    ostrich_run_in(g);
}

ROUTINE(ostrich_run_in) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: ostrich_spawn_far_runner(g); break;
    case 0x2u: ostrich_wait_far_runner(g); break;
    case 0x4u: ostrich_enter_land(g); break;
    case 0x6u: ostrich_enter_skid(g); break;
    case 0x8u: ostrich_enter_turn(g); break;
    case 0xAu: ostrich_enter_pose(g); break;
    case 0xCu: ostrich_enter_wait(g); break;
    case 0xEu: ostrich_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
}

static uint16_t send_runner(Game *g) {
    find_enemy_slot(g);
    uint16_t runner = g->x;
    claim(g, runner, OSTRICH_TYPE);
    set_ram8(g, runner + OBJ_PARAM, 4u);
    set_ram8(g, runner + OBJ_ATTR, obj8(g, OBJ_ATTR));
    return runner;
}

ROUTINE(ostrich_spawn_far_runner) {
    uint16_t runner = send_runner(g);
    copy_place(g, runner);
    set_ram8(g, runner + PALETTE, 1u);
    set_ram8(g, ARRIVED, 0u);
    next_step(g, 2u);
    ostrich_wait_far_runner(g);
}

static void land_facing_leaper(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & ~MIRROR) | (ram8(g, LEAPER_ATTR) & MIRROR)));
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
}

ROUTINE(ostrich_wait_far_runner) {
    set_a8(g, ram8(g, ARRIVED));
    if (ram8(g, ARRIVED) == 0u) {
        return;
    }
    next_step(g, 4u);
    start_anim(g, 0x11u);
    set_obj16(g, OBJ_X, ram16(g, LEAPER_X));
    set_obj16(g, OBJ_Y, ram16(g, LEAPER_Y));
    set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
    stop_x(g);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    land_facing_leaper(g);
}

ROUTINE(ostrich_enter_land) {
    move_fall(g);
    collide_terrain(g);
    if (on_floor(g)) {
        next_step(g, 6u);
        start_anim(g, 0x12u);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_enter_skid) {
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        ostrich_spawn_skid_dust(g);
    }
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        next_step(g, 8u);
        start_anim(g, 0x0Du);
        sound(g, 0x71u);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_enter_turn) {
    if (animation_ended(g)) {
        next_step(g, 0x0Au);
        turn_around(g);
        start_anim(g, 5u);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_enter_pose) {
    ostrich_step_sound(g);
    if (animation_ended(g)) {
        next_step(g, 0x0Cu);
        set_obj8(g, TIMER, 0x3Cu);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_enter_wait) {
    if (ran_out(g, TIMER)) {
        set_obj8(g, TIMER, 2u);
        next_step(g, 0x0Eu);
    }
    step_anim(g);
}

ROUTINE(ostrich_fill_health) {
    if (!ran_out(g, TIMER)) {
        return;
    }
    set_obj8(g, TIMER, 2u);
    uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
    set_a8(g, health);
    if (health != 0x20u) {
        set_obj8(g, OBJ_HEALTH, (uint8_t)((health + 1u) | 0x80u));
        sound(g, 0x15u);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    uint16_t left = 0u;
    uint16_t right = 0x0F00u;
    uint16_t height = 0x0718u;
    if ((ram16(g, WRAM_STAGE) & 0x00FFu) != 0x0Cu) {
        left = 0x1000u;
        right = 0x1E00u;
        height = 0x0318u;
    }
    set_ram16(g, 0x0000u, height);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, left);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, right);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, height);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, height);
    set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, 0x0040u);
    set_ram16(g, WRAM_CAMERA_WINDOW_RIGHT, 0x00C0u);
    g->x = left & 0xFFu;
    g->y = right & 0xFFu;
    player_leave_door(g);
    start_anim(g, 0x0Cu);
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x1Au);
        sound_play_song_long(g);
    }
}

static void note_on_screen(Game *g) {
    draw_on_screen(g);
    set_a8(g, obj8(g, OBJ_VISIBLE));
    set_ram8(g, ON_SCREEN, obj8(g, OBJ_VISIBLE));
}

static void die(Game *g) {
    face_hit_side(g);
    set_ram8(g, WRAM_BOSS_BEATEN, 1u);
    set_obj8(g, PALETTE, 0u);
    set_obj8(g, OBJ_STATE, 4u);
    start_over(g);
    start_anim(g, 0x15u);
    note_on_screen(g);
}

static bool running_into_player(Game *g) {
    if ((uint8_t)(obj8(g, OBJ_SUB_STATE) - 4u) >= 0x80u) {
        return false;
    }
    if ((uint8_t)(obj8(g, OBJ_SUB_STATE) - 8u) < 0x80u) {
        return false;
    }
    if ((uint8_t)(obj8(g, OBJ_STEP) - 6u) >= 0x80u) {
        return false;
    }
    is_facing_player(g);
    return g->c;
}

static bool is_winding_up(const Game *g) {
    uint8_t attack = obj8(g, OBJ_SUB_STATE);
    return (attack == 4u || attack == 6u) && obj8(g, OBJ_STEP) == 4u;
}

ROUTINE(ostrich_fight) {
    end_if_player_dead(g);
    bool was_winding_up = is_winding_up(g);
    use_palette(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: ostrich_choose_attack(g); break;
    case 0x2u: ostrich_frozen(g); break;
    case 0x4u: ostrich_run(g); break;
    case 0x6u: ostrich_hop_run(g); break;
    case 0x8u: ostrich_jump_slicer(g); break;
    case 0xAu: ostrich_leap(g); break;
    case 0xCu: ostrich_run_away(g); break;
    case 0xEu: ostrich_return_from_far(g); break;
    default: break;
    }
    bool wide = was_winding_up && obj8(g, OBJ_STEP) == 6u;
    g->x = wide ? obj16(g, FLASH_TIMER) : obj8(g, FLASH_TIMER);
    set_obj8(g, OBJ_WEAKNESS, (uint8_t)((g->x != 0u ? 5u : 0x0Du) & obj8(g, WEAKNESS_MASK)));
    set_a8(g, obj8(g, OBJ_WEAKNESS));
    hurt_player_on_touch(g);
    if (!g->z && running_into_player(g)) {
        set_obj8(g, PUSH_TIME, 0x20u);
        uint16_t speed = obj16(g, OBJ_X_SPEED);
        uint16_t half = (uint16_t)((speed >> 1) | (speed & 0x8000u));
        uint16_t boost = (uint16_t)(((uint16_t)(half + speed)) >> 8);
        set_obj16(g, PUSH, boost);
        if ((boost & 0x80u) != 0u) {
            add_obj8(g, PUSH_HIGH, -1);
        }
    }
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH));
    if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
        set_a8(g, 1u);
        set_obj8(g, OBJ_INVULNERABLE, 1u);
    }
    ostrich_push_player(g);
    take_shot_hits(g);
    if (!g->z) {
        sound(g, 0x21u);
        set_a8(g, obj8(g, OBJ_HEALTH) & 0x7Fu);
        if ((uint8_t)g->a == 0u) {
            die(g);
            return;
        }
        set_obj8(g, FLASH_TIMER, 0x3Cu);
        set_a8(g, obj8(g, OBJ_SUB_STATE));
        if (obj8(g, OBJ_SUB_STATE) != 2u) {
            set_a8(g, ram8(g, WRAM_HIT_SHOT_TYPE));
            if (ram8(g, WRAM_HIT_SHOT_TYPE) == 7u) {
                face_hit_side(g);
                set_obj8(g, OBJ_SUB_STATE, 2u);
                set_obj8(g, OBJ_STEP, 0u);
            }
        }
    }
    ostrich_flash(g);
    note_on_screen(g);
}

static void go_attack(Game *g, uint8_t attack) {
    set_a8(g, attack);
    set_obj8(g, OBJ_SUB_STATE, attack);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(ostrich_choose_attack) {
    set_a8(g, obj8(g, OBJ_VISIBLE));
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        go_attack(g, 0x0Cu);
        return;
    }
    for (;;) {
        random(g);
        g->x = g->a & 0x0Fu;
        if ((uint8_t)((obj8(g, OBJ_HEALTH) & 0x7Fu) - 0x0Bu) >= 0x80u) {
            if (obj8(g, LEAPS_LEFT) >= 0x80u) {
                set_obj8(g, LEAPS_LEFT, 3u);
                set_obj8(g, LAST_ATTACK, 0x0Au);
                go_attack(g, 0x0Au);
                set_obj8(g, REPEATS, 0u);
                return;
            }
            if (obj8(g, LAST_ATTACK) == 0x0Au && obj8(g, LEAPS_LEFT) != 0u) {
                set_obj8(g, LAST_ATTACK, 0x0Au);
                go_attack(g, 0x0Au);
                set_a8(g, 3u);
                set_obj8(g, REPEATS, 3u);
                add_obj8(g, LEAPS_LEFT, -1);
                return;
            }
            g->x = (uint16_t)(g->x + 0x10u);
        }
        uint8_t attack = rom8(g, OSTRICH_CHOOSE_ATTACK_DATA + g->x);
        set_a8(g, attack);
        if (attack != obj8(g, LAST_ATTACK)) {
            set_obj8(g, LAST_ATTACK, attack);
            set_obj8(g, REPEATS, 0u);
            break;
        }
        add_obj8(g, REPEATS, 1);
        uint8_t limit = ram8(g, WRAM_STAGE) == 7u ? 3u : 4u;
        if ((uint8_t)(obj8(g, REPEATS) - limit) >= 0x80u) {
            set_a8(g, obj8(g, LAST_ATTACK));
            break;
        }
    }
    uint8_t chosen = (uint8_t)g->a;
    go_attack(g, chosen);
    if (chosen == 0x0Au) {
        set_obj8(g, LEAPS_LEFT, 3u);
    }
    if (chosen == 8u) {
        g->a = ram16(g, WRAM_PLAYER_Y);
        if (negative16((uint32_t)g->a - obj16(g, OBJ_Y))) {
            set_a8(g, 0x0Au);
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        }
    }
    hitbox(g, OSTRICH_START_HITBOX);
}

ROUTINE(ostrich_run) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x00u: ostrich_run_start(g); break;
    case 0x02u: ostrich_run_turn(g); break;
    case 0x04u: ostrich_run_wind_up(g); break;
    case 0x06u: ostrich_run_step_off(g); break;
    case 0x08u: ostrich_run_steady(g); break;
    case 0x0Au: ostrich_run_speed_up(g); break;
    case 0x0Cu: ostrich_run_top_speed(g); break;
    case 0x0Eu: ostrich_run_pass_player(g); break;
    case 0x10u: ostrich_run_skid(g); break;
    case 0x12u: ostrich_run_stop(g); break;
    default: break;
    }
}

static void face_or_turn(Game *g) {
    is_facing_player(g);
    if (!g->c) {
        next_step(g, 2u);
        start_anim(g, 0x0Du);
    }
}

ROUTINE(ostrich_run_start) {
    next_step(g, 4u);
    start_anim(g, 5u);
    face_or_turn(g);
    stop_x(g);
    stop_y(g);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_a8(g, 0x2Du);
    set_obj8(g, TIMER, 0x2Du);
}

ROUTINE(ostrich_run_turn) {
    if (animation_ended(g)) {
        next_step(g, 4u);
        turn_around(g);
        start_anim(g, 5u);
    }
    step_anim_near(g);
}

static void leave_start(Game *g) {
    set_obj8(g, WEAKNESS_MASK, 0xFFu);
    ostrich_set_run_speed(g);
    next_step(g, 6u);
}

ROUTINE(ostrich_run_wind_up) {
    hitbox(g, OSTRICH_RUN_WIND_UP_HITBOX);
    set_obj8(g, WEAKNESS_MASK, 0u);
    ostrich_step_sound(g);
    if (animation_ended(g)) {
        leave_start(g);
        start_anim(g, 0u);
        sound(g, 0x71u);
    }
    step_anim_near(g);
}

static void run_on(Game *g) {
    set_a8(g, obj8(g, OBJ_SUB_STATE));
    if (obj8(g, OBJ_SUB_STATE) == 4u) {
        ostrich_run_pass_player(g);
    } else {
        ostrich_hop(g);
    }
}

ROUTINE(ostrich_run_step_off) {
    if (ran_out(g, TIMER)) {
        set_obj8(g, TIMER, 0x20u);
        set_obj8(g, OBJ_X_ACCEL, 8u);
        next_step(g, 8u);
    }
    run_on(g);
}

ROUTINE(ostrich_run_steady) {
    if (ran_out(g, TIMER)) {
        set_obj8(g, TIMER, 0x3Cu);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        next_step(g, 0x0Au);
    }
    run_on(g);
}

ROUTINE(ostrich_run_speed_up) {
    if (ran_out(g, TIMER)) {
        set_obj8(g, OBJ_X_ACCEL, 8u);
        next_step(g, 0x0Cu);
    }
    run_on(g);
}

ROUTINE(ostrich_run_top_speed) {
    g->a = obj16(g, OBJ_X_SPEED);
    bool top = mirrored(g) ? !negative16((uint32_t)g->a - 0x0500u) : negative16((uint32_t)g->a - 0xFB00u);
    if (top) {
        next_step(g, 0x0Eu);
        set_obj8(g, OBJ_X_ACCEL, 0u);
    }
    run_on(g);
}

static bool facing_left(const Game *g) {
    return (obj8(g, OBJ_ATTR) & MIRROR) != 0u;
}

static void brake(Game *g) {
    if (facing_left(g)) {
        move_brake_y_speed_x(g);
    } else {
        move_brake_both(g);
    }
}

static bool past_player(Game *g) {
    uint16_t x = obj16(g, OBJ_X);
    uint16_t player = ram16(g, WRAM_PLAYER_X);
    g->a = facing_left(g) ? (uint16_t)(x - player) : (uint16_t)(player - x);
    return !negative16((uint32_t)g->a - 0x0020u);
}

static void start_skid(Game *g) {
    next_step(g, 0x10u);
    set_obj8(g, OBJ_X_ACCEL, 0x24u);
}

static void skid_anim(Game *g) {
    start_anim(g, 0x13u);
    sound(g, 0x72u);
}

ROUTINE(ostrich_run_pass_player) {
    ostrich_spawn_run_dust(g);
    brake(g);
    collide_terrain(g);
    if (on_floor(g)) {
        stop_y(g);
    }
    if (past_player(g)) {
        hitbox(g, OSTRICH_START_HITBOX);
        start_skid(g);
        skid_anim(g);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_run_skid) {
    ostrich_spawn_run_dust(g);
    bool turned;
    if (!facing_left(g)) {
        move_brake_y_speed_x(g);
        turned = obj8(g, OBJ_X_SPEED + 1u) < 0x80u;
    } else {
        move_brake_both(g);
        turned = obj8(g, OBJ_X_SPEED + 1u) >= 0x80u;
    }
    if (turned) {
        next_step(g, 0x12u);
        start_anim(g, 0x14u);
    }
    collide_terrain(g);
    if (on_floor(g)) {
        stop_y(g);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_run_stop) {
    if (animation_ended(g)) {
        start_over(g);
        start_anim(g, 0x0Cu);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_hop_run) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x00u: ostrich_run_start(g); break;
    case 0x02u: ostrich_run_turn(g); break;
    case 0x04u: ostrich_hop_run_wind_up(g); break;
    case 0x06u: ostrich_run_step_off(g); break;
    case 0x08u: ostrich_run_steady(g); break;
    case 0x0Au: ostrich_run_speed_up(g); break;
    case 0x0Cu: ostrich_run_top_speed(g); break;
    case 0x0Eu: ostrich_hop(g); break;
    case 0x10u: ostrich_run_skid(g); break;
    case 0x12u: ostrich_run_stop(g); break;
    default: break;
    }
}

ROUTINE(ostrich_hop_run_wind_up) {
    set_obj8(g, WEAKNESS_MASK, 0u);
    ostrich_step_sound(g);
    if (animation_ended(g)) {
        leave_start(g);
        set_obj8(g, HOP_PHASE, 0u);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_hop) {
    g->x = obj8(g, HOP_PHASE);
    switch (g->x) {
    case 0u: ostrich_hop_jump(g); break;
    case 2u: ostrich_hop_rise(g); break;
    case 4u: ostrich_hop_peak(g); break;
    case 6u: ostrich_hop_land(g); break;
    default: break;
    }
}

static void hop_on(Game *g) {
    brake(g);
    collide_terrain(g);
    if (past_player(g)) {
        hitbox(g, OSTRICH_START_HITBOX);
        set_a8(g, obj8(g, OBJ_FLOOR_SNAP_OFF));
        if (obj8(g, OBJ_FLOOR_SNAP_OFF) == 0u) {
            start_skid(g);
            stop_y(g);
            skid_anim(g);
        }
    }
    step_anim_near(g);
}

ROUTINE(ostrich_hop_jump) {
    set_obj16(g, OBJ_Y_SPEED, 0x0500u);
    add_obj8(g, HOPS, 1);
    start_anim(g, (obj8(g, HOPS) & 1u) != 0u ? 3u : 1u);
    set_obj8(g, HOP_PHASE, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    ostrich_hop_rise(g);
}

ROUTINE(ostrich_hop_rise) {
    ostrich_spawn_run_dust(g);
    if (animation_ended(g)) {
        start_anim(g, (obj8(g, HOPS) & 1u) != 0u ? 4u : 2u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
        set_obj8(g, HOP_PHASE, 4u);
        hitbox(g, OSTRICH_HOP_RISE_HITBOX);
    }
    hop_on(g);
}

ROUTINE(ostrich_hop_peak) {
    g->a = obj16(g, OBJ_Y_SPEED);
    if (negative16(g->a)) {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
        set_obj8(g, HOP_PHASE, 6u);
    }
    hop_on(g);
}

ROUTINE(ostrich_hop_land) {
    if (on_floor(g)) {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        hitbox(g, OSTRICH_START_HITBOX);
        stop_y(g);
        set_obj8(g, HOP_PHASE, 0u);
        sound(g, 0x70u);
    }
    hop_on(g);
}

ROUTINE(ostrich_jump_slicer) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: ostrich_jump_slicer_start(g); break;
    case 0x2u: ostrich_jump_slicer_turn(g); break;
    case 0x4u: ostrich_jump_slicer_crouch(g); break;
    case 0x6u: ostrich_jump_slicer_rise(g); break;
    case 0x8u: ostrich_jump_slicer_throw(g); break;
    case 0xAu: ostrich_jump_slicer_fall(g); break;
    case 0xCu: ostrich_jump_slicer_land(g); break;
    default: break;
    }
}

static void prepare_jump(Game *g, uint8_t anim_number, uint16_t rise) {
    next_step(g, 4u);
    start_anim(g, anim_number);
    stop_x(g);
    set_obj16(g, OBJ_Y_SPEED, rise);
    hitbox(g, OSTRICH_START_HITBOX);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    face_or_turn(g);
}

ROUTINE(ostrich_jump_slicer_start) {
    prepare_jump(g, 7u, 0x0500u);
}

static void turn_then(Game *g, uint8_t anim_number) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        next_step(g, 4u);
        start_anim(g, anim_number);
        turn_around(g);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_jump_slicer_turn) {
    turn_then(g, 7u);
}

static void advance_on_end(Game *g, uint8_t step, uint8_t anim_number) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        next_step(g, step);
        start_anim(g, anim_number);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_jump_slicer_crouch) {
    advance_on_end(g, 6u, 8u);
}

ROUTINE(ostrich_jump_slicer_rise) {
    move_fall(g);
    g->a = obj16(g, OBJ_Y_SPEED);
    if (negative16((uint32_t)g->a - 0x0300u)) {
        next_step(g, 8u);
        start_anim(g, 9u);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_jump_slicer_throw) {
    move_fall(g);
    if (animation_cue(g)) {
        ostrich_throw_homing_slicer(g);
        sound(g, 0x3Bu);
    }
    advance_on_end(g, 0x0Au, 0x0Au);
}

static void land_after(Game *g, uint8_t anim_number) {
    move_fall(g);
    collide_terrain(g);
    if (on_floor(g)) {
        next_step(g, 0x0Cu);
        start_anim(g, anim_number);
        sound(g, 0x71u);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_jump_slicer_fall) {
    land_after(g, 0x0Bu);
}

static void finish_landing(Game *g) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        start_over(g);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_jump_slicer_land) {
    ostrich_spawn_land_dust(g);
    finish_landing(g);
}

ROUTINE(ostrich_leap) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: ostrich_leap_start(g); break;
    case 0x2u: ostrich_leap_turn(g); break;
    case 0x4u: ostrich_leap_aim(g); break;
    case 0x6u: ostrich_leap_rise(g); break;
    case 0x8u: ostrich_leap_throw(g); break;
    case 0xAu: ostrich_leap_fall(g); break;
    case 0xCu: ostrich_leap_land(g); break;
    default: break;
    }
}

ROUTINE(ostrich_leap_start) {
    prepare_jump(g, 0x0Eu, 0x070Du);
}

ROUTINE(ostrich_leap_turn) {
    turn_then(g, 0x0Eu);
}

ROUTINE(ostrich_leap_aim) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        next_step(g, 6u);
        start_anim(g, 0x0Fu);
        set_obj8(g, TIMER, 0u);
        uint16_t distance = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
        if (negative16(distance)) {
            add_obj8(g, TIMER, -1);
            distance = negate16(distance);
        }
        reg_write16(g, DIVIDEND, (uint16_t)((distance << 8) | (distance >> 8)));
        reg_write8(g, DIVISOR, 0x30u);
        uint16_t speed = reg_read16(g, QUOTIENT);
        if (negative16(obj16(g, PALETTE))) {
            speed = negate16(speed);
        }
        set_obj16(g, OBJ_X_SPEED, speed);
        g->a = speed;
    }
    step_anim_near(g);
}

ROUTINE(ostrich_leap_rise) {
    move_fall(g);
    g->a = obj16(g, OBJ_Y_SPEED);
    if (negative16(g->a)) {
        set_obj8(g, FLASH_TIMER, 0u);
        next_step(g, 8u);
        start_anim(g, 0x10u);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_leap_throw) {
    if (animation_cue(g)) {
        ostrich_throw_slicer_fan(g);
        sound(g, 0x3Cu);
    }
    advance_on_end(g, 0x0Au, 0x11u);
}

ROUTINE(ostrich_leap_fall) {
    land_after(g, 0x12u);
}

ROUTINE(ostrich_leap_land) {
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        ostrich_spawn_skid_dust(g);
    }
    finish_landing(g);
}

static void make_dust(Game *g) {
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    uint16_t dust = g->x;
    claim(g, dust, DUST_TYPE);
    set_ram8(g, dust + OBJ_PARAM, ram8(g, 0x0000u));
    set_ram8(g, dust + OBJ_SUB_STATE, 0u);
    set_ram8(g, dust + OBJ_ATTR, ram8(g, 0x0006u));
    if ((ram16(g, dust + OBJ_GROUP) & GROUP_MIRROR) != 0u) {
        set_ram16(g, 0x0002u, negate16(ram16(g, 0x0002u)));
    }
    set_ram16(g, dust + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + ram16(g, 0x0002u)));
    g->a = (uint16_t)(obj16(g, OBJ_Y) + ram16(g, 0x0004u));
    set_ram16(g, dust + OBJ_Y, g->a);
}

ROUTINE(ostrich_frozen) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: ostrich_frozen_start(g); break;
    case 2u: ostrich_frozen_fall(g); break;
    case 4u: ostrich_frozen_shatter(g); break;
    default: break;
    }
}

ROUTINE(ostrich_frozen_start) {
    next_step(g, 2u);
    is_facing_player(g);
    if (!g->c) {
        turn_around(g);
    }
    set_obj16(g, OBJ_X_SPEED, mirrored(g) ? 0xFF00u : 0x0100u);
    stop_y(g);
    hitbox(g, OSTRICH_START_HITBOX);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    start_anim(g, 0x15u);
    set_ram8(g, 0x0000u, 4u);
    set_ram8(g, 0x0006u, (uint8_t)(obj8(g, OBJ_ATTR) + 2u));
    set_ram16(g, 0x0002u, 0u);
    set_ram16(g, 0x0004u, 0u);
    make_dust(g);
    set_ram16(g, (uint16_t)(g->x + 0x1Cu), g->dp);
    g->a = g->dp;
    short_index(g);
    ostrich_frozen_fall(g);
}

ROUTINE(ostrich_frozen_fall) {
    freeze_colour(g);
    move_fall(g);
    collide_terrain(g);
    if (on_floor(g)) {
        stop_y(g);
        next_step(g, 4u);
        set_a8(g, 0x41u);
        set_obj8(g, TIMER, 0x41u);
    } else {
        set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH) & 3u);
        if ((uint8_t)g->a != 0u) {
            stop_x(g);
        }
    }
    step_anim_near(g);
}

ROUTINE(ostrich_frozen_shatter) {
    freeze_colour(g);
    if (ran_out(g, TIMER)) {
        static const uint8_t pieces[5] = {0x0Eu, 0x0Eu, 0x0Fu, 0x0Fu, 0x0Fu};
        for (uint32_t i = 0u; i < 5u; i++) {
            g->y = pieces[i];
            spawn_debris_37(g);
        }
        set_obj8(g, FLASH_TIMER, 0x3Cu);
        set_a8(g, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_obj8(g, OBJ_STEP, 0u);
    }
    step_anim_near(g);
}

ROUTINE(ostrich_dying) {
    set_a8(g, obj8(g, PALETTE));
    if (obj8(g, PALETTE) < 0x80u) {
        step_anim_near(g);
        boss_explode(g);
        return;
    }
    defeated(g);
}

ROUTINE(ostrich_draw_only) {
    draw_on_screen(g);
}

ROUTINE(ostrich_run_away) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: ostrich_run_away_start(g); break;
    case 2u: ostrich_run_away_wait(g); break;
    case 4u: ostrich_return_from_far(g); break;
    default: break;
    }
}

ROUTINE(ostrich_run_away_start) {
    uint16_t runner = send_runner(g);
    set_ram8(g, runner + PALETTE, 0u);
    set_ram8(g, ARRIVED, 0u);
    copy_place(g, runner);
    short_index(g);
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0080u));
    g->a = (uint16_t)(ram16(g, WRAM_CAMERA_Y) - 0x0080u);
    set_obj16(g, OBJ_Y, g->a);
    next_step(g, 2u);
    ostrich_run_away_wait(g);
}

ROUTINE(ostrich_run_away_wait) {
    set_a8(g, ram8(g, ARRIVED));
    if (ram8(g, ARRIVED) != 0u) {
        next_step(g, 4u);
    }
}

ROUTINE(ostrich_return_from_far) {
    start_anim(g, 0x11u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, LEAPER_Y));
    set_obj16(g, OBJ_Y_SPEED, 0xFB00u);
    stop_x(g);
    land_facing_leaper(g);
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    set_obj8(g, OBJ_STEP, 0x0Au);
    is_facing_player(g);
    if (!g->c) {
        turn_around(g);
    }
}

ROUTINE(ostrich_far_runner) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: ostrich_far_runner_start(g); break;
    case 2u: ostrich_far_runner_wait(g); break;
    case 4u: ostrich_far_runner_run(g); break;
    case 6u: ostrich_far_runner_end(g); break;
    default: break;
    }
}

static uint8_t far_look(const Game *g) {
    return (uint8_t)(((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + RUNNER_SET)) & 0xCFu);
}

static void far_body(Game *g, uint8_t group) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_GROUP, group);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
}

ROUTINE(ostrich_far_runner_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + RUNNER_SET));
    set_obj8(g, OBJ_ATTR, (uint8_t)(far_look(g) + 4u));
    far_body(g, 0x4Fu);
    set_obj16(g, OBJ_X_SPEED, 0xF800u);
    stop_y(g);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)OSTRICH_FAR_RUNNER_START_TILE_SET);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRROR));
    if (!negative16((uint32_t)ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X))) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | MIRROR));
        set_obj16(g, OBJ_X_SPEED, negate16(obj16(g, OBJ_X_SPEED)));
    }
    uint32_t height = (uint32_t)ram16(g, WRAM_CAMERA_Y) + 0x0086u;
    set_obj16(g, OBJ_Y, (uint16_t)height);
    g->c = height > 0xFFFFu;
    set_obj8(g, OBJ_SPRITE_SET, 0x4Bu);
    start_anim(g, 4u);
    set_obj8(g, TIMER, 1u);
    set_a8(g, obj8(g, PALETTE));
    if (obj8(g, PALETTE) == 0u) {
        set_a8(g, 0x78u);
        set_obj8(g, TIMER, 0x78u);
    }
    ostrich_far_runner_wait(g);
}

ROUTINE(ostrich_far_runner_wait) {
    if (!ran_out(g, TIMER)) {
        return;
    }
    uint16_t start = ram16(g, WRAM_CAMERA_X);
    if (!mirrored(g)) {
        start = (uint16_t)(start + 0x0400u + (g->c ? 1u : 0u));
    }
    set_ram16(g, FAR_X, start);
    g->a = ram16(g, WRAM_CAMERA_X);
    set_ram16(g, FAR_CAMERA, g->a);
    set_a8(g, 0u);
    set_ram8(g, FAR_FRACTION, 0u);
    set_obj8(g, OBJ_STATE, 4u);
}

static uint16_t follow_camera(Game *g) {
    uint16_t camera = ram16(g, WRAM_CAMERA_X);
    set_ram16(g, FAR_X, (uint16_t)(ram16(g, FAR_CAMERA) - camera + ram16(g, FAR_X)));
    return (uint16_t)(ram16(g, FAR_X) - camera);
}

static void place_far(Game *g, uint16_t offset) {
    set_obj16(g, OBJ_X, (uint16_t)(offset + ram16(g, WRAM_CAMERA_X)));
    g->a = ram16(g, WRAM_CAMERA_X);
    set_ram16(g, FAR_CAMERA, g->a);
}

static void become_leaper(Game *g) {
    find_enemy_slot(g);
    uint16_t leaper = g->x;
    claim(g, leaper, OSTRICH_TYPE);
    set_ram8(g, leaper + OBJ_PARAM, 2u);
    set_ram8(g, leaper + OBJ_ATTR, obj8(g, OBJ_ATTR));
    copy_place(g, leaper);
    set_ram16(g, leaper + OBJ_X_SPEED, obj16(g, OBJ_X_SPEED));
    short_index(g);
    set_obj8(g, TIMER, 3u);
    set_obj8(g, OBJ_STATE, 6u);
}

ROUTINE(ostrich_far_runner_run) {
    uint32_t sum = (uint32_t)ram16(g, FAR_FRACTION) + obj16(g, OBJ_X_SPEED) + (g->c ? 1u : 0u);
    set_ram16(g, FAR_FRACTION, (uint16_t)sum);
    uint8_t extension = obj8(g, OBJ_X_SPEED + 1u) >= 0x80u ? 0xFFu : 0u;
    set_ram8(g, FAR_X_HIGH, (uint8_t)(extension + ram8(g, FAR_X_HIGH) + (sum >> 16)));
    uint16_t distance = follow_camera(g);
    uint16_t mixed = (uint16_t)(distance | (distance >> 1));
    set_ram16(g, 0x0000u, mixed);
    set_ram16(g, 0x0002u, (uint16_t)(distance >> 2));
    place_far(g, (uint16_t)((mixed & 0xC000u) | (distance >> 2)));
    ostrich_spawn_far_dust(g);
    move_object(g);
    set_a8(g, obj8(g, PALETTE));
    bool turn;
    if (obj8(g, PALETTE) != 0u) {
        g->a = (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x00B8u);
        turn = negative16((uint32_t)g->a - obj16(g, OBJ_X));
    } else {
        is_facing_player(g);
        turn = !g->c;
    }
    if (turn) {
        become_leaper(g);
    }
    step_anim_near(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(ostrich_far_runner_end) {
    if (ran_out(g, TIMER)) {
        remove_object(g);
        return;
    }
    draw_on_screen(g);
}

ROUTINE(ostrich_far_leaper) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: ostrich_far_leaper_start(g); break;
    case 2u: ostrich_far_leaper_crouch(g); break;
    case 4u: ostrich_far_leaper_leap(g); break;
    case 6u: ostrich_far_leaper_end(g); break;
    default: break;
    }
}

ROUTINE(ostrich_far_leaper_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, FLASH_TIMER, 0u);
    set_obj8(g, HOP_PHASE, 0u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + LEAPER_SET));
    set_obj8(g, OBJ_ATTR, (uint8_t)(far_look(g) | 1u));
    far_body(g, 0x4Eu);
    set_obj8(g, OBJ_Y_ACCEL, 0x10u);
    stop_x(g);
    set_obj16(g, OBJ_Y_SPEED, 0x0600u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)OSTRICH_FAR_LEAPER_START_TILE_SET);
    set_obj16(g, PALETTE, 0x2A00u);
    set_obj8(g, OBJ_SPRITE_SET, 0x4Au);
    set_obj8(g, LEAPS_LEFT, 0u);
    start_anim(g, 0u);
    add_obj8(g, OBJ_VISIBLE, 1);
    set_a8(g, 2u);
    set_obj8(g, HOPS, 2u);
}

ROUTINE(ostrich_far_leaper_crouch) {
    if (animation_ended(g)) {
        set_obj8(g, OBJ_STATE, 4u);
        start_anim(g, 1u);
        sound(g, 0x73u);
    }
    place_far(g, (uint16_t)(follow_camera(g) >> 2));
    step_anim_near(g);
    ostrich_draw_scaled(g);
    add_obj8(g, HOPS, -1);
    if (obj8(g, HOPS) >= 0x80u) {
        set_obj8(g, HOPS, 0u);
        draw_on_screen(g);
    }
}

ROUTINE(ostrich_far_leaper_leap) {
    uint16_t scale = (uint16_t)(obj16(g, PALETTE) - 0x0180u);
    if (negative16((uint32_t)scale - 0x1000u)) {
        scale = 0x1000u;
    }
    set_obj16(g, PALETTE, scale);
    set_a8(g, obj8(g, OBJ_VISIBLE));
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_ram16(g, LEAPER_X, obj16(g, OBJ_X));
        set_ram16(g, LEAPER_Y, obj16(g, OBJ_Y));
        g->a = obj16(g, OBJ_ATTR);
        set_ram16(g, LEAPER_ATTR, g->a);
        set_a8(g, 0x1Eu);
        set_obj8(g, HOPS, 0x1Eu);
        set_obj8(g, OBJ_STATE, 6u);
        return;
    }
    place_far(g, (uint16_t)(follow_camera(g) >> 2));
    move_fall(g);
    step_anim_near(g);
    ostrich_draw_scaled(g);
    draw_on_screen(g);
}

ROUTINE(ostrich_far_leaper_end) {
    if (ran_out(g, HOPS)) {
        set_a8(g, 1u);
        set_ram8(g, ARRIVED, 1u);
        remove_object(g);
    }
}

ROUTINE(ostrich_draw_scaled) {
    static const uint8_t setup[15] = {0x00u, 0x00u, 0x00u, 0x14u, 0x00u, 0x00u, 0x24u, 0x00u, 0x00u, 0x28u, 0x00u, 0x00u, 0x48u, 0x00u, 0x00u};
    load_frame_tiles_cx4(g);
    for (uint32_t i = 0u; i < 15u; i++) {
        reg_write8(g, 0x7F80u + i, setup[i]);
    }
    reg_write8(g, 0x7F8Fu, obj8(g, PALETTE));
    reg_write8(g, 0x7F92u, obj8(g, PALETTE));
    reg_write8(g, 0x7F90u, obj8(g, TIMER));
    reg_write8(g, 0x7F93u, obj8(g, TIMER));
    reg_write8(g, 0x7F91u, 0u);
    reg_write8(g, 0x7F94u, 0u);
    reg_write8(g, 0x7F95u, 0u);
    reg_write8(g, 0x7F97u, 0u);
    reg_write8(g, 0x7F96u, 0x18u);
    g->x = obj8(g, LEAPS_LEFT);
    reg_write8(g, 0x7F95u, rom8(g, OSTRICH_DRAW_SCALED_DATA + g->x));
    set_a8(g, 3u);
    g->x = 1u;
    g->y = 0u;
    cx4_load_and_run(g);
    g->c = false;
    set_a8(g, (uint8_t)(obj8(g, LEAPS_LEFT) + 8u));
    copy_cx4_picture(g);
    add_obj8(g, LEAPS_LEFT, 1);
    set_a8(g, obj8(g, LEAPS_LEFT));
    if (obj8(g, LEAPS_LEFT) == 3u) {
        set_obj8(g, LEAPS_LEFT, 0u);
        g->x = 0x18u;
        load_boss_tiles(g);
    }
}

ROUTINE(ostrich_flash) {
    set_a8(g, obj8(g, FLASH_TIMER));
    if (obj8(g, FLASH_TIMER) == 0u) {
        return;
    }
    if (obj8(g, OBJ_SUB_STATE) != 2u) {
        use_palette(g);
        if ((ram8(g, WRAM_FRAME_COUNTER) & 2u) != 0u) {
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        }
    }
    add_obj8(g, FLASH_TIMER, -1);
    if (obj8(g, FLASH_TIMER) == 0u) {
        use_palette(g);
    }
}

static void dust_at(Game *g, uint8_t kind, uint16_t across, uint16_t down) {
    set_ram8(g, 0x0000u, kind);
    set_ram16(g, 0x0002u, across);
    set_ram16(g, 0x0004u, down);
    set_a8(g, obj8(g, OBJ_ATTR));
    set_ram8(g, 0x0006u, obj8(g, OBJ_ATTR));
    ostrich_spawn_dust(g);
    short_index(g);
}

ROUTINE(ostrich_spawn_run_dust) {
    if (animation_cue(g)) {
        sound(g, 0x70u);
    }
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) & 3u);
    if ((uint8_t)g->a == 0u) {
        dust_at(g, 0u, 0x000Au, 0x0020u);
    }
}

static void scattered_dust(Game *g, uint16_t across) {
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) & 7u);
    if ((uint8_t)g->a != 0u) {
        return;
    }
    set_ram8(g, 0x0000u, 0u);
    set_ram16(g, 0x0002u, across);
    set_ram16(g, 0x0004u, 0x0020u);
    random(g);
    uint16_t spread = (uint16_t)((g->a & 0x001Fu) - 0x0010u + across);
    dust_at(g, 0u, spread, 0x0020u);
}

ROUTINE(ostrich_spawn_skid_dust) {
    scattered_dust(g, 0xFFFDu);
}

ROUTINE(ostrich_spawn_land_dust) {
    scattered_dust(g, 0x000Au);
}

ROUTINE(ostrich_spawn_far_dust) {
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) & 3u);
    if ((uint8_t)g->a == 0u) {
        dust_at(g, 2u, 0u, 0x0008u);
    }
}

static void throw_slicer(Game *g, uint8_t kind, uint16_t across, uint16_t down) {
    uint16_t slicer = g->x;
    claim(g, slicer, SLICER_TYPE);
    set_ram8(g, slicer + OBJ_PARAM, kind);
    set_ram8(g, slicer + OBJ_SUB_STATE, 0u);
    set_ram8(g, slicer + OBJ_ATTR, obj8(g, OBJ_ATTR));
    if (mirrored(g)) {
        across = negate16(across);
    }
    set_ram16(g, slicer + OBJ_X, (uint16_t)(across + obj16(g, OBJ_X)));
    g->a = (uint16_t)(obj16(g, OBJ_Y) + down);
    set_ram16(g, slicer + OBJ_Y, g->a);
}

ROUTINE(ostrich_throw_homing_slicer) {
    find_enemy_shot_slot(g);
    if (g->z) {
        throw_slicer(g, 0u, 0xFFE6u, 0xFFFBu);
    }
    short_index(g);
}

ROUTINE(ostrich_throw_slicer_fan) {
    set_ram8(g, 0x0000u, 0u);
    do {
        find_enemy_shot_slot(g);
        if (g->z) {
            throw_slicer(g, (uint8_t)(ram8(g, 0x0000u) | 2u), 0xFFFDu, 0xFFF4u);
        }
        set_a8(g, (uint8_t)(ram8(g, 0x0000u) + 0x10u));
        set_ram8(g, 0x0000u, (uint8_t)g->a);
    } while ((uint8_t)g->a != 0x50u);
    short_index(g);
}

ROUTINE(ostrich_spawn_dust) {
    make_dust(g);
    short_index(g);
}

ROUTINE(is_facing_player) {
    short_index(g);
    g->a = obj16(g, OBJ_X);
    bool left_of = negative16((uint32_t)g->a - ram16(g, WRAM_PLAYER_X));
    g->c = mirrored(g) ? left_of : !left_of;
}

ROUTINE(ostrich_set_run_speed) {
    g->x = (uint16_t)((obj8(g, OBJ_HEALTH) >> 2) << 1);
    uint16_t speed = rom16(g, OSTRICH_SET_RUN_SPEED_DATA + g->x);
    if (mirrored(g)) {
        speed = negate16(speed);
    }
    set_ram16(g, 0x0000u, speed);
    set_obj16(g, OBJ_X_SPEED, speed);
    stop_y(g);
    g->a = speed;
}

ROUTINE(ostrich_push_player) {
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    if ((uint8_t)g->a == 0u) {
        return;
    }
    set_a8(g, obj8(g, PUSH_TIME));
    if (obj8(g, PUSH_TIME) == 0u) {
        return;
    }
    add_obj8(g, PUSH_TIME, -1);
    set_ram16(g, WRAM_PLAYER_X, (uint16_t)(obj16(g, PUSH) + ram16(g, WRAM_PLAYER_X)));
    g->a = (uint16_t)(ram16(g, WRAM_PLAYER_Y) - 3u);
    set_ram16(g, WRAM_PLAYER_Y, g->a);
}

ROUTINE(spawn_debris_37) {
    g->y &= 0xFFu;
    find_effect_slot(g);
    if (g->z) {
        uint16_t debris = g->x;
        claim(g, debris, DEBRIS_TYPE);
        set_ram8(g, debris + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, debris + OBJ_SPAWN_FLAG, 0u);
        set_ram8(g, debris + OBJ_PARAM, (uint8_t)(g->y | 0x80u));
        copy_place(g, debris);
        g->a = obj16(g, OBJ_Y);
    }
    short_index(g);
}

ROUTINE(ostrich_step_sound) {
    if (animation_cue(g)) {
        sound(g, 0x7Bu);
    }
}

ROUTINE(step_anim_near) {
    step_anim(g);
}
