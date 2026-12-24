#include "helpers.h"

#define BASE_ATTR 0x33u
#define SLASHES_LEFT 0x34u
#define PAUSE_TIME 0x35u
#define SLASH_HEIGHT 0x36u
#define FLASH_TIME 0x37u
#define WAVE_ALIVE 0x38u
#define JUMP_EFFECT 0x3Au
#define GLOW_STEP 0x3Cu
#define DARKEN 0x3Du
#define LOAD_WAIT 0x3Eu
#define SCANS_DONE 0x3Fu
#define DEATH_WAIT 0x34u
#define EXPLODE_LEFT 0x35u
#define EXPLODE_ROUND 0x36u
#define SCAN_BUSY WRAM_SCENE_VARS + 5u
#define UPGRADE_LEVEL WRAM_SCENE_VARS + 6u
#define SAVED_CAMERA_MIN_Y WRAM_BOSS_VARS + 68u
#define SAVED_CAMERA_MAX_Y WRAM_BOSS_VARS + 70u
#define CURTAIN_LEFT WRAM_BOSS_VARS + 72u
#define CURTAIN_RIGHT WRAM_BOSS_VARS + 73u
#define OBJ_WINDOW_LOGIC_COPY 0x1FABu
#define WOBJLOG 0x212Bu
#define WH0 0x2126u
#define WH1 0x2127u
#define WH2 0x2128u
#define WH3 0x2129u
#define TMW 0x212Eu
#define MIRROR 0x40u
#define SCAN_COLOURS 0x05BD00u
#define SHOT_KIND 0x37u
#define WAVE_OWNER 0x38u

static void go_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static void go_sub_state(Game *g, uint8_t sub_state) {
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static void set_hitbox(Game *g, uint32_t hitbox) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)hitbox);
}

static bool odd_frame(const Game *g) {
    return (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
}

static bool mirrored(const Game *g) {
    return (obj8(g, OBJ_ATTR) & MIRROR) != 0u;
}

static bool animation_done(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static void pick(Game *g, uint8_t choice) {
    g->x = choice;
}

static uint8_t roll(Game *g) {
    return (uint8_t)(random8(g) & 0x0Fu);
}

static void commit_choice(Game *g) {
    go_sub_state(g, (uint8_t)g->x);
}

static void slash_smoke(Game *g, uint8_t place) {
    g->x = place;
    spawn_raider_killer_slash_smoke(g);
}

static void slash_shot(Game *g, uint8_t kind) {
    set_a8(g, kind);
    spawn_raider_killer_shot(g);
}

static void dust_of_kind(Game *g, uint8_t kind, uint8_t place) {
    set_a8(g, kind);
    g->x = place;
    spawn_raider_killer_dust_kind(g);
}

static void dust(Game *g, uint8_t place) {
    g->x = place;
    spawn_raider_killer_dust(g);
}

static bool wave_wanted(const Game *g) {
    return ram8(g, UPGRADE_LEVEL) >= 3u && obj8(g, WAVE_ALIVE) == 0u
        && ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL) != 0u;
}

static void rise(Game *g) {
    step_anim(g);
    move_fall(g);
    collide_terrain(g);
}

static bool falling(const Game *g) {
    return (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) != 0u;
}

static bool on_floor(const Game *g) {
    return (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) != 0u;
}

ROUTINE(update_raider_killer) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: raider_killer_enter(g); break;
    case 2u: raider_killer_fight(g); break;
    case 4u: raider_killer_die(g); break;
    default: break;
    }
}

ROUTINE(raider_killer_enter) {
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: raider_killer_lock_camera(g); break;
    case 2u: raider_killer_load(g); break;
    case 4u: raider_killer_appear(g); break;
    case 6u: raider_killer_upgrade(g); break;
    case 8u: raider_killer_enter_done(g); break;
    default: break;
    }
}

