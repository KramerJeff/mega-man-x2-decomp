#include "helpers.h"

#define TIMER 0x33u
#define PALETTE 0x34u
#define FLASH_TIMER 0x35u
#define ROCKS 0x36u
#define HITS 0x3Au
#define GRABBED 0x3Bu
#define LAND_TIMER 0x3Cu
#define LAST_CUE 0x3Du
#define LAST_PAUSE 0x3Eu
#define LOADING_FLAG 0x0040u
#define DASHING (WRAM_BOSS_VARS + 64u)
#define FLOOR_BROKEN (WRAM_BOSS_VARS + 65u)
#define BLACK_ARMOUR (WRAM_SCENE_VARS + 4u)
#define MIRROR 0x40u
#define GROUP_MIRROR 0x4000u
#define SHOT_TYPE 0x2Eu
#define EFFECT_TYPE 0x3Fu
#define SMOKE_TYPE 0x10u
#define PLAYER_OBJECT 0x09D8u
#define SPOT_X 0x002Cu
#define SPOT_Y 0x002Eu

static void sound(Game *g, uint8_t number) {
    play_sound_here(g, number);
}

static void next_step(Game *g, uint8_t step) {
    set_a8(g, step);
    set_obj8(g, OBJ_STEP, step);
}

static void next_sub_state(Game *g, uint8_t sub_state) {
    set_a8(g, sub_state);
    set_obj8(g, OBJ_SUB_STATE, sub_state);
}

static void skip_sub_state(Game *g) {
    add_obj8(g, OBJ_SUB_STATE, 2);
}

static void start_over(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

static bool ran_out(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

static bool animation_cue(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u;
}

static bool animation_ended(Game *g) {
    return obj8(g, OBJ_FRAME_FLAGS) >= 0x80u;
}

static bool message_closed(Game *g) {
    set_a8(g, ram8(g, WRAM_MESSAGE_STATE));
    return ram8(g, WRAM_MESSAGE_STATE) < 0x80u;
}

static bool mirrored(const Game *g) {
    return (obj16(g, OBJ_GROUP) & GROUP_MIRROR) != 0u;
}

static bool before(const Game *g, uint16_t x) {
    return ((uint16_t)(obj16(g, OBJ_X) - x) & 0x8000u) != 0u;
}

static void hitbox(Game *g, uint32_t table) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)table);
}

static void short_index(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void turn_around(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) ^ MIRROR));
}

static void face_right(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | MIRROR));
}

static void face_left(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRROR));
}

static void face_player_now(Game *g) {
    is_facing_player(g);
    if (!g->c) {
        turn_around(g);
    }
}

static void set_dashing(Game *g, uint8_t dashing) {
    set_a8(g, dashing);
    set_ram8(g, DASHING, dashing);
}

static void anim_then_dash(Game *g, uint8_t number) {
    start_anim(g, number);
    zero_spawn_dash_effects(g);
    set_dashing(g, 1u);
}

static void restore_screen(Game *g) {
    set_a8(g, 0x13u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
}

static void clear_fixed_colour(Game *g) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
}

static void say(Game *g, uint8_t text) {
    set_a8(g, text);
    zero_start_text(g);
}

static bool hunter_parts_all(Game *g) {
    uint8_t all = ram8(g, WRAM_HUNTER_STATE) & ram8(g, WRAM_HUNTER_STATE + 1u) & ram8(g, WRAM_HUNTER_STATE + 2u);
    set_a8(g, all);
    return all >= 0x80u;
}

static bool fill_one(Game *g) {
    set_obj8(g, TIMER, 2u);
    uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
    set_a8(g, health);
    if (health == 0x20u) {
        return false;
    }
    set_obj8(g, OBJ_HEALTH, (uint8_t)((health + 1u) | 0x80u));
    sound(g, 0x15u);
    return true;
}

ROUTINE(update_zero) {
    g->x = obj8(g, OBJ_PARAM) & 0x7Fu;
    set_a8(g, (uint8_t)g->x);
    if (g->x == 0u) {
        zero_boss(g);
    }
}

ROUTINE(zero_boss) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: zero_enter(g); break;
    case 2u: zero_fight(g); break;
    case 4u: zero_nothing(g); break;
    case 6u: zero_rescue(g); break;
    case 8u: zero_defeated(g); break;
    default: break;
    }
}

ROUTINE(zero_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: zero_wait_for_player(g); break;
    case 0x2u: zero_wait_camera(g); break;
    case 0x4u: zero_wait_loaded(g); break;
    case 0x6u: zero_start(g); break;
    case 0x8u: zero_scene(g); break;
    case 0xAu: zero_fill_health(g); break;
    default: break;
    }
}

static void place_wall_effect(Game *g, uint16_t x) {
    find_effect_slot(g);
    uint16_t effect = g->x;
    add_ram8(g, effect + OBJ_ACTIVE, 1);
    set_ram8(g, effect + OBJ_TYPE, EFFECT_TYPE);
    set_ram8(g, effect + OBJ_PARAM, 0x0Cu);
    set_ram16(g, effect + OBJ_X, x);
    set_ram16(g, effect + OBJ_Y, 0x01A0u);
    g->a = 0x01A0u;
}

ROUTINE(zero_wait_for_player) {
    g->a = ram16(g, WRAM_PLAYER_X);
    if (((uint16_t)(g->a - 0x0E40u) & 0x8000u) != 0u) {
        return;
    }
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0E00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x0E00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0110u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0110u);
    place_wall_effect(g, 0x0E00u);
    place_wall_effect(g, 0x0EF0u);
    short_index(g);
    next_sub_state(g, 2u);
}

