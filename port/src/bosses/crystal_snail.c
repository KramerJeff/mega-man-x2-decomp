#include "helpers.h"

#define SNAIL_TIMER 0x33u
#define SPINS_LEFT 0x34u
#define SPIN_DELAY 0x35u
#define BODY_TILE_BASE 0x36u
#define BODY_ATTR 0x37u
#define BLINK 0x38u
#define FACING 0x39u
#define SNAIL_FLAGS 0x3Au
#define SHELL_ANGLE 0x3Bu
#define SPIN_PIECE 0x3Du
#define SPIN_SPEED 0x3Eu
#define SHOTS_FIRED 0x3Fu

#define FLAG_SHELL_BACK 0x01u
#define FLAG_WALL_HIT 0x02u
#define FLAG_IN_SHELL 0x40u
#define FLAG_NO_SHELL 0x80u
#define FACING_RIGHT 0x40u

#define CRYSTAL_HELD (WRAM_SCENE_VARS + 2u)
#define SHELL_SLOT (WRAM_SCENE_VARS + 3u)
#define LOADING_FLAG 0x0040u
#define CX4_WINDOW 0x7F80u

static bool count_down(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

static void next_sub_state(Game *g, uint8_t sub_state) {
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static bool animation_done(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static void set_flags(Game *g, uint8_t flags) {
    set_obj8(g, SNAIL_FLAGS, (uint8_t)(obj8(g, SNAIL_FLAGS) | flags));
}

static void clear_flags(Game *g, uint8_t flags) {
    set_obj8(g, SNAIL_FLAGS, (uint8_t)(obj8(g, SNAIL_FLAGS) & ~flags));
}

static bool shell_off(const Game *g) {
    return (obj8(g, SNAIL_FLAGS) & FLAG_NO_SHELL) != 0u;
}

static bool facing_right(const Game *g) {
    return (obj8(g, FACING) & FACING_RIGHT) != 0u;
}

static void boss_tiles(Game *g) {
    g->x = 8u;
    load_boss_tiles(g);
}

static void set_other_tiles(Game *g) {
    set_obj16(g, OBJ_TILE_SET, (uint16_t)CRYSTAL_SNAIL_SET_TILES_TILE_SET_2);
}

static void clamp_fall(Game *g) {
    if (!((0xFBu - obj8(g, OBJ_Y_SPEED + 1u)) & 0x80u)) {
        set_obj8(g, OBJ_Y_SPEED + 1u, 0xFBu);
    }
}

static uint16_t shell_slot(Game *g) {
    return ram16(g, SHELL_SLOT);
}

static uint16_t shell_x(Game *g) {
    return mem16(g, 0x060000u + shell_slot(g) + OBJ_X);
}

static void after_hit(Game *g) {
    next_sub_state(g, (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) ? 0u : 0x0Cu);
}

static void go_to_shell(Game *g) {
    bool grounded = (mem8(g, 0x060000u + shell_slot(g) + OBJ_TERRAIN_TOUCH) & 4u) != 0u;
    next_sub_state(g, grounded && !(ram8(g, WRAM_FRAME_COUNTER) & 1u) ? 0x16u : 0x14u);
}

static void face_shell(Game *g) {
    set_obj8(g, FACING, shell_x(g) >= obj16(g, OBJ_X) ? FACING_RIGHT : 0u);
    g->x = shell_slot(g) & 0xFFu;
    g->y = obj8(g, FACING);
}

static void remove_shell(Game *g) {
    uint16_t slot = shell_slot(g);
    set_ram16(g, slot, 0u);
    set_ram16(g, slot + 2u, 0u);
    g->x = slot & 0xFFu;
    g->y &= 0xFFu;
}

static void bump_slot(Game *g, uint16_t slot) {
    set_ram8(g, slot + OBJ_ACTIVE, (uint8_t)(ram8(g, slot + OBJ_ACTIVE) + 1u));
}

static void put_at_object(Game *g, uint16_t slot) {
    set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
}

static void spawn_shell_dust(Game *g) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        bump_slot(g, slot);
        set_ram8(g, slot + OBJ_TYPE, 0x10u);
        set_ram8(g, slot + OBJ_X_ACCEL, obj8(g, SNAIL_TIMER));
        set_ram8(g, slot + OBJ_SUB_STATE, 0x0Eu);
        set_ram8(g, slot + OBJ_PARAM, 0x0Fu);
        set_ram8(g, slot + OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x30u) | obj8(g, FACING)));
        put_at_object(g, slot);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void drop_shell(Game *g) {
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        bump_slot(g, slot);
        set_ram8(g, slot + OBJ_TYPE, 0x0Du);
        set_ram8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram8(g, slot + OBJ_ATTR, (uint8_t)((ram8(g, WRAM_SPRITE_SET_ATTR + 46u) & 0x3Fu) | obj8(g, FACING)));
        set_ram16(g, SHELL_SLOT, slot);
        put_at_object(g, slot);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static uint8_t heading(const Game *g, uint16_t angle) {
    uint8_t turned = (uint8_t)((angle & 0x1FFu) >> 4);
    if (!facing_right(g)) {
        turned = (uint8_t)(0x20u - turned);
    }
    return turned;
}

static void trail_smoke(Game *g) {
    uint8_t frame = ram8(g, WRAM_FRAME_COUNTER);
    set_a8(g, frame);
    if (frame & 1u) {
        return;
    }
    if (!(frame & 0x1Eu)) {
        play_sound_here(g, 0x0Bu);
    }
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        bump_slot(g, slot);
        set_ram8(g, slot + OBJ_TYPE, 0x10u);
        set_ram8(g, slot + OBJ_PARAM, 0x10u);
        set_ram8(g, slot + OBJ_SUB_STATE, 0x10u);
        set_ram8(g, slot + OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF9u) | 2u));
        put_at_object(g, slot);
        uint8_t turned = heading(g, (uint16_t)(obj16(g, SHELL_ANGLE) + obj16(g, SPIN_SPEED)));
        uint16_t at = (uint16_t)(((turned + 0x10u) & 0x1Fu) * 4u);
        set_ram16(g, slot + OBJ_X_SPEED, rom16(g, SINE_TABLE + at));
        g->a = rom16(g, COSINE_TABLE + at);
        set_ram16(g, slot + OBJ_Y_SPEED, g->a);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(update_crystal_snail) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: crystal_snail_start(g); break;
    case 2u: crystal_snail_run(g); break;
    case 4u: crystal_snail_destroyed(g); break;
    default: break;
    }
}