ROUTINE(raider_killer_lock_camera) {
    if (obj8(g, OBJ_STEP) == 0u) {
        player_enter_door(g);
        clear_shots(g);
        set_ram16(g, SAVED_CAMERA_MIN_Y, ram16(g, WRAM_CAMERA_TARGET_MIN_Y));
        set_ram16(g, SAVED_CAMERA_MAX_Y, ram16(g, WRAM_CAMERA_TARGET_MAX_Y));
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x1600u);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x1600u);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0510u);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0510u);
        set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1u);
        go_step(g, 1u);
        return;
    }
    if (ram16(g, WRAM_CAMERA_X) >= 0x1600u) {
        set_obj8(g, LOAD_WAIT, 0x1Eu);
        go_sub_state(g, 2u);
    }
}

ROUTINE(raider_killer_load) {
    add_obj8(g, LOAD_WAIT, -1);
    if (obj8(g, LOAD_WAIT) != 0u) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, BASE_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_HEALTH, 0x20u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_WEAKNESS, 0x16u);
    set_obj8(g, FLASH_TIME, 0u);
    set_obj8(g, WAVE_ALIVE, 0u);
    start_anim(g, 0u);
    go_sub_state(g, 4u);
}

ROUTINE(raider_killer_appear) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: raider_killer_appear_start(g); break;
    case 2u: raider_killer_appear_widen(g); break;
    case 4u: raider_killer_appear_fade(g); break;
    default: break;
    }
}

ROUTINE(raider_killer_appear_start) {
    set_ram8(g, WRAM_WINDOW_MAIN, 0x10u);
    reg_write8(g, TMW, 0x10u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0x0Fu);
    set_ram8(g, OBJ_WINDOW_LOGIC_COPY, 1u);
    reg_write8(g, WOBJLOG, 1u);
    reg_write8(g, WH2, 0u);
    reg_write8(g, WH3, 0x88u);
    reg_write8(g, WH0, 0xB8u);
    reg_write8(g, WH1, 0xB8u);
    set_ram8(g, CURTAIN_LEFT, 0xB8u);
    set_ram8(g, CURTAIN_RIGHT, 0xB8u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x10u);
    set_ram8(g, WRAM_BG3_MAP, 0x0Au);
    set_obj8(g, GLOW_STEP, 0x14u);
    raider_killer_cycle_glow(g);
    play_sound_here(g, 0x79u);
    go_step(g, 2u);
}

ROUTINE(raider_killer_appear_widen) {
    if (odd_frame(g)) {
        raider_killer_cycle_glow(g);
        uint8_t left = (uint8_t)(ram8(g, CURTAIN_LEFT) - 1u);
        set_ram8(g, CURTAIN_LEFT, left);
        reg_write8(g, WH0, left);
        uint8_t right = (uint8_t)(ram8(g, CURTAIN_RIGHT) + 1u);
        set_ram8(g, CURTAIN_RIGHT, right);
        reg_write8(g, WH1, right);
        if (right == 0xE0u) {
            set_obj8(g, DARKEN, 0u);
            go_step(g, 4u);
        }
    }
    draw_on_screen(g);
}

ROUTINE(raider_killer_appear_fade) {
    if (odd_frame(g)) {
        raider_killer_cycle_glow(g);
        raider_killer_darken_glow(g);
        add_obj8(g, DARKEN, 1);
        if (obj8(g, DARKEN) == 0x20u) {
            set_obj8(g, SCANS_DONE, 0u);
            set_obj8(g, GLOW_STEP, 0x14u);
            set_obj8(g, DARKEN, 0x1Fu);
            go_sub_state(g, 6u);
        }
    }
    draw_on_screen(g);
}

ROUTINE(raider_killer_upgrade) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: raider_killer_upgrade_next(g); break;
    case 2u: raider_killer_upgrade_wait(g); break;
    case 4u: raider_killer_upgrade_brighten(g); break;
    case 6u: raider_killer_upgrade_recolour(g); break;
    case 8u: raider_killer_upgrade_dim(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(raider_killer_upgrade_next) {
    if (ram8(g, UPGRADE_LEVEL) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        return;
    }
    set_ram8(g, SCAN_BUSY, 0u);
    find_enemy_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x43u);
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    go_step(g, 2u);
}