ROUTINE(zero_wait_camera) {
    set_a8(g, ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u);
    if ((uint8_t)g->a == 0u) {
        return;
    }
    set_a8(g, ram8(g, WRAM_PLAYER_SCENE_FLAGS));
    g->a = ram16(g, WRAM_CAMERA_X);
    if (g->a != 0x0E00u) {
        return;
    }
    player_enter_door(g);
    force_scene_walk_unless_busy(g);
    set_a8(g, 4u);
    set_ram8(g, WRAM_SECTION_DATA, 4u);
    start_load_section_sprites_long(g);
    next_sub_state(g, 4u);
}

ROUTINE(zero_wait_loaded) {
    set_a8(g, ram8(g, LOADING_FLAG));
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    set_a8(g, ram8(g, WRAM_VRAM_QUEUE_LOAD));
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_ram8(g, WRAM_TILEMAP_DIRTY, 4u);
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    zero_start(g);
}

ROUTINE(zero_start) {
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 8u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, PALETTE, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, FLASH_TIMER, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_ram8(g, BLACK_ARMOUR, 0u);
    set_obj8(g, LAST_CUE, 0u);
    set_obj8(g, LAST_PAUSE, 0u);
    set_obj8(g, GRABBED, 0u);
    set_ram8(g, DASHING, 0u);
    set_ram8(g, FLOOR_BROKEN, 0u);
    set_obj16(g, OBJ_X, 0x0EB0u);
    set_obj16(g, OBJ_Y, 0x00E0u);
    hitbox(g, ZERO_START_HITBOX);
    face_left(g);
    start_anim(g, 0u);
    set_obj8(g, TIMER, 0x14u);
    zero_scene(g);
}

ROUTINE(zero_scene) {
    set_a8(g, 0x7Fu);
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: zero_scene_spawn_sigma(g); break;
    case 0x2u: zero_scene_wait_sigma(g); break;
    case 0x4u: zero_beam_in(g); break;
    case 0x6u: zero_beam_in_again(g); break;
    case 0x8u: zero_scene_talk(g); break;
    case 0xAu: zero_scene_wait_text(g); break;
    case 0xCu: zero_scene_restore_screen(g); break;
    case 0xEu: zero_scene_end(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(zero_scene_spawn_sigma) {
    set_ram8(g, 0x0000u, 8u);
    zero_spawn_shot(g);
    short_index(g);
    next_step(g, 2u);
    set_obj8(g, TIMER, 0xC8u);
}

ROUTINE(zero_scene_wait_sigma) {
    if (!ran_out(g, TIMER)) {
        return;
    }
    set_obj8(g, OBJ_STEP, 4u);
    set_obj8(g, TIMER, 7u);
    set_obj16(g, OBJ_Y_SPEED, 0xFA00u);
    set_obj16(g, OBJ_X_SPEED, 0xFA00u);
    if (hunter_parts_all(g)) {
        add_ram8(g, BLACK_ARMOUR, 1);
        set_a8(g, (uint8_t)(obj8(g, OBJ_ATTR) + 2u));
        set_obj8(g, OBJ_ATTR, (uint8_t)g->a);
    }
}

ROUTINE(zero_beam_in) {
    move_object_y(g);
    g->a = obj16(g, OBJ_Y);
    if (((uint16_t)(g->a - 0x0150u) & 0x8000u) == 0u) {
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
            add_obj8(g, TIMER, -1);
            if (obj8(g, TIMER) >= 0x80u) {
                next_step(g, 8u);
                return;
            }
            next_step(g, 6u);
            set_obj8(g, LAND_TIMER, 0x14u);
        }
    }
    zero_step_anim(g);
}

ROUTINE(zero_beam_in_again) {
    if (!ran_out(g, LAND_TIMER)) {
        set_obj16(g, OBJ_Y, 0x00E0u);
        uint16_t speed = (uint16_t)(obj16(g, OBJ_X_SPEED) - 0x0180u);
        set_obj16(g, OBJ_X_SPEED, speed);
        set_obj16(g, OBJ_Y_SPEED, speed);
        next_step(g, 4u);
    }
    zero_step_anim(g);
}

ROUTINE(zero_scene_talk) {
    say(g, 0x31u);
    if (hunter_parts_all(g)) {
        restore_screen(g);
        set_a8(g, 6u);
        set_obj8(g, OBJ_STATE, 6u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    next_step(g, 0x0Au);
}

ROUTINE(zero_scene_wait_text) {
    if (message_closed(g)) {
        next_step(g, 0x0Cu);
        set_obj8(g, TIMER, 0x64u);
    }
    zero_step_anim(g);
}

ROUTINE(zero_scene_restore_screen) {
    if (ran_out(g, TIMER)) {
        clear_fixed_colour(g);
        restore_screen(g);
        next_step(g, 0x0Eu);
    }
    zero_step_anim(g);
}

ROUTINE(zero_scene_end) {
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, TIMER, 0x3Cu);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    g->y = 0x013Cu;
    g->x = 0x0040u;
    load_palette_set_at(g);
    short_index(g);
    set_a8(g, 0x63u);
    sound_upload_long(g);
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x21u);
        sound_play_song_long(g);
        set_ram8(g, WRAM_PAUSE_OFF, 0u);
    }
}

ROUTINE(zero_fill_health) {
    if (ran_out(g, TIMER) && !fill_one(g)) {
        set_obj8(g, OBJ_STATE, 2u);
        start_over(g);
        player_leave_door(g);
        start_anim(g, 9u);
    }
    draw_on_screen(g);
}