ROUTINE(crystal_snail_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: crystal_snail_load(g); break;
    case 2u: crystal_snail_place(g); break;
    case 4u: crystal_snail_intro(g); break;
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

ROUTINE(crystal_snail_load) {
    check_stage_12(g);
    if (!g->z) {
        if (ram8(g, WRAM_WEAPON_ENERGY) & 0x40u) {
            add_ram8(g, WRAM_STAGE_END, 1);
            remove_object(g);
            return;
        }
        set_ram8(g, WRAM_SECTION_DATA, 8u);
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    player_enter_door(g);
    set_a8(g, 0x5Fu);
    sound_upload_long(g);
    play_song_if_boss_music(g, 0x27u);
    start_load_section_sprites_long(g);
}

ROUTINE(crystal_snail_place) {
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    next_sub_state(g, 4u);
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, BODY_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_obj8(g, BODY_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_GROUP, 0x87u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 4u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, BLINK, 0u);
    set_obj8(g, OBJ_CONTACT, 0u);
    set_obj8(g, FACING, 0u);
    set_obj8(g, SPIN_PIECE, 0u);
    set_obj8(g, SNAIL_FLAGS, 0u);
    set_obj16(g, SHELL_ANGLE, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CRYSTAL_SNAIL_PLACE_HITBOX);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    crystal_snail_set_tiles(g);
}

ROUTINE(crystal_snail_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x00u: crystal_snail_intro_begin(g); break;
    case 0x02u: crystal_snail_intro_drop(g); break;
    case 0x04u: crystal_snail_intro_come_out(g); break;
    case 0x06u: crystal_snail_intro_pose(g); break;
    case 0x08u: crystal_snail_intro_fill_health(g); break;
    case 0x0Au: crystal_snail_intro_wait(g); break;
    case 0x0Cu: crystal_snail_intro_slow_spin(g); break;
    case 0x0Eu: crystal_snail_intro_last_turn(g); break;
    case 0x10u: crystal_snail_intro_stop_drop(g); break;
    case 0x12u: crystal_snail_intro_bounce(g); break;
    default: break;
    }
    if (obj8(g, SPIN_DELAY) == 0u) {
        collide_terrain(g);
    }
    draw_on_screen(g);
}

ROUTINE(crystal_snail_intro_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, SPIN_DELAY, 0x1Eu);
    set_obj8(g, OBJ_SPRITE_SET, 0x2Fu);
    start_anim(g, 2u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    load_frame_tiles(g);
    set_obj16(g, OBJ_X, (uint16_t)((ram16(g, WRAM_CAMERA_X) & 0x1F00u) + 0xD0u));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) & 0x1F00u));
    set_obj16(g, OBJ_Y_SPEED, 0xF800u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0016u);
    set_obj16(g, SPIN_SPEED, 0x002Au);
    set_other_tiles(g);
}

ROUTINE(crystal_snail_intro_drop) {
    crystal_snail_draw_shell_spin(g);
    if (obj8(g, SPIN_DELAY) != 0u) {
        add_obj8(g, SPIN_DELAY, -1);
    }
    if (obj8(g, OBJ_Y_SPEED + 1u) == 0u) {
        set_obj8(g, OBJ_STEP, 0x10u);
        set_obj8(g, SPIN_DELAY, 0u);
    }
    move_speed_y_brake_x(g);
    clamp_fall(g);
}

ROUTINE(crystal_snail_intro_come_out) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_STEP, 6u);
        start_anim(g, 2u);
    }
    step_anim(g);
}

ROUTINE(crystal_snail_intro_pose) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        play_sound_here(g, 0x70u);
    }
    if (animation_done(g)) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, SNAIL_TIMER, 2u);
    }
    step_anim(g);
}

ROUTINE(crystal_snail_intro_fill_health) {
    if (!count_down(g, SNAIL_TIMER)) {
        return;
    }
    set_obj8(g, SNAIL_TIMER, 2u);
    uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
    if (health != 0x20u) {
        set_obj8(g, OBJ_HEALTH, (uint8_t)((health + 1u) | 0x80u));
        play_sound_here(g, 0x15u);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    next_sub_state(g, 0u);
    set_obj8(g, OBJ_SPAWN_FLAG, 0u);
    set_obj8(g, OBJ_SPAWN_FLAG + 1u, 0u);
    player_leave_door(g);
    play_song_if_boss_music(g, 0x1Au);
}

ROUTINE(crystal_snail_intro_wait) {
    if (count_down(g, SNAIL_TIMER)) {
        set_obj8(g, OBJ_STEP, 4u);
        crystal_snail_show_body(g);
    }
}

ROUTINE(crystal_snail_intro_slow_spin) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) == 0u) {
        uint16_t speed = (uint16_t)(obj16(g, SPIN_SPEED) - 1u);
        if ((uint16_t)(speed - 0x10u) & 0x8000u) {
            g->x = 0x0Eu;
            set_obj8(g, OBJ_STEP, 0x0Eu);
            speed = 8u;
        }
        set_obj16(g, SPIN_SPEED, speed);
    }
    crystal_snail_draw_shell_spin(g);
}