ROUTINE(raider_killer_upgrade_wait) {
    if (ram8(g, SCAN_BUSY) == 0u) {
        set_ram8(g, WRAM_COLOUR_SELECT, 0u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x10u);
        set_obj8(g, GLOW_STEP, 0x14u);
        set_obj8(g, DARKEN, 0x1Fu);
        play_sound_here(g, 0x79u);
        go_step(g, 4u);
    }
}

ROUTINE(raider_killer_upgrade_brighten) {
    if (odd_frame(g)) {
        raider_killer_cycle_glow(g);
        raider_killer_darken_glow(g);
        add_obj8(g, DARKEN, -1);
        if ((obj8(g, DARKEN) & 0x80u) != 0u) {
            go_step(g, 6u);
        }
    }
}

ROUTINE(raider_killer_upgrade_recolour) {
    uint8_t colour = (uint8_t)((obj8(g, OBJ_ATTR) & 0x0Eu) << 4);
    uint8_t from = rom8(g, RAIDER_KILLER_UPGRADE_RECOLOUR_DATA + (uint8_t)(obj8(g, SCANS_DONE) + 1u));
    for (int left = 0x20; left != 0; left--) {
        set_ram8(g, WRAM_PALETTE + 256u + colour, mem8(g, SCAN_COLOURS + from));
        from = (uint8_t)(from + 1u);
        colour = (uint8_t)(colour + 1u);
    }
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    set_obj8(g, GLOW_STEP, 0x14u);
    set_obj8(g, DARKEN, 0u);
    go_step(g, 8u);
}

ROUTINE(raider_killer_upgrade_dim) {
    if (!odd_frame(g)) {
        return;
    }
    raider_killer_cycle_glow(g);
    raider_killer_darken_glow(g);
    add_obj8(g, DARKEN, 1);
    if (obj8(g, DARKEN) != 0x20u) {
        return;
    }
    add_obj8(g, SCANS_DONE, 1);
    go_step(g, 0u);
    if (obj8(g, SCANS_DONE) == ram8(g, UPGRADE_LEVEL)) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
}

ROUTINE(raider_killer_enter_done) {
    set_ram8(g, WRAM_WINDOW_OBJ, 0u);
    reg_write8(g, TMW, 0u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0u);
    reg_write8(g, WOBJLOG, 0u);
    set_ram8(g, OBJ_WINDOW_LOGIC_COPY, 0u);
    reg_write8(g, WH0, 0u);
    reg_write8(g, WH2, 0u);
    reg_write8(g, WH1, 0xFFu);
    reg_write8(g, WH3, 0xFFu);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    player_leave_door(g);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    go_sub_state(g, 0u);
    draw_on_screen(g);
}

ROUTINE(raider_killer_fight) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, BASE_ATTR)));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: raider_killer_choose(g); break;
    case 2u: raider_killer_slash(g); break;
    case 4u: raider_killer_jump(g); break;
    case 6u: raider_killer_jump_slash(g); break;
    case 8u: raider_killer_wave(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            play_sound_here(g, 0x21u);
            set_obj8(g, OBJ_STATE, 4u);
            go_sub_state(g, 0u);
            return;
        }
        play_sound_here(g, 0x21u);
        set_obj8(g, FLASH_TIME, 0x1Eu);
        set_obj8(g, OBJ_WEAKNESS, 0x05u);
    }
    if (obj8(g, FLASH_TIME) != 0u) {
        add_obj8(g, FLASH_TIME, -1);
        if (obj8(g, FLASH_TIME) == 0u) {
            set_obj8(g, OBJ_WEAKNESS, 0x16u);
        }
        if ((ram8(g, WRAM_FRAME_COUNTER) & 0x02u) != 0u) {
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        }
    }
    draw_on_screen(g);
}

ROUTINE(raider_killer_choose) {
    set_hitbox(g, RAIDER_KILLER_CHOOSE_HITBOX);
    g->x = (uint8_t)(ram8(g, UPGRADE_LEVEL) * 2u);
    switch (g->x) {
    case 0u:
    case 2u: raider_killer_choose_level_0(g); break;
    case 4u: raider_killer_choose_level_2(g); break;
    case 6u: raider_killer_choose_level_3(g); break;
    default: break;
    }
    commit_choice(g);
}