static void die(Game *g) {
    face_left(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | ram8(g, WRAM_HIT_SIDE)));
    set_a8(g, 1u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_ram8(g, WRAM_BOSS_BEATEN, 1u);
    player_release_grab(g);
    set_dashing(g, 0u);
    set_obj8(g, OBJ_STATE, 8u);
    start_over(g);
    start_anim(g, 0x0Cu);
    draw_on_screen(g);
}

ROUTINE(zero_fight) {
    end_if_player_dead(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, PALETTE)));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: zero_choose(g); break;
    case 0x2u: zero_shoot(g); break;
    case 0x4u: zero_triple_shoot(g); break;
    case 0x6u: zero_dash_grab(g); break;
    case 0x8u: zero_dash_punch(g); break;
    case 0xAu: zero_flinch(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH));
    if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
        set_a8(g, 1u);
        set_obj8(g, OBJ_INVULNERABLE, 1u);
    }
    if (obj8(g, OBJ_SUB_STATE) == 0x0Au) {
        set_a8(g, 0u);
    } else {
        g->x = obj8(g, FLASH_TIMER);
        set_a8(g, g->x != 0u ? 5u : 0x1Au);
    }
    set_obj8(g, OBJ_WEAKNESS, (uint8_t)g->a);
    set_obj8(g, HITS, 0u);
    take_shot_hits(g);
    if (g->v) {
        set_a8(g, obj8(g, GRABBED));
        if (obj8(g, GRABBED) != 0u) {
            player_release_grab(g);
        }
        face_left(g);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | ram8(g, WRAM_HIT_SIDE)));
        set_dashing(g, 0u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_obj8(g, OBJ_STEP, 0u);
    } else if (!g->z) {
        add_obj8(g, HITS, 1);
        set_a8(g, obj8(g, OBJ_HEALTH) & 0x7Fu);
        if ((uint8_t)((uint8_t)g->a - 2u) >= 0x80u) {
            die(g);
            return;
        }
        set_obj8(g, FLASH_TIMER, 0x3Cu);
    }
    zero_flash(g);
    draw_on_screen(g);
}

ROUTINE(zero_choose) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: zero_choose_start(g); break;
    case 2u: zero_choose_attack(g); break;
    default: break;
    }
}

ROUTINE(zero_choose_start) {
    next_step(g, 2u);
    start_anim(g, 9u);
    set_dashing(g, 0u);
    set_obj8(g, TIMER, 8u);
    zero_choose_attack(g);
}

static void attack(Game *g, uint8_t sub_state) {
    next_sub_state(g, sub_state);
    hitbox(g, ZERO_START_HITBOX);
    face_player_now(g);
}

static void pick_attack(Game *g) {
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) & 0x1Fu);
    if ((uint8_t)g->a == 0u && ram8(g, WRAM_PLAYER_SHOT_COUNT) != 0u && (ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, OBJ_STEP, 0u);
        attack(g, 0x0Au);
        return;
    }
    if (!ran_out(g, TIMER)) {
        return;
    }
    set_obj8(g, OBJ_STEP, 0u);
    g->a = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y));
    if (((uint16_t)(g->a - 0x0028u) & 0x8000u) == 0u) {
        zero_player_x_distance(g);
        if ((uint8_t)g->a < 0x20u) {
            next_step(g, 6u);
            start_anim(g, 8u);
        }
        attack(g, 8u);
        return;
    }
    zero_player_x_distance(g);
    uint8_t distance = (uint8_t)g->a;
    attack(g, distance >= 0x60u ? 4u : distance >= 0x30u ? 2u : 6u);
}

ROUTINE(zero_choose_attack) {
    pick_attack(g);
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    if ((uint8_t)g->a == 0u) {
        start_over(g);
    }
    zero_step_anim(g);
}

ROUTINE(zero_shoot) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: zero_shoot_start(g); break;
    case 2u: zero_shoot_fire(g); break;
    case 4u: zero_shoot_end(g); break;
    default: break;
    }
}

ROUTINE(zero_shoot_start) {
    next_step(g, 2u);
    start_anim(g, 2u);
    face_player_now(g);
    zero_shoot_fire(g);
}

ROUTINE(zero_shoot_fire) {
    if (animation_cue(g)) {
        set_ram8(g, 0x0000u, 0u);
        set_ram16(g, 0x0002u, 0xFFE5u);
        set_ram16(g, 0x0004u, 0xFFFEu);
        set_ram8(g, 0x0006u, obj8(g, OBJ_ATTR));
        zero_spawn_shot(g);
        short_index(g);
        next_step(g, 4u);
    }
    zero_step_anim(g);
}

ROUTINE(zero_shoot_end) {
    if (animation_ended(g)) {
        start_over(g);
    }
    zero_step_anim(g);
}

ROUTINE(zero_triple_shoot) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: zero_triple_shoot_start(g); break;
    case 2u: zero_triple_shoot_first(g); break;
    case 4u: zero_triple_shoot_second(g); break;
    case 6u: zero_triple_shoot_third(g); break;
    case 8u: zero_triple_shoot_end(g); break;
    default: break;
    }
}

ROUTINE(zero_triple_shoot_start) {
    next_step(g, 2u);
    start_anim(g, 3u);
    face_player_now(g);
    zero_triple_shoot_first(g);
}

ROUTINE(zero_triple_shoot_first) {
    if (animation_cue(g)) {
        zero_fire_first(g);
        next_step(g, 4u);
    }
    zero_step_anim(g);
}