ROUTINE(crystal_snail_intro_last_turn) {
    if ((uint16_t)(obj16(g, SHELL_ANGLE) + 4u) < 0x10u) {
        set_obj8(g, OBJ_STEP, 0x12u);
        set_obj8(g, SPINS_LEFT, 5u);
        set_obj16(g, SHELL_ANGLE, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        crystal_snail_draw_shell_spin(g);
        crystal_snail_draw_shell_spin(g);
    }
    crystal_snail_draw_shell_spin(g);
}

ROUTINE(crystal_snail_intro_stop_drop) {
    set_obj8(g, OBJ_STEP, 0x0Cu);
    set_obj8(g, SNAIL_TIMER, 0x1Eu);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
}

ROUTINE(crystal_snail_intro_bounce) {
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        play_sound_here(g, 0x73u);
        if (count_down(g, SPINS_LEFT)) {
            set_obj8(g, OBJ_STEP, 0x0Au);
            set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
            return;
        }
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(0u - obj16(g, OBJ_Y_SPEED) - 3u));
    }
    move_brake_both(g);
    boss_tiles(g);
}

static void die(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_SPRITE_SET_ATTR + 46u) & 0x3Fu) | ram8(g, WRAM_HIT_SIDE)));
    set_ram8(g, WRAM_FREEZE_PLAYER, 0u);
    set_obj8(g, OBJ_STATE, 4u);
    next_sub_state(g, 0u);
    set_obj8(g, SNAIL_TIMER, 0u);
    set_ram8(g, WRAM_BOSS_BEATEN, 4u);
    play_sound_here(g, 0x21u);
    start_anim(g, shell_off(g) ? 0x17u : 0x18u);
}

static void get_hurt(Game *g) {
    set_obj8(g, BLINK, 0x3Cu);
    play_sound_here(g, 0x21u);
    next_sub_state(g, 4u);
    if (!shell_off(g)) {
        uint8_t shot = ram8(g, WRAM_HIT_SHOT_TYPE);
        set_a8(g, shot);
        if (shot == 0x0Du || shot == 0x16u) {
            set_obj8(g, OBJ_SUB_STATE, 0x12u);
            set_obj8(g, BLINK, 0x78u);
        }
    }
}

static void carry_on(Game *g) {
    crystal_snail_slide_from_player(g);
    crystal_snail_blink(g);
    crystal_snail_update_slow_time(g);
}

static void take_hits(Game *g) {
    if (!shell_off(g)) {
        set_obj8(g, OBJ_WEAKNESS, 0u);
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (g->v) {
            set_obj8(g, OBJ_CONTACT, 5u);
        }
    }
    if (obj8(g, SNAIL_FLAGS) & FLAG_IN_SHELL) {
        carry_on(g);
        return;
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)CRYSTAL_SNAIL_RUN_HITBOX_2);
    g->x = obj8(g, BLINK);
    set_obj8(g, OBJ_WEAKNESS, g->x == 0u ? 7u : 5u);
    crystal_snail_check_wall_damage(g);
    if (g->z) {
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (g->z) {
            carry_on(g);
            return;
        }
    }
    if (g->n) {
        die(g);
        return;
    }
    get_hurt(g);
    carry_on(g);
}

ROUTINE(crystal_snail_run) {
    end_if_player_dead(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: crystal_snail_choose(g); break;
    case 0x02u: crystal_snail_hide(g); break;
    case 0x04u: crystal_snail_hurt(g); break;
    case 0x06u: crystal_snail_take_off(g); break;
    case 0x08u: crystal_snail_shell_dash(g); break;
    case 0x0Au: crystal_snail_stop_spin(g); break;
    case 0x0Cu: crystal_snail_fall(g); break;
    case 0x0Eu: crystal_snail_shoot(g); break;
    case 0x10u: crystal_snail_slow_time(g); break;
    case 0x12u: crystal_snail_lose_shell(g); break;
    case 0x14u: crystal_snail_jump_to_shell(g); break;
    case 0x16u: crystal_snail_dash_to_shell(g); break;
    case 0x18u: crystal_snail_put_on_shell(g); break;
    default: break;
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)((obj8(g, SNAIL_FLAGS) & FLAG_IN_SHELL) ? CRYSTAL_SNAIL_RUN_HITBOX : CRYSTAL_SNAIL_RUN_DATA));
    take_hits(g);
    collide_terrain(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, FACING)));
    draw_on_screen(g);
}

static void choose_tick(Game *g);

static void choose_slow_time(Game *g) {
    g->x = 6u;
    next_sub_state(g, 6u);
    choose_tick(g);
}

static void choose_shoot(Game *g) {
    uint8_t fired = obj8(g, SHOTS_FIRED);
    set_a8(g, fired);
    if (fired >= 4u) {
        choose_slow_time(g);
        return;
    }
    next_sub_state(g, 0x0Eu);
}

static void choose_tick(Game *g) {
    if (!count_down(g, SNAIL_TIMER)) {
        return;
    }
    set_obj8(g, SNAIL_TIMER, 0x1Eu);
    if ((random8(g) & 3u) == 0u) {
        choose_slow_time(g);
    } else {
        choose_shoot(g);
    }
}