ROUTINE(raider_killer_choose_level_0) {
    pick(g, roll(g) < 0x0Au ? 6u : 2u);
}

ROUTINE(raider_killer_choose_level_2) {
    uint8_t chance = roll(g);
    pick(g, chance < 0x06u ? 4u : chance < 0x0Du ? 6u : 2u);
}

ROUTINE(raider_killer_choose_level_3) {
    uint8_t chance = roll(g);
    if (chance >= 0x0Du) {
        pick(g, 2u);
        return;
    }
    pick(g, chance < 0x04u ? 8u : chance < 0x08u ? 4u : 6u);
    commit_choice(g);
}

ROUTINE(raider_killer_slash) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: raider_killer_slash_start(g); break;
    case 2u: raider_killer_slash_ready(g); break;
    case 4u: raider_killer_slash_swing(g); break;
    case 6u: raider_killer_slash_pause(g); break;
    default: break;
    }
}

ROUTINE(raider_killer_slash_start) {
    uint8_t chance = (uint8_t)(random8(g) & 0x07u);
    set_obj8(g, SLASHES_LEFT, rom8(g, RAIDER_KILLER_SLASH_START_DATA + chance));
    raider_killer_slash_ready(g);
}

ROUTINE(raider_killer_slash_ready) {
    face_player(g);
    set_obj8(g, SLASH_HEIGHT, 1u);
    uint8_t animation = 8u;
    if (ram8(g, UPGRADE_LEVEL) != 0u) {
        uint8_t chance = roll(g);
        set_obj8(g, SLASH_HEIGHT, 0u);
        animation = 7u;
        if (chance < 0x09u) {
            set_obj8(g, SLASH_HEIGHT, 1u);
            animation = 8u;
        }
    }
    g->x = animation;
    start_anim(g, animation);
    set_obj8(g, PAUSE_TIME, 0x14u);
    go_step(g, 4u);
}

ROUTINE(raider_killer_slash_swing) {
    step_anim(g);
    if (animation_done(g)) {
        go_step(g, 6u);
        return;
    }
    if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        return;
    }
    play_sound_here(g, 0x77u);
    slash_smoke(g, obj8(g, SLASH_HEIGHT) != 0u ? 0x1Cu : 0x18u);
    g->x = obj8(g, SLASH_HEIGHT);
    slash_shot(g, g->x != 0u ? 6u : 0u);
}

ROUTINE(raider_killer_slash_pause) {
    face_player(g);
    add_obj8(g, PAUSE_TIME, -1);
    if (obj8(g, PAUSE_TIME) == 0u) {
        add_obj8(g, SLASHES_LEFT, -1);
        if (obj8(g, SLASHES_LEFT) == 0u) {
            go_sub_state(g, 0u);
        } else {
            go_step(g, 2u);
        }
        return;
    }
    if (wave_wanted(g)) {
        go_sub_state(g, 8u);
    }
}

ROUTINE(raider_killer_jump) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: raider_killer_crouch(g); break;
    case 2u: raider_killer_leap(g); break;
    case 4u: raider_killer_jump_rise(g); break;
    case 6u: raider_killer_jump_fall(g); break;
    case 8u: raider_killer_land(g); break;
    default: break;
    }
}

ROUTINE(raider_killer_crouch) {
    face_player(g);
    start_anim(g, 1u);
    go_step(g, 2u);
}

ROUTINE(raider_killer_leap) {
    step_anim(g);
    if (!animation_done(g)) {
        return;
    }
    bool high = obj8(g, OBJ_SUB_STATE) == 4u;
    uint16_t across = high ? 0x0300u : 0x01C0u;
    set_obj8(g, OBJ_Y_ACCEL, high ? 0x40u : 0x30u);
    set_obj16(g, OBJ_Y_SPEED, high ? 0x0580u : 0x0600u);
    set_obj16(g, OBJ_X_SPEED, mirrored(g) ? across : (uint16_t)(0u - across));
    set_hitbox(g, RAIDER_KILLER_LEAP_HITBOX);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_X_ACCEL, 0u);
    start_anim(g, 2u);
    go_step(g, 4u);
    set_a8(g, 0x1Du);
    spawn_raider_killer_jump_effect(g);
}