ROUTINE(zero_triple_shoot_second) {
    if (animation_cue(g)) {
        zero_fire_second(g);
        next_step(g, 6u);
    }
    zero_step_anim(g);
}

ROUTINE(zero_triple_shoot_third) {
    if (animation_cue(g)) {
        zero_fire_third(g);
        next_step(g, 8u);
    }
    zero_step_anim(g);
}

ROUTINE(zero_triple_shoot_end) {
    if (animation_ended(g)) {
        start_over(g);
    }
    zero_step_anim(g);
}

ROUTINE(zero_dash_grab) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: zero_dash_start(g); break;
    case 2u: zero_dash_wind_up(g); break;
    case 4u: zero_dash_grab_run(g); break;
    default: break;
    }
}

ROUTINE(zero_dash_start) {
    next_step(g, 2u);
    start_anim(g, 4u);
    set_dashing(g, 1u);
    face_player_now(g);
    set_obj16(g, OBJ_X_SPEED, mirrored(g) ? 0x0380u : 0xFC80u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0x38u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, GRABBED, 0u);
    zero_dash_wind_up(g);
}

ROUTINE(zero_dash_wind_up) {
    if (animation_cue(g)) {
        zero_spawn_dash_effects(g);
    } else if (animation_ended(g)) {
        hitbox(g, ZERO_DASH_WIND_UP_HITBOX);
        next_step(g, 4u);
        start_anim(g, 5u);
    }
    zero_step_anim(g);
}

static void brake_dash(Game *g) {
    if ((obj8(g, OBJ_ATTR) & MIRROR) != 0u) {
        move_brake_y_speed_x(g);
    } else {
        move_brake_both(g);
    }
}

ROUTINE(zero_dash_grab_run) {
    set_a8(g, ram8(g, WRAM_PLAYER_HURT_OFF));
    if (ram8(g, WRAM_PLAYER_HURT_OFF) == 0u) {
        hitbox(g, ZERO_DASH_GRAB_RUN_HITBOX);
        g->x = PLAYER_OBJECT;
        g->y &= 0xFFu;
        check_overlap(g);
        short_index(g);
        if (g->c) {
            player_freeze_hurt(g);
            set_a8(g, 1u);
            set_obj8(g, GRABBED, 1u);
        }
    }
    hitbox(g, ZERO_DASH_WIND_UP_HITBOX);
    g->x = (uint8_t)ZERO_DASH_WIND_UP_HITBOX;
    brake_dash(g);
    zero_hold_player(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Bu) != 0u) {
        set_dashing(g, 0u);
        set_a8(g, obj8(g, GRABBED));
        if (obj8(g, GRABBED) != 0u) {
            set_obj8(g, GRABBED, 0u);
            player_release_grab(g);
            set_a8(g, 5u);
            set_ram8(g, WRAM_PLAYER_DAMAGE, 5u);
            damage_player_knockback(g);
            sound(g, 0x0Du);
        }
        start_over(g);
    }
    zero_step_anim(g);
}

ROUTINE(zero_dash_punch) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: zero_dash_start(g); break;
    case 0x2u: zero_dash_wind_up(g); break;
    case 0x4u: zero_dash_punch_run(g); break;
    case 0x6u: zero_punch_floor(g); break;
    case 0x8u: zero_punch_throw_rocks(g); break;
    case 0xAu: zero_punch_end(g); break;
    default: break;
    }
}

ROUTINE(zero_dash_punch_run) {
    zero_player_x_distance(g);
    bool stop = (uint8_t)g->a < 0x20u;
    if (!stop) {
        brake_dash(g);
        collide_terrain(g);
        stop = (obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Bu) != 0u;
    }
    if (stop) {
        set_dashing(g, 0u);
        next_step(g, 6u);
        start_anim(g, 8u);
    }
    zero_step_anim(g);
}

static void shake(Game *g, uint8_t strength) {
    set_a8(g, 0x3Cu);
    g->x = strength;
    g->y = 1u;
    start_shake_y_with(g);
}

static void break_blocks(Game *g, uint8_t number) {
    set_a8(g, number);
    change_blocks(g);
}

static void burst_floor(Game *g) {
    set_ram8(g, 0x0000u, 6u);
    zero_spawn_effect(g);
    short_index(g);
}

ROUTINE(zero_punch_floor) {
    if (animation_cue(g)) {
        set_obj8(g, TIMER, 1u);
        set_obj8(g, ROCKS, 0u);
        shake(g, 2u);
        set_obj8(g, OBJ_STEP, 8u);
        sound(g, 0x22u);
        set_a8(g, ram8(g, FLOOR_BROKEN));
        if (ram8(g, FLOOR_BROKEN) == 0u) {
            set_a8(g, 1u);
            set_ram8(g, FLOOR_BROKEN, 1u);
            break_blocks(g, 8u);
            break_blocks(g, 9u);
            shake(g, 4u);
            burst_floor(g);
        }
    }
    zero_step_anim(g);
}

ROUTINE(zero_punch_throw_rocks) {
    if (ran_out(g, TIMER)) {
        add_obj8(g, ROCKS, 1);
        set_a8(g, obj8(g, ROCKS));
        if (obj8(g, ROCKS) == 4u) {
            next_step(g, 0x0Au);
            set_obj8(g, TIMER, 0x1Eu);
        } else {
            set_obj8(g, TIMER, 4u);
            set_ram8(g, 0x0000u, 6u);
            set_ram16(g, 0x0002u, (uint16_t)(obj8(g, ROCKS) << 4));
            set_ram16(g, 0x0004u, 0x0016u);
            set_ram8(g, 0x0006u, (uint8_t)(obj8(g, OBJ_ATTR) | MIRROR));
            zero_spawn_shot(g);
            short_index(g);
            set_ram16(g, 0x0002u, (uint16_t)(0u - ram16(g, 0x0002u)));
            set_ram8(g, 0x0006u, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRROR));
            set_a8(g, ram8(g, 0x0006u));
            zero_spawn_shot(g);
            short_index(g);
        }
    }
    zero_step_anim(g);
}