ROUTINE(crystal_snail_choose) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, SNAIL_TIMER, 0x1Eu);
        start_anim(g, shell_off(g) ? 0x0Cu : 0u);
        return;
    }
    if (shell_off(g)) {
        go_to_shell(g);
        return;
    }
    if (obj8(g, BLINK) != 0u) {
        choose_shoot(g);
        return;
    }
    if (ram8(g, CRYSTAL_HELD) != 0u) {
        choose_slow_time(g);
        return;
    }
    if (ram8(g, WRAM_RIDE_ARMOUR_PUNCHING) != 0u) {
        if (obj8(g, OBJ_HEALTH) < 0x0Au) {
            choose_slow_time(g);
            return;
        }
        g->x = (random8(g) & 3u) != 0u ? 2u : 6u;
        next_sub_state(g, (uint8_t)g->x);
    }
    choose_tick(g);
}

ROUTINE(crystal_snail_hide) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: crystal_snail_hide_begin(g); break;
    case 2u: crystal_snail_hide_enter(g); break;
    case 4u: crystal_snail_hide_close(g); break;
    case 6u: crystal_snail_hide_wait(g); break;
    case 8u: crystal_snail_hide_come_out(g); break;
    default: break;
    }
}

static void start_hiding(Game *g) {
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 7u);
    crystal_snail_face_player(g);
}

static void pull_into_shell(Game *g) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_STEP, 4u);
        set_flags(g, FLAG_IN_SHELL);
        set_obj8(g, OBJ_SPRITE_SET, 0x2Fu);
        start_anim(g, 0u);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        crystal_snail_set_tiles(g);
        load_frame_tiles(g);
    }
    step_anim(g);
}

ROUTINE(crystal_snail_hide_begin) {
    start_hiding(g);
}

ROUTINE(crystal_snail_hide_enter) {
    pull_into_shell(g);
}

ROUTINE(crystal_snail_hide_close) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, SNAIL_TIMER, 0x1Eu);
    }
    step_anim(g);
}

static void leave_shell(Game *g) {
    set_obj8(g, OBJ_STEP, 8u);
    clear_flags(g, FLAG_IN_SHELL);
    crystal_snail_show_body(g);
}

ROUTINE(crystal_snail_hide_wait) {
    if (count_down(g, SNAIL_TIMER)) {
        leave_shell(g);
        return;
    }
    if (ram8(g, WRAM_RIDE_ARMOUR_PUNCHING) != 0u) {
        if ((random8(g) & 7u) == 0u) {
            leave_shell(g);
            return;
        }
        add_obj8(g, SNAIL_TIMER, 0x1E);
        set_a8(g, obj8(g, SNAIL_TIMER));
    }
}

ROUTINE(crystal_snail_hide_come_out) {
    if (animation_done(g)) {
        next_sub_state(g, 0u);
    }
    step_anim(g);
}

ROUTINE(crystal_snail_hurt) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        crystal_snail_face_player(g);
        set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0xFF00u : 0x0100u);
        set_obj16(g, OBJ_Y_SPEED, 0x0221u);
        start_anim(g, shell_off(g) ? 0x10u : 5u);
        return;
    }
    if (animation_done(g)) {
        after_hit(g);
        return;
    }
    step_anim(g);
    move_brake_both(g);
    clamp_fall(g);
}

ROUTINE(crystal_snail_take_off) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: crystal_snail_take_off_begin(g); break;
    case 2u: crystal_snail_take_off_enter(g); break;
    case 4u: crystal_snail_take_off_close(g); break;
    case 6u: crystal_snail_take_off_rise(g); break;
    default: break;
    }
}

ROUTINE(crystal_snail_take_off_begin) {
    start_hiding(g);
}

ROUTINE(crystal_snail_take_off_enter) {
    pull_into_shell(g);
}

ROUTINE(crystal_snail_take_off_close) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, SNAIL_TIMER, (uint8_t)((random8(g) & 0x1Fu) + 0x10u));
        set_obj16(g, SPIN_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x0400u);
        start_anim(g, 1u);
        load_frame_tiles(g);
        return;
    }
    step_anim(g);
}

ROUTINE(crystal_snail_take_off_rise) {
    if (count_down(g, SNAIL_TIMER)) {
        bool dash = (obj8(g, SNAIL_FLAGS) & FLAG_SHELL_BACK) != 0u
            || (obj8(g, OBJ_SPAWN_FLAG) == 0u && obj8(g, OBJ_HEALTH) < 0x0Au);
        g->x = dash ? 0x10u : 8u;
        next_sub_state(g, (uint8_t)g->x);
        set_obj16(g, SPIN_SPEED, 1u);
    }
    move_object_y(g);
    set_obj8(g, OBJ_FRAME, (uint8_t)(obj8(g, OBJ_FRAME) | 0x80u));
    set_a8(g, 0x80u);
    load_frame_tiles(g);
    trail_smoke(g);
}

ROUTINE(crystal_snail_shell_dash) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_a8(g, 1u);
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: crystal_snail_shell_dash_begin(g); break;
    case 0x2u: crystal_snail_shell_dash_speed_up(g); break;
    case 0x4u: crystal_snail_shell_dash_spin(g); break;
    case 0x6u: crystal_snail_shell_dash_aim(g); break;
    case 0x8u: crystal_snail_shell_dash_fly(g); break;
    case 0xAu: crystal_snail_shell_dash_wait(g); break;
    default: break;
    }
}