ROUTINE(raider_killer_jump_rise) {
    rise(g);
    if (!falling(g)) {
        return;
    }
    start_anim(g, 3u);
    set_hitbox(g, RAIDER_KILLER_JUMP_RISE_HITBOX);
    go_step(g, 6u);
    end_raider_killer_jump_effect(g);
}

ROUTINE(raider_killer_jump_fall) {
    rise(g);
    if (!on_floor(g)) {
        return;
    }
    start_anim(g, 4u);
    play_sound_here(g, 0x33u);
    spawn_raider_killer_landing_dust(g);
    set_hitbox(g, RAIDER_KILLER_CHOOSE_HITBOX);
    go_step(g, 8u);
}

ROUTINE(raider_killer_land) {
    step_anim(g);
    if (!animation_done(g)) {
        return;
    }
    face_player(g);
    go_sub_state(g, wave_wanted(g) ? 8u : 2u);
}

ROUTINE(raider_killer_jump_slash) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: raider_killer_crouch(g); break;
    case 0x2u: raider_killer_leap(g); break;
    case 0x4u: raider_killer_jump_slash_rise(g); break;
    case 0x6u: raider_killer_jump_slash_swing(g); break;
    case 0x8u: raider_killer_jump_slash_fall(g); break;
    case 0xAu: raider_killer_land(g); break;
    default: break;
    }
}

ROUTINE(raider_killer_jump_slash_rise) {
    rise(g);
    if (!falling(g)) {
        return;
    }
    start_anim(g, 5u);
    set_hitbox(g, RAIDER_KILLER_JUMP_SLASH_RISE_HITBOX);
    go_step(g, 6u);
}

ROUTINE(raider_killer_jump_slash_swing) {
    step_anim(g);
    if (animation_done(g)) {
        start_anim(g, 3u);
        set_hitbox(g, RAIDER_KILLER_JUMP_RISE_HITBOX);
        go_step(g, 8u);
        end_raider_killer_jump_effect(g);
        return;
    }
    if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        return;
    }
    play_sound_here(g, 0x76u);
    slash_smoke(g, 0x20u);
    slash_smoke(g, 0x24u);
    slash_shot(g, 0x0Cu);
}

ROUTINE(raider_killer_jump_slash_fall) {
    rise(g);
    if (!on_floor(g)) {
        return;
    }
    start_anim(g, 4u);
    spawn_raider_killer_landing_dust(g);
    play_sound_here(g, 0x33u);
    set_hitbox(g, RAIDER_KILLER_CHOOSE_HITBOX);
    go_step(g, 0x0Au);
}

ROUTINE(raider_killer_wave) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: raider_killer_wave_start(g); break;
    case 2u: raider_killer_wave_fire(g); break;
    default: break;
    }
}

ROUTINE(raider_killer_wave_start) {
    if (obj8(g, WAVE_ALIVE) == 0u) {
        uint16_t across = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X));
        if (mirrored(g) ? across < 0x00C8u : across >= 0x0030u) {
            start_anim(g, 9u);
            go_step(g, 2u);
            return;
        }
    }
    go_sub_state(g, 0u);
}

ROUTINE(raider_killer_wave_fire) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        return;
    }
    if (animation_done(g)) {
        go_sub_state(g, 0u);
        return;
    }
    play_sound_here(g, 0x78u);
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t shot = g->x;
        set_obj8(g, WAVE_ALIVE, 1u);
        add_ram8(g, shot + OBJ_ACTIVE, 1);
        set_ram8(g, shot + OBJ_TYPE, 0x15u);
        set_ram8(g, shot + OBJ_PARAM, 6u);
        set_ram8(g, shot + OBJ_X_SUB, 0u);
        set_ram8(g, shot + OBJ_Y_SUB, 0u);
        set_ram8(g, shot + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & MIRROR));
        set_ram16(g, shot + OBJ_X, (uint16_t)((mirrored(g) ? 0x001Cu : 0xFFE4u) + obj16(g, OBJ_X)));
        set_ram16(g, shot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) - 8u));
        set_ram16(g, shot + WAVE_OWNER, g->dp);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void explode_around(Game *g) {
    set_ram16(g, 0x0000u, 0xFFE9u);
    set_ram16(g, 0x0002u, 0xFFE7u);
    set_ram16(g, 0x0004u, 0x002Cu);
    set_ram16(g, 0x0006u, 0x0030u);
    set_ram8(g, 0x0008u, 3u);
    spawn_random_explosions(g);
}