ROUTINE(zero_punch_end) {
    if (ran_out(g, TIMER)) {
        start_over(g);
    }
    zero_step_anim(g);
}

ROUTINE(zero_flinch) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: zero_flinch_start(g); break;
    case 2u: zero_flinch_wait(g); break;
    default: break;
    }
}

ROUTINE(zero_flinch_start) {
    next_step(g, 2u);
    start_anim(g, 0x0Cu);
    set_dashing(g, 0u);
    set_obj8(g, TIMER, 0x20u);
    zero_flinch_wait(g);
}

ROUTINE(zero_flinch_wait) {
    set_a8(g, obj8(g, HITS));
    if (obj8(g, HITS) != 0u || ran_out(g, TIMER)) {
        start_over(g);
    }
    zero_step_anim(g);
}

ROUTINE(zero_nothing) {
    (void)g;
}

ROUTINE(zero_rescue) {
    set_a8(g, 0x7Fu);
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: zero_rescue_first_hit(g); break;
    case 0x02u: zero_rescue_second_hit(g); break;
    case 0x04u: zero_rescue_third_hit(g); break;
    case 0x06u: zero_rescue_copy_explodes(g); break;
    case 0x08u: zero_rescue_dash_in_start(g); break;
    case 0x0Au: zero_rescue_dash_in(g); break;
    case 0x0Cu: zero_rescue_attack_sigma(g); break;
    case 0x0Eu: zero_rescue_talk_to_player(g); break;
    case 0x10u: zero_rescue_wait_player_text(g); break;
    case 0x12u: zero_dash_to_floor_spot(g); break;
    case 0x14u: zero_floor_spot_wait(g); break;
    case 0x16u: zero_break_floor(g); break;
    case 0x18u: zero_floor_explodes(g); break;
    case 0x1Au: zero_wait_goodbye_text(g); break;
    case 0x1Cu: zero_dash_away(g); break;
    default: break;
    }
    draw_on_screen(g);
}

static void hit_effect(Game *g, uint8_t sub_state, uint8_t step) {
    set_ram8(g, 0x0000u, 4u);
    set_ram8(g, 0x0006u, obj8(g, OBJ_ATTR));
    set_a8(g, obj8(g, OBJ_ATTR));
    zero_spawn_effect(g);
    set_ram8(g, (uint16_t)(g->x + OBJ_SUB_STATE), sub_state);
    set_ram8(g, (uint16_t)(g->x + OBJ_STEP), step);
    set_a8(g, step);
    short_index(g);
}

static void open_wall(Game *g, uint16_t x) {
    set_ram16(g, SPOT_X, x);
    set_ram16(g, SPOT_Y, 0x01A0u);
    g->a = 0x01A0u;
    set_a8(g, 0x0Du);
    change_blocks_at(g);
}

ROUTINE(zero_rescue_first_hit) {
    if (message_closed(g)) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        start_anim(g, 0x0Cu);
        set_a8(g, 0x63u);
        sound_upload_long(g);
        hit_effect(g, 0x10u, 5u);
        open_wall(g, 0x0E00u);
        set_obj8(g, TIMER, 0x14u);
    }
    zero_step_anim(g);
}

ROUTINE(zero_rescue_second_hit) {
    if (ran_out(g, TIMER)) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        hit_effect(g, 0x10u, 5u);
        set_obj8(g, TIMER, 0x14u);
    }
}

ROUTINE(zero_rescue_third_hit) {
    if (ran_out(g, TIMER)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        hit_effect(g, 0x11u, 6u);
        set_obj8(g, TIMER, 0x30u);
    }
}

ROUTINE(zero_rescue_copy_explodes) {
    if (!ran_out(g, TIMER)) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 8u);
    spawn_explosion(g);
    set_ram8(g, 0x0000u, 0u);
    for (uint8_t piece = 0x37u; piece <= 0x3Eu; piece++) {
        g->y = piece;
        spawn_debris_tinted(g);
    }
    set_obj8(g, TIMER, 0x3Cu);
    set_obj16(g, OBJ_X, 0x0DC0u);
    set_obj16(g, OBJ_Y, 0x01BAu);
    set_obj16(g, OBJ_X_SPEED, 0x0380u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    g->a = 0x0380u;
}

static void play_boss_song(Game *g) {
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x21u);
        sound_play_song_long(g);
    }
}

ROUTINE(zero_rescue_dash_in_start) {
    if (!ran_out(g, TIMER)) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    set_obj8(g, OBJ_ATTR, (uint8_t)(((obj8(g, OBJ_ATTR) & 0xF1u) | 0x0Au) ^ MIRROR));
    anim_then_dash(g, 6u);
    play_boss_song(g);
}

ROUTINE(zero_rescue_dash_in) {
    move_object(g);
    g->a = obj16(g, OBJ_X);
    if (before(g, 0x0E70u)) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    set_obj8(g, OBJ_STEP, 0u);
    set_dashing(g, 0u);
    set_anim(g);
    say(g, 0x32u);
}

ROUTINE(zero_rescue_attack_sigma) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: zero_rescue_wait_text(g); break;
    case 2u: zero_rescue_first_shot(g); break;
    case 4u: zero_rescue_second_shot(g); break;
    case 6u: zero_rescue_third_shot(g); break;
    default: break;
    }
}