static void load_spinning_shell(Game *g) {
    set_obj8(g, OBJ_SPRITE_SET, 0x2Fu);
    start_anim(g, 1u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    crystal_snail_set_tiles(g);
    load_frame_tiles(g);
    set_obj8(g, OBJ_PARAM, 0u);
    set_obj8(g, SHOTS_FIRED, 0u);
    set_obj16(g, SHELL_ANGLE, 0u);
    set_obj16(g, SPIN_SPEED, 1u);
    set_other_tiles(g);
}

ROUTINE(crystal_snail_shell_load_spin) {
    set_obj8(g, OBJ_STEP, 2u);
    load_spinning_shell(g);
}

ROUTINE(crystal_snail_shell_dash_begin) {
    set_obj8(g, OBJ_STEP, 0x0Au);
    load_spinning_shell(g);
}

ROUTINE(crystal_snail_shell_dash_wait) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_STEP, 2u);
    }
    step_anim(g);
    crystal_snail_draw_shell_spin(g);
}

static bool speed_up_spin(Game *g, uint16_t top) {
    uint16_t speed = (uint16_t)(obj16(g, SPIN_SPEED) + 2u);
    set_obj16(g, SPIN_SPEED, speed);
    if (speed < top) {
        return false;
    }
    set_obj8(g, OBJ_STEP, 4u);
    set_obj8(g, SPIN_SPEED, (uint8_t)top);
    set_obj8(g, SHOTS_FIRED, (uint8_t)top);
    return true;
}

ROUTINE(crystal_snail_shell_dash_speed_up) {
    if (speed_up_spin(g, 0x20u)) {
        set_obj8(g, SNAIL_TIMER, 0x3Cu);
    }
    crystal_snail_draw_shell_spin(g);
}

ROUTINE(crystal_snail_shell_dash_spin) {
    if (count_down(g, SNAIL_TIMER)) {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, SPIN_SPEED, 0x18u);
        set_obj8(g, SHOTS_FIRED, 0x18u);
        set_obj8(g, SPIN_DELAY, random8(g) & 3u);
    }
    crystal_snail_draw_shell_spin(g);
}

static void launch_at_player(Game *g) {
    set_obj8(g, OBJ_STEP, 8u);
    set_ram16(g, 0x0000u, obj16(g, OBJ_X));
    set_ram16(g, 0x0002u, obj16(g, OBJ_Y));
    set_ram16(g, 0x0004u, ram16(g, WRAM_PLAYER_X));
    set_ram16(g, 0x0006u, ram16(g, WRAM_PLAYER_Y));
    estimate_distance(g);
    g->x = (uint8_t)(ram16(g, 0x0000u) >> 2);
    set_obj8(g, SNAIL_TIMER, (uint8_t)g->x);
    g->x = (uint8_t)(obj8(g, SPINS_LEFT) * 4u);
    set_obj16(g, OBJ_X_SPEED, (uint16_t)(rom16(g, SINE_TABLE + g->x) * 2u));
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)(rom16(g, COSINE_TABLE + g->x) * 2u));
}

ROUTINE(crystal_snail_shell_dash_aim) {
    set_obj8(g, SPINS_LEFT, heading(g, (uint16_t)(obj16(g, SHELL_ANGLE) + obj16(g, SPIN_SPEED))));
    direction_to_player(g);
    uint8_t wanted = (uint8_t)g->a;
    set_ram8(g, 0x0000u, wanted);
    if (ram8(g, CRYSTAL_HELD) == 0u && obj8(g, SPIN_DELAY) == 0u) {
        wanted = (uint8_t)(ram8(g, 0x0000u) + 3u);
        if (wanted >= 0x20u) {
            wanted = (uint8_t)(wanted - 0x20u);
        }
        set_ram8(g, 0x0000u, wanted);
    }
    set_a8(g, ram8(g, 0x0000u));
    if (ram8(g, 0x0000u) == obj8(g, SPINS_LEFT)) {
        launch_at_player(g);
    }
    crystal_snail_draw_shell_spin(g);
}

static void end_flight(Game *g) {
    add_obj8(g, OBJ_PARAM, 1);
    if (obj8(g, OBJ_PARAM) < 2u) {
        set_obj8(g, OBJ_STEP, 2u);
        set_obj16(g, SPIN_SPEED, 0x18u);
        g->x = (uint8_t)((obj8(g, OBJ_HEALTH) & 0x3Fu) >> 3);
        set_ram8(g, 0x0000u, rom8(g, CRYSTAL_SNAIL_SHELL_DASH_FLY_DATA + g->x));
        if (random8(g) & ram8(g, 0x0000u)) {
            return;
        }
    }
    next_sub_state(g, 0x0Au);
}

ROUTINE(crystal_snail_shell_dash_fly) {
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u || count_down(g, SNAIL_TIMER)) {
        end_flight(g);
    }
    move_object(g);
    boss_tiles(g);
    trail_smoke(g);
}

ROUTINE(crystal_snail_stop_spin) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: crystal_snail_stop_spin_begin(g); break;
    case 2u: crystal_snail_stop_spin_turn(g); break;
    case 4u: crystal_snail_stop_spin_end(g); break;
    default: break;
    }
}

ROUTINE(crystal_snail_stop_spin_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj16(g, SPIN_SPEED, 0x20u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

ROUTINE(crystal_snail_stop_spin_turn) {
    if (((obj16(g, SHELL_ANGLE) + 0x20u) & 0x1FFu) < 0x40u) {
        set_obj8(g, OBJ_STEP, 4u);
        clear_flags(g, FLAG_IN_SHELL);
        crystal_snail_show_body(g);
        set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
        if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 4u)) {
            start_anim(g, 9u);
        }
        return;
    }
    crystal_snail_draw_shell_spin(g);
}

ROUTINE(crystal_snail_stop_spin_end) {
    if (animation_done(g)) {
        crystal_snail_face_player(g);
        after_hit(g);
        return;
    }
    step_anim(g);
}