static void fly_apart(Game *g) {
    spawn_explosion(g);
    set_a8(g, 1u);
    drop_random_item(g);
    for (int piece = 0x0C; piece >= 0; piece--) {
        set_a8(g, rom8(g, RAIDER_KILLER_DIE_DATA + (uint32_t)piece));
        g->x = (uint8_t)piece;
        spawn_fragment_2b(g);
    }
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x1B00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, SAVED_CAMERA_MIN_Y));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, SAVED_CAMERA_MAX_Y));
    remove_object(g);
}

ROUTINE(raider_killer_die) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        end_raider_killer_jump_effect(g);
        set_obj8(g, DEATH_WAIT, 0x3Cu);
        set_obj8(g, EXPLODE_LEFT, 7u);
        set_obj8(g, EXPLODE_ROUND, 7u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        return;
    }
    add_obj8(g, DEATH_WAIT, -1);
    if (obj8(g, DEATH_WAIT) == 0u) {
        uint8_t round = (uint8_t)(obj8(g, EXPLODE_ROUND) - 2u);
        if ((round & 0x80u) != 0u) {
            fly_apart(g);
            return;
        }
        set_obj8(g, EXPLODE_LEFT, round);
        set_obj8(g, EXPLODE_ROUND, round);
        set_obj8(g, DEATH_WAIT, 0x3Cu);
    }
    explode_around(g);
    add_obj8(g, EXPLODE_LEFT, -1);
    if ((obj8(g, EXPLODE_LEFT) & 0x80u) == 0u) {
        draw_on_screen(g);
        return;
    }
    set_obj8(g, EXPLODE_LEFT, obj8(g, EXPLODE_ROUND));
}

ROUTINE(raider_killer_cycle_glow) {
    uint8_t at = obj8(g, GLOW_STEP);
    set_ram8(g, WRAM_FIXED_BLUE, rom8(g, RAIDER_KILLER_CYCLE_GLOW_FIXED_BLUE + at));
    at = (uint8_t)(at - 1u);
    set_ram8(g, WRAM_FIXED_GREEN, rom8(g, RAIDER_KILLER_CYCLE_GLOW_FIXED_BLUE + at));
    at = (uint8_t)(at - 1u);
    set_ram8(g, WRAM_FIXED_RED, rom8(g, RAIDER_KILLER_CYCLE_GLOW_FIXED_BLUE + at));
    at = (uint8_t)(at - 1u);
    if ((at & 0x80u) != 0u) {
        at = 0x14u;
    }
    g->x = at;
    set_obj8(g, GLOW_STEP, at);
}

ROUTINE(raider_killer_darken_glow) {
    for (int channel = 2; channel >= 0; channel--) {
        uint32_t at = WRAM_FIXED_RED + (uint32_t)channel;
        uint8_t dimmed = (uint8_t)(ram8(g, at) - obj8(g, DARKEN));
        set_ram8(g, at, (dimmed & 0x80u) != 0u ? 0u : dimmed);
    }
    g->x = 0xFFu;
}