ROUTINE(zero_rescue_wait_text) {
    if (message_closed(g)) {
        next_step(g, 2u);
        start_anim(g, 3u);
        return;
    }
    zero_animate_talk(g);
}

ROUTINE(zero_rescue_first_shot) {
    zero_triple_shoot_first(g);
}

ROUTINE(zero_rescue_second_shot) {
    zero_triple_shoot_second(g);
}

ROUTINE(zero_rescue_third_shot) {
    if (animation_cue(g)) {
        zero_fire_third(g);
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, TIMER, 0x3Cu);
        set_a8(g, 0x0Eu);
        set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
        set_obj8(g, OBJ_STEP, 0u);
    }
    zero_step_anim(g);
}

ROUTINE(zero_rescue_talk_to_player) {
    if (ran_out(g, TIMER)) {
        face_left(g);
        set_obj8(g, OBJ_SUB_STATE, 0x10u);
        clear_fixed_colour(g);
        say(g, 0x33u);
    }
    zero_step_anim(g);
}

ROUTINE(zero_rescue_wait_player_text) {
    if (message_closed(g)) {
        set_obj8(g, OBJ_SUB_STATE, 0x12u);
        turn_around(g);
        anim_then_dash(g, 6u);
        return;
    }
    zero_animate_talk(g);
}

ROUTINE(zero_dash_to_floor_spot) {
    move_object(g);
    g->a = obj16(g, OBJ_X);
    if (before(g, 0x0EA8u)) {
        return;
    }
    turn_around(g);
    skip_sub_state(g);
    set_dashing(g, 0u);
    set_anim(g);
    set_obj8(g, TIMER, 0x1Eu);
}

ROUTINE(zero_floor_spot_wait) {
    if (ran_out(g, TIMER)) {
        skip_sub_state(g);
        start_anim(g, 8u);
        set_a8(g, 0x19u);
        sound_play_song_long(g);
    }
}

ROUTINE(zero_break_floor) {
    if (animation_cue(g)) {
        set_a8(g, ram8(g, FLOOR_BROKEN));
        if (ram8(g, FLOOR_BROKEN) == 0u) {
            break_blocks(g, 9u);
            burst_floor(g);
        }
        break_blocks(g, 0x0Bu);
        add_obj8(g, OBJ_HEALTH, -1);
        shake(g, 6u);
        skip_sub_state(g);
        set_obj8(g, TIMER, 0x3Cu);
    }
    zero_step_anim(g);
}

ROUTINE(zero_floor_explodes) {
    add_obj8(g, TIMER, -1);
    if (obj8(g, TIMER) >= 0x80u) {
        open_wall(g, 0x0EF0u);
        skip_sub_state(g);
        say(g, 0x14u);
    }
    set_ram16(g, 0x0000u, 0xFFC0u);
    set_ram16(g, 0x0002u, 0x0026u);
    set_ram16(g, 0x0004u, 0x0020u);
    set_ram16(g, 0x0006u, 0x0014u);
    g->a = 0x0014u;
    set_a8(g, 7u);
    set_ram8(g, 0x0008u, 7u);
    spawn_random_explosions(g);
    zero_step_anim(g);
}

ROUTINE(zero_wait_goodbye_text) {
    if (message_closed(g)) {
        skip_sub_state(g);
        turn_around(g);
        anim_then_dash(g, 6u);
        return;
    }
    zero_animate_talk(g);
}

ROUTINE(zero_dash_away) {
    move_object(g);
    check_far_off_screen(g);
    if (!g->c) {
        return;
    }
    set_dashing(g, 0u);
    player_leave_door(g);
    remove_object(g);
    set_ram8(g, WRAM_BOSS_BEATEN, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
}

ROUTINE(zero_defeated) {
    set_a8(g, 0x7Fu);
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: zero_defeated_freeze(g); break;
    case 0x02u: zero_defeated_unfreeze(g); break;
    case 0x04u: zero_defeated_wait_player(g); break;
    case 0x06u: zero_defeated_dash_right(g); break;
    case 0x08u: zero_defeated_wait_player_walk(g); break;
    case 0x0Au: zero_defeated_dash_left_start(g); break;
    case 0x0Cu: zero_defeated_dash_left(g); break;
    case 0x0Eu: zero_defeated_kneel(g); break;
    case 0x10u: zero_defeated_talk(g); break;
    case 0x12u: zero_defeated_wait_text(g); break;
    case 0x14u: zero_dash_to_floor_spot(g); break;
    case 0x16u: zero_floor_spot_wait(g); break;
    case 0x18u: zero_break_floor(g); break;
    case 0x1Au: zero_floor_explodes(g); break;
    case 0x1Cu: zero_wait_goodbye_text(g); break;
    case 0x1Eu: zero_dash_away(g); break;
    default: break;
    }
    set_a8(g, obj8(g, OBJ_SUB_STATE));
    if ((uint8_t)(obj8(g, OBJ_SUB_STATE) - 0x12u) < 0x80u) {
        zero_spawn_damage_smoke(g);
        short_index(g);
    }
    draw_on_screen(g);
}

ROUTINE(zero_defeated_freeze) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    freeze_for_boss_death(g);
    set_obj8(g, TIMER, 0x3Cu);
    zero_defeated_unfreeze(g);
}

ROUTINE(zero_defeated_unfreeze) {
    add_obj8(g, TIMER, -1);
    if (obj8(g, TIMER) >= 0x80u) {
        unfreeze_after_boss_death(g);
        g->x = 0x20u;
        g->y = 0x1Cu;
        load_palette_set_at(g);
        next_sub_state(g, 4u);
    }
}