ROUTINE(crystal_snail_fall) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: crystal_snail_fall_begin(g); break;
    case 2u: crystal_snail_fall_air(g); break;
    case 4u: crystal_snail_fall_land(g); break;
    default: break;
    }
}

ROUTINE(crystal_snail_fall_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    start_anim(g, shell_off(g) ? 0x0Fu : 3u);
}

static void land(Game *g, uint8_t step, uint8_t animation) {
    set_obj8(g, OBJ_STEP, step);
    play_sound_here(g, 9u);
    start_anim(g, animation);
}

ROUTINE(crystal_snail_fall_air) {
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        land(g, 4u, shell_off(g) ? 0x0Du : 1u);
        return;
    }
    move_brake_both(g);
    clamp_fall(g);
}

ROUTINE(crystal_snail_fall_land) {
    if (animation_done(g)) {
        next_sub_state(g, 0u);
    }
    step_anim(g);
}

ROUTINE(crystal_snail_shoot) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, SHOTS_FIRED, 1);
        g->x = obj8(g, BLINK);
        start_anim(g, g->x == 0u ? 6u : 0x16u);
        crystal_snail_face_player(g);
        return;
    }
    uint8_t flags = obj8(g, OBJ_FRAME_FLAGS);
    if (flags & 0x40u) {
        play_sound_here(g, 0x42u);
        crystal_snail_fire_crystals(g);
    } else if (flags & 0x80u) {
        next_sub_state(g, 0u);
        return;
    }
    step_anim(g);
}

ROUTINE(crystal_snail_slow_time) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: crystal_snail_shell_load_spin(g); break;
    case 0x2u: crystal_snail_slow_time_speed_up(g); break;
    case 0x4u: crystal_snail_slow_time_spin(g); break;
    case 0x6u: crystal_snail_slow_time_come_out(g); break;
    case 0x8u: crystal_snail_slow_time_pose(g); break;
    case 0xAu: crystal_snail_slow_time_cast(g); break;
    default: break;
    }
}

ROUTINE(crystal_snail_slow_time_speed_up) {
    if (speed_up_spin(g, 0x40u)) {
        clear_flags(g, FLAG_SHELL_BACK);
        set_obj8(g, SNAIL_TIMER, (uint8_t)((random8(g) & 0x3Fu) + 0x3Cu));
    }
    crystal_snail_draw_shell_spin(g);
}

ROUTINE(crystal_snail_slow_time_spin) {
    if (count_down(g, SNAIL_TIMER)) {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, SHELL_ANGLE, 0u);
        set_obj8(g, SHELL_ANGLE + 1u, 0u);
        crystal_snail_draw_shell_spin(g);
        crystal_snail_draw_shell_spin(g);
    }
    crystal_snail_draw_shell_spin(g);
}

ROUTINE(crystal_snail_slow_time_come_out) {
    leave_shell(g);
    start_anim(g, 9u);
}

ROUTINE(crystal_snail_slow_time_pose) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_STEP, 0x0Au);
        play_sound_here(g, 0x70u);
        start_anim(g, 4u);
    }
    step_anim(g);
}

ROUTINE(crystal_snail_slow_time_cast) {
    if (animation_done(g)) {
        set_obj16(g, OBJ_SPAWN_FLAG, 0x0258u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_a8(g, 0x44u);
        sound_queue_centred_long(g);
        crystal_snail_spawn_slow_time_shot(g);
        after_hit(g);
        return;
    }
    step_anim(g);
}

ROUTINE(crystal_snail_lose_shell) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: crystal_snail_lose_shell_begin(g); break;
    case 0x2u: crystal_snail_lose_shell_drop(g); break;
    case 0x4u: crystal_snail_lose_shell_shake(g); break;
    case 0x6u: crystal_snail_lose_shell_slide(g); break;
    case 0x8u: crystal_snail_lose_shell_bounce(g); break;
    case 0xAu: crystal_snail_lose_shell_get_up(g); break;
    default: break;
    }
}

ROUTINE(crystal_snail_lose_shell_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_flags(g, FLAG_NO_SHELL);
    start_anim(g, 5u);
}

ROUTINE(crystal_snail_lose_shell_drop) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, SNAIL_TIMER, 0x5Au);
        set_a8(g, 0x5Au);
        spawn_shell_dust(g);
        return;
    }
    step_anim(g);
}

ROUTINE(crystal_snail_lose_shell_shake) {
    if (count_down(g, SNAIL_TIMER)) {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0x0400u : 0xFC00u);
        start_anim(g, 0x17u);
        drop_shell(g);
        return;
    }
    set_a8(g, obj8(g, SNAIL_TIMER) & 0x0Fu);
    if ((obj8(g, SNAIL_TIMER) & 0x0Fu) == 0u) {
        play_sound_here(g, 0x72u);
    }
}

ROUTINE(crystal_snail_lose_shell_slide) {
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_flags(g, FLAG_WALL_HIT);
        set_a8(g, 0x1Eu);
        start_shake_x(g);
        set_obj16(g, OBJ_X_SPEED, (obj16(g, OBJ_X_SPEED) & 0x8000u) ? 0x0100u : 0xFF00u);
        set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    }
    move_object_x(g);
}

ROUTINE(crystal_snail_lose_shell_bounce) {
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        land(g, 0x0Au, 0x0Du);
    }
    move_brake_both(g);
    clamp_fall(g);
}

ROUTINE(crystal_snail_lose_shell_get_up) {
    if (animation_done(g)) {
        go_to_shell(g);
        return;
    }
    step_anim(g);
}

ROUTINE(crystal_snail_jump_to_shell) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: crystal_snail_jump_to_shell_begin(g); break;
    case 2u: crystal_snail_jump_to_shell_push_off(g); break;
    case 4u: crystal_snail_jump_to_shell_air(g); break;
    case 6u: crystal_snail_jump_to_shell_land(g); break;
    default: break;
    }
}