ROUTINE(spawn_raider_killer_shot) {
    uint8_t kind = (uint8_t)g->a;
    set_ram16(g, 0x0000u, kind);
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t shot = g->x;
        add_ram8(g, shot + OBJ_ACTIVE, 1);
        set_ram8(g, shot + OBJ_TYPE, 0x15u);
        set_ram8(g, shot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram8(g, shot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_ram8(g, shot + OBJ_PARAM, rom8(g, SPAWN_RAIDER_KILLER_SHOT_PARAM + kind));
        set_ram8(g, shot + SHOT_KIND, rom8(g, SPAWN_RAIDER_KILLER_SHOT_DATA + kind));
        set_ram8(g, shot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        uint16_t ahead = rom16(g, SPAWN_RAIDER_KILLER_SHOT_DATA_2 + kind);
        if (!mirrored(g)) {
            ahead = (uint16_t)(0u - ahead);
        }
        set_ram16(g, shot + OBJ_X, (uint16_t)(ahead + obj16(g, OBJ_X)));
        set_ram16(g, shot + OBJ_Y, (uint16_t)(rom16(g, SPAWN_RAIDER_KILLER_SHOT_DATA_3 + kind) + obj16(g, OBJ_Y)));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_raider_killer_jump_effect) {
    uint8_t kind = (uint8_t)g->a;
    set_ram8(g, 0x0000u, kind);
    find_effect_slot(g);
    if (g->z) {
        uint16_t effect = g->x;
        set_obj16(g, JUMP_EFFECT, effect);
        add_ram8(g, effect + OBJ_ACTIVE, 1);
        set_ram8(g, effect + OBJ_TYPE, 0x10u);
        set_ram8(g, effect + OBJ_PARAM, kind);
        set_ram8(g, effect + OBJ_SUB_STATE, 0x16u);
        set_ram8(g, effect + OBJ_STEP, 0u);
        set_ram8(g, effect + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, effect + OBJ_SPAWN_FLAG, g->dp);
        copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(end_raider_killer_jump_effect) {
    uint16_t effect = obj16(g, JUMP_EFFECT);
    if (effect != 0u && ram8(g, effect) != 0u && ram8(g, (uint16_t)(effect + OBJ_TYPE)) == 0x10u) {
        set_ram8(g, (uint16_t)(effect + OBJ_STEP), 1u);
        set_obj16(g, JUMP_EFFECT, 0u);
    }
    g->x = (uint8_t)effect;
}

ROUTINE(spawn_raider_killer_landing_dust) {
    dust_of_kind(g, 0x1Eu, 0x10u);
    dust_of_kind(g, 0x1Eu, 0x14u);
    dust(g, 0x00u);
    dust(g, 0x04u);
    dust(g, 0x08u);
    dust(g, 0x0Cu);
}

ROUTINE(spawn_raider_killer_dust) {
    set_a8(g, 0x14u);
    spawn_raider_killer_dust_kind(g);
}

ROUTINE(spawn_raider_killer_dust_kind) {
    spawn_raider_killer_particle(g);
    if (g->z) {
        set_ram16(g, g->x + OBJ_X_SPEED, 0u);
        set_ram16(g, g->x + OBJ_Y_SPEED, 0x0100u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_raider_killer_slash_smoke) {
    set_a8(g, 0x1Eu);
    spawn_raider_killer_particle(g);
    if (g->z) {
        set_ram16(g, g->x + OBJ_X_SPEED, mirrored(g) ? 0xFF80u : 0x0080u);
        set_ram16(g, g->x + OBJ_Y_SPEED, 0x0080u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_raider_killer_particle) {
    uint8_t kind = (uint8_t)g->a;
    uint8_t place = (uint8_t)g->x;
    set_ram8(g, 0x0000u, kind);
    set_ram16(g, 0x0002u, place);
    find_effect_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        return;
    }
    uint16_t effect = g->x;
    add_ram8(g, effect + OBJ_ACTIVE, 1);
    set_ram8(g, effect + OBJ_TYPE, 0x10u);
    set_ram8(g, effect + OBJ_PARAM, kind);
    set_ram8(g, effect + OBJ_SUB_STATE, 0x10u);
    set_ram8(g, effect + OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xF0u) | 0x04u));
    uint16_t ahead = rom16(g, SPAWN_RAIDER_KILLER_PARTICLE_DATA + place);
    if (!mirrored(g)) {
        ahead = (uint16_t)(0u - ahead);
    }
    set_ram16(g, effect + OBJ_X, (uint16_t)(ahead + obj16(g, OBJ_X)));
    g->a = (uint16_t)(rom16(g, SPAWN_RAIDER_KILLER_PARTICLE_DATA_2 + place) + obj16(g, OBJ_Y));
    set_ram16(g, effect + OBJ_Y, g->a);
    g->z = true;
}