ROUTINE(zero_defeated_wait_player) {
    set_a8(g, ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u);
    if ((uint8_t)g->a != 0u) {
        force_scene_walk(g);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        g->a = obj16(g, OBJ_X);
        if (before(g, 0x0EC0u)) {
            set_obj16(g, OBJ_X_SPEED, 0x0580u);
            g->a = 0x0580u;
            set_obj8(g, OBJ_SUB_STATE, 6u);
            face_right(g);
            anim_then_dash(g, 6u);
        } else {
            face_left(g);
            set_obj8(g, OBJ_SUB_STATE, 8u);
            start_anim(g, 9u);
            set_obj8(g, TIMER, 0x1Eu);
        }
    }
    zero_step_anim(g);
}

ROUTINE(zero_defeated_dash_right) {
    move_object(g);
    g->a = obj16(g, OBJ_X);
    if (before(g, 0x0ED0u)) {
        return;
    }
    turn_around(g);
    set_obj8(g, OBJ_SUB_STATE, 8u);
    start_anim(g, 9u);
    set_dashing(g, 0u);
    set_obj8(g, TIMER, 0x1Eu);
}

ROUTINE(zero_defeated_wait_player_walk) {
    if (!ran_out(g, TIMER)) {
        return;
    }
    add_obj8(g, TIMER, 1);
    set_a8(g, ram8(g, WRAM_PLAYER_STEP));
    if (ram8(g, WRAM_PLAYER_STEP) == 8u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        start_anim(g, 4u);
    }
}

ROUTINE(zero_defeated_dash_left_start) {
    if (((uint8_t)g->a & obj8(g, OBJ_FRAME_FLAGS)) != 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    start_anim(g, 6u);
    set_obj16(g, OBJ_X_SPEED, 0xFA80u);
    g->a = 0xFA80u;
    face_left(g);
    zero_spawn_dash_effects(g);
    set_dashing(g, 1u);
}

ROUTINE(zero_defeated_dash_left) {
    move_object(g);
    g->a = obj16(g, OBJ_X);
    if (!before(g, 0x0E60u)) {
        return;
    }
    spawn_explosion(g);
    set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
    start_anim(g, 0x0Du);
    set_dashing(g, 0u);
}

ROUTINE(zero_defeated_kneel) {
    if (animation_ended(g)) {
        set_obj8(g, OBJ_SUB_STATE, 0x10u);
        set_obj8(g, TIMER, 0x28u);
        set_ram16(g, WRAM_BOSS_OBJECT, 0u);
    }
    zero_step_anim(g);
}

ROUTINE(zero_defeated_talk) {
    if (ran_out(g, TIMER)) {
        set_obj8(g, OBJ_SUB_STATE, 0x12u);
        sound(g, 0x5Bu);
        say(g, 0x34u);
    }
    zero_step_anim(g);
}

ROUTINE(zero_defeated_wait_text) {
    if (message_closed(g)) {
        set_obj8(g, OBJ_SUB_STATE, 0x14u);
        set_obj16(g, OBJ_X_SPEED, 0x0380u);
        g->a = 0x0380u;
        face_right(g);
        anim_then_dash(g, 6u);
        return;
    }
    zero_animate_hurt_talk(g);
}

ROUTINE(zero_hold_player) {
    set_a8(g, obj8(g, GRABBED));
    if (obj8(g, GRABBED) == 0u) {
        return;
    }
    uint8_t facing = (uint8_t)(ram8(g, WRAM_PLAYER_FACING) | MIRROR);
    set_ram8(g, WRAM_PLAYER_FACING, (uint8_t)(facing & ~(obj8(g, OBJ_ATTR) & MIRROR)));
    set_ram16(g, WRAM_PLAYER_X, (uint16_t)((mirrored(g) ? 0x0020u : 0xFFE0u) + obj16(g, OBJ_X)));
    g->a = (uint16_t)(obj16(g, OBJ_Y) + 0x000Au);
    set_ram16(g, WRAM_PLAYER_Y, g->a);
}

static void restore_palette(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF1u) | obj8(g, PALETTE)));
}

ROUTINE(zero_flash) {
    set_a8(g, obj8(g, FLASH_TIMER));
    if (obj8(g, FLASH_TIMER) == 0u) {
        return;
    }
    if (obj8(g, OBJ_SUB_STATE) != 2u) {
        restore_palette(g);
        if ((ram8(g, WRAM_FRAME_COUNTER) & 2u) != 0u) {
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        }
    }
    add_obj8(g, FLASH_TIMER, -1);
    if (obj8(g, FLASH_TIMER) == 0u) {
        restore_palette(g);
    }
}

static void finish_spawn(Game *g, uint16_t slot) {
    set_ram8(g, slot + OBJ_PARAM, ram8(g, 0x0000u));
    set_ram8(g, slot + OBJ_SUB_STATE, 0u);
    set_ram8(g, slot + OBJ_ATTR, ram8(g, 0x0006u));
    if ((ram16(g, slot + OBJ_GROUP) & 0x4000u) != 0u) {
        set_ram16(g, 0x0002u, (uint16_t)(0u - ram16(g, 0x0002u)));
    }
    set_ram16(g, slot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + ram16(g, 0x0002u)));
    g->a = (uint16_t)(obj16(g, OBJ_Y) + ram16(g, 0x0004u));
    set_ram16(g, slot + OBJ_Y, g->a);
}