ROUTINE(crystal_snail_jump_to_shell_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 0x0Eu);
    uint16_t away = (uint16_t)(shell_x(g) - obj16(g, OBJ_X));
    uint16_t sign = (away & 0x8000u) ? 0x8000u : 0u;
    set_ram16(g, 0x0000u, sign);
    uint16_t speed = (uint16_t)((away & 0xFFu) << 8);
    for (uint32_t i = 0u; i < 6u; i++) {
        speed = (uint16_t)((speed >> 1) | sign);
    }
    set_obj16(g, OBJ_X_SPEED, speed);
    set_obj16(g, OBJ_Y_SPEED, 0x0800u);
    face_shell(g);
}

ROUTINE(crystal_snail_jump_to_shell_push_off) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 0x0Fu);
    }
    step_anim(g);
}

ROUTINE(crystal_snail_jump_to_shell_air) {
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) {
        land(g, 6u, 0x0Du);
    }
    move_brake_both(g);
    clamp_fall(g);
}

static void take_shell_back(Game *g) {
    next_sub_state(g, 0x18u);
    clear_flags(g, FLAG_NO_SHELL);
    set_flags(g, FLAG_SHELL_BACK);
    start_anim(g, 0x0Bu);
    remove_shell(g);
}

ROUTINE(crystal_snail_jump_to_shell_land) {
    if (!animation_done(g)) {
        step_anim(g);
        return;
    }
    crystal_snail_check_shell_landed(g);
    if (!g->z) {
        crystal_snail_check_near_shell(g);
        if (!g->c) {
            take_shell_back(g);
            return;
        }
    }
    set_obj8(g, OBJ_STEP, 0u);
    if ((random8(g) & 3u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x16u);
    }
}

ROUTINE(crystal_snail_dash_to_shell) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: crystal_snail_dash_to_shell_begin(g); break;
    case 2u: crystal_snail_dash_to_shell_push_off(g); break;
    case 4u: crystal_snail_dash_to_shell_slide(g); break;
    default: break;
    }
}

ROUTINE(crystal_snail_dash_to_shell_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 0x11u);
    face_shell(g);
}

ROUTINE(crystal_snail_dash_to_shell_push_off) {
    if (animation_done(g)) {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0x0400u : 0xFC00u);
        start_anim(g, 0x12u);
    }
    step_anim(g);
}

ROUTINE(crystal_snail_dash_to_shell_slide) {
    if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 3u)) {
        crystal_snail_check_near_shell(g);
        if (g->c) {
            move_object_x(g);
            return;
        }
        crystal_snail_check_shell_landed(g);
        if (!g->z) {
            set_obj8(g, FACING, obj8(g, FACING) ^ FACING_RIGHT);
            next_sub_state(g, 0x18u);
            remove_shell(g);
            return;
        }
    }
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(crystal_snail_put_on_shell) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        clear_flags(g, FLAG_NO_SHELL);
        set_flags(g, FLAG_SHELL_BACK);
        start_anim(g, 0x0Bu);
        return;
    }
    if (animation_done(g)) {
        next_sub_state(g, 6u);
    }
    step_anim(g);
}

ROUTINE(crystal_snail_destroyed) {
    if (!(obj8(g, SNAIL_TIMER) & 0x80u)) {
        boss_explode(g);
        return;
    }
    set_a8(g, ram8(g, WRAM_STAGE));
    if (ram8(g, WRAM_STAGE) != 0x0Cu) {
        add_ram8(g, WRAM_STAGE_END, 1);
        set_ram8(g, WRAM_WEAPON_ENERGY, 0x40u);
        set_a8(g, 0x40u);
    } else {
        play_boss_music(g);
        set_ram8(g, WRAM_REMATCHES_WON, (uint8_t)(ram8(g, WRAM_REMATCHES_WON) | 0x20u));
        set_a8(g, 0x20u);
    }
    remove_object(g);
}

ROUTINE(crystal_snail_blink) {
    if (obj8(g, BLINK) == 0u) {
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, BODY_ATTR));
    if (ram8(g, WRAM_FRAME_COUNTER) & 2u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    if (count_down(g, BLINK)) {
        set_obj8(g, OBJ_ATTR, obj8(g, BODY_ATTR));
    }
}

ROUTINE(crystal_snail_slide_from_player) {
    if (obj8(g, OBJ_CONTACT) == 0u) {
        return;
    }
    add_obj8(g, OBJ_CONTACT, -1);
    g->x = ram16(g, WRAM_PLAYER_X);
    add_obj16(g, OBJ_X, g->x < obj16(g, OBJ_X) ? 1 : -1);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(crystal_snail_face_player) {
    g->x = ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X) ? FACING_RIGHT : 0u;
    set_obj8(g, FACING, (uint8_t)g->x);
}

static void send_shell(Game *g) {
    static const uint8_t setup[] = {
        0x00u, 0x18u, 0x00u, 0x00u, 0x18u, 0x00u, 0x00u, 0x30u, 0x00u, 0x00u,
        0x30u, 0x00u, 0x00u, 0x00u, 0x10u, 0x00u, 0x00u, 0x10u, 0x00u,
    };
    reg_write8(g, CX4_WINDOW, obj8(g, SHELL_ANGLE));
    reg_write8(g, CX4_WINDOW + 1u, obj8(g, SHELL_ANGLE + 1u));
    for (uint32_t i = 0u; i < 19u; i++) {
        reg_write8(g, CX4_WINDOW + 2u + i, setup[i]);
    }
    reg_write8(g, CX4_WINDOW + 0x16u, 0x10u);
    reg_write8(g, CX4_WINDOW + 0x17u, 0u);
}