ROUTINE(zero_spawn_shot) {
    find_enemy_shot_slot(g);
    if (!g->z) {
        return;
    }
    uint16_t shot = g->x;
    add_ram8(g, shot + OBJ_ACTIVE, 1);
    set_ram8(g, shot + OBJ_TYPE, SHOT_TYPE);
    finish_spawn(g, shot);
}

ROUTINE(zero_spawn_effect) {
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    uint16_t effect = g->x;
    add_ram8(g, effect + OBJ_ACTIVE, -1);
    set_ram8(g, effect + OBJ_TYPE, EFFECT_TYPE);
    finish_spawn(g, effect);
}

ROUTINE(zero_player_x_distance) {
    uint16_t distance = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    if ((distance & 0x8000u) != 0u) {
        distance = (uint16_t)(0u - distance);
    }
    g->a = distance;
}

static void trail(Game *g, uint16_t kind, uint16_t variant) {
    set_ram16(g, 0x0002u, 0u);
    set_ram16(g, 0x0004u, 0u);
    set_ram16(g, 0x0006u, (uint16_t)((obj16(g, OBJ_ATTR) & MIRROR) | variant));
    g->a = kind;
    zero_spawn_effect(g);
    set_ram16(g, (uint16_t)(g->x + 0x1Eu), g->dp);
}

ROUTINE(zero_spawn_dash_effects) {
    set_ram8(g, 0x0000u, 0u);
    trail(g, 0u, 0x002Bu);
    set_ram16(g, 0x0000u, 2u);
    trail(g, 2u, 0x002Du);
    short_index(g);
}

static void fire(Game *g, uint8_t kind, uint16_t across, uint16_t down) {
    set_ram8(g, 0x0000u, kind);
    set_ram16(g, 0x0002u, across);
    set_ram16(g, 0x0004u, down);
    set_a8(g, (uint8_t)((obj8(g, OBJ_ATTR) & MIRROR) | 0x2Bu));
    set_ram8(g, 0x0006u, (uint8_t)g->a);
    zero_spawn_shot(g);
    short_index(g);
}

ROUTINE(zero_fire_first) {
    fire(g, 2u, 0xFFD7u, 0u);
}

ROUTINE(zero_fire_second) {
    fire(g, 2u, 0xFFE5u, 0xFFFEu);
}

ROUTINE(zero_fire_third) {
    fire(g, 4u, 0xFFD7u, 0u);
}

static void talk_on(Game *g) {
    zero_step_anim(g);
    set_obj8(g, LAST_CUE, ram8(g, WRAM_MESSAGE_CUE));
    set_a8(g, ram8(g, WRAM_MESSAGE_PAUSED));
    set_obj8(g, LAST_PAUSE, (uint8_t)g->a);
}

ROUTINE(zero_animate_talk) {
    bool quiet = false;
    if (ram8(g, WRAM_MESSAGE_PAUSED) != 0u) {
        if (obj8(g, LAST_PAUSE) == 0u) {
            set_ram8(g, WRAM_MESSAGE_CUE, 0u);
            quiet = true;
        }
    } else if (ram8(g, WRAM_MESSAGE_CUE) != obj8(g, LAST_CUE)) {
        if (ram8(g, WRAM_MESSAGE_CUE) == 1u) {
            start_anim(g, 1u);
        } else {
            quiet = true;
        }
    }
    if (quiet) {
        start_anim(g, 0u);
    }
    talk_on(g);
}

ROUTINE(zero_animate_hurt_talk) {
    bool quiet = false;
    if (ram8(g, WRAM_MESSAGE_PAUSED) != 0u) {
        quiet = obj8(g, LAST_PAUSE) == 0u;
    } else if (ram8(g, WRAM_MESSAGE_CUE) != obj8(g, LAST_CUE)) {
        if (ram8(g, WRAM_MESSAGE_CUE) == 1u) {
            start_anim(g, 0x0Bu);
        } else {
            quiet = true;
        }
    }
    if (quiet) {
        start_anim(g, 0x0Au);
        set_ram8(g, WRAM_MESSAGE_CUE, 0u);
    }
    talk_on(g);
}

ROUTINE(zero_spawn_damage_smoke) {
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) & 7u);
    if ((uint8_t)g->a != 0u) {
        return;
    }
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    uint16_t smoke = g->x;
    bool low = (ram8(g, WRAM_FRAME_COUNTER) & 8u) != 0u;
    add_ram8(g, smoke + OBJ_ACTIVE, 1);
    set_ram8(g, smoke + OBJ_TYPE, SMOKE_TYPE);
    set_ram8(g, smoke + OBJ_PARAM, low ? 0x39u : 0x38u);
    set_ram8(g, smoke + OBJ_ATTR, 0x30u);
    set_ram8(g, smoke + OBJ_SUB_STATE, 0x10u);
    set_ram8(g, smoke + OBJ_FRAME_FLAGS, 0u);
    set_ram16(g, smoke + OBJ_X_SPEED, 0u);
    set_ram16(g, smoke + OBJ_Y_SPEED, 0x00C0u);
    set_ram16(g, smoke + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + (low ? 0x0003u : 0xFFFAu)));
    g->a = (uint16_t)(obj16(g, OBJ_Y) + (low ? 0x0008u : 0u));
    set_ram16(g, smoke + OBJ_Y, g->a);
}

ROUTINE(zero_step_anim) {
    step_anim(g);
}

ROUTINE(zero_start_text) {
    open_message_window(g);
    set_a8(g, 0x0Au);
    set_ram8(g, 0x0000u, 0x0Au);
    zero_spawn_effect(g);
    short_index(g);
}