ROUTINE(crystal_snail_draw_shell_spin) {
    load_frame_tiles_ram(g);
    send_shell(g);
    g->x = obj8(g, SPIN_PIECE);
    reg_write8(g, CX4_WINDOW + 0x15u, rom8(g, CRYSTAL_SNAIL_DRAW_SHELL_SPIN_DATA + g->x));
    set_a8(g, 7u);
    g->x = 1u;
    g->y = 0u;
    cx4_load_and_run(g);
    set_a8(g, (uint8_t)(obj8(g, SPIN_PIECE) + 3u));
    copy_cx4_picture(g);
    add_obj8(g, SPIN_PIECE, 1);
    set_a8(g, obj8(g, SPIN_PIECE));
    if (obj8(g, SPIN_PIECE) != 3u) {
        return;
    }
    set_obj8(g, SPIN_PIECE, 0u);
    boss_tiles(g);
    uint16_t angle = obj16(g, SHELL_ANGLE);
    set_ram16(g, 0x0000u, angle);
    set_obj16(g, SHELL_ANGLE, (uint16_t)((angle - obj16(g, SPIN_SPEED)) & 0x1FFu));
    set_a8(g, obj8(g, SHELL_ANGLE + 1u));
    if (obj8(g, SHELL_ANGLE + 1u) != ram8(g, 0x0001u)) {
        play_sound_here(g, 0x71u);
    }
}

ROUTINE(crystal_snail_set_tiles) {
    set_obj16(g, OBJ_TILE_SET, (uint16_t)CRYSTAL_SNAIL_SET_TILES_TILE_SET);
}

ROUTINE(crystal_snail_show_body) {
    set_obj8(g, OBJ_SPRITE_SET, 0x2Eu);
    start_anim(g, 8u);
    set_obj8(g, OBJ_TILE_BASE, obj8(g, BODY_TILE_BASE));
    set_a8(g, obj8(g, BODY_TILE_BASE));
    set_obj16(g, OBJ_HITBOX, (uint16_t)CRYSTAL_SNAIL_RUN_HITBOX_2);
}

ROUTINE(crystal_snail_fire_crystals) {
    set_ram8(g, 0x0000u, (uint8_t)((random8(g) & 3u) * 4u));
    for (int which = 2; which >= 0; which--) {
        find_enemy_shot_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t slot = g->x;
        bump_slot(g, slot);
        set_ram8(g, slot + OBJ_TYPE, 0x0Bu);
        set_ram8(g, slot + OBJ_ATTR, obj8(g, FACING));
        uint16_t offset = facing_right(g) ? 0x0025u : 0xFFDBu;
        set_ram16(g, slot + OBJ_X, (uint16_t)(offset + obj16(g, OBJ_X)));
        set_ram16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
        uint8_t at = (uint8_t)((uint8_t)which + ram8(g, 0x0000u));
        set_ram8(g, slot + OBJ_PARAM, rom8(g, CRYSTAL_SNAIL_FIRE_CRYSTALS_PARAM + at));
        g->y = (uint16_t)which;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(crystal_snail_update_slow_time) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        set_obj8(g, OBJ_SPAWN_FLAG, 1u);
        set_obj8(g, OBJ_SPAWN_FLAG + 1u, 0u);
    }
    uint16_t left = obj16(g, OBJ_SPAWN_FLAG);
    g->a = left;
    if (left == 0u) {
        return;
    }
    if ((left & 0x3Fu) == 0u) {
        g->a = 0x45u;
        sound_queue_centred_long(g);
    }
    add_obj16(g, OBJ_SPAWN_FLAG, -1);
    uint8_t freeze = obj16(g, OBJ_SPAWN_FLAG) != 0u && (ram8(g, WRAM_FRAME_COUNTER) & 1u) ? 1u : 0u;
    set_ram8(g, WRAM_FREEZE_PLAYER, freeze);
    set_ram8(g, WRAM_FREEZE_SHOTS, freeze);
}

ROUTINE(crystal_snail_spawn_slow_time_shot) {
    find_enemy_shot_slot(g);
    if (g->z) {
        bump_slot(g, g->x);
        set_ram8(g, g->x + OBJ_TYPE, 0x0Cu);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(crystal_snail_check_near_shell) {
    g->a = (uint16_t)(shell_x(g) - obj16(g, OBJ_X) + 0x10u);
    g->c = g->a >= 0x20u;
    g->x = shell_slot(g) & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(crystal_snail_check_wall_damage) {
    uint8_t flags = obj8(g, SNAIL_FLAGS);
    set_a8(g, flags);
    g->z = !(flags & FLAG_WALL_HIT);
    g->n = (flags & 0x80u) != 0u;
    if (g->z) {
        return;
    }
    clear_flags(g, FLAG_WALL_HIT);
    uint8_t health = (uint8_t)(obj8(g, OBJ_HEALTH) - 2u);
    set_obj8(g, OBJ_HEALTH, health);
    set_a8(g, health);
    g->n = false;
    if (health != 0u && !(health & 0x80u)) {
        return;
    }
    if (health != 0u) {
        set_obj8(g, OBJ_HEALTH, 0u);
    }
    set_a8(g, 0xFFu);
    g->n = true;
}

ROUTINE(crystal_snail_check_shell_landed) {
    uint8_t touch = mem8(g, 0x060000u + shell_slot(g) + OBJ_TERRAIN_TOUCH);
    set_a8(g, touch);
    g->x = shell_slot(g) & 0xFFu;
    g->y &= 0xFFu;
    g->z = !(touch & 4u);
}
