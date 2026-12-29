#include "helpers.h"

#define TIMER 0x34u
#define BASE_ATTR 0x33u
#define COUNTER 0x35u
#define DASHING 0x36u
#define FLASH_TIMER 0x37u
#define PLAYER_ZONE 0x38u
#define LOADING_FLAG 0x0040u
#define IMAGE_STATE (WRAM_SCENE_VARS + 13u)
#define ROOM_MIDDLE_X 0x0E80u
#define MIRROR 0x40u
#define HITBOXES 0xDC2Du

static void sound(Game *g, uint8_t number) {
    play_sound_here(g, number);
}

static void hitbox(Game *g, uint8_t offset) {
    set_a8(g, offset);
    sigma_set_hitbox(g);
}

static void next_step(Game *g, uint8_t step) {
    set_a8(g, step);
    set_obj8(g, OBJ_STEP, step);
}

static void go_sub_state(Game *g, uint8_t sub_state) {
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static bool timer_ran_out(Game *g) {
    add_obj8(g, TIMER, -1);
    return obj8(g, TIMER) == 0u;
}

static bool animation_ended(Game *g) {
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    return obj8(g, OBJ_FRAME_FLAGS) >= 0x80u;
}

ROUTINE(sigma_spawn_shot) {
    set_ram8(g, 0x0000u, (uint8_t)g->a);
    set_ram8(g, 0x0001u, (uint8_t)g->x);
    set_ram8(g, 0x0002u, (uint8_t)g->y);
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t shot = g->x;
        add_ram8(g, shot + OBJ_ACTIVE, 1);
        set_ram8(g, shot + OBJ_TYPE, ram8(g, 0x0000u));
        set_ram8(g, shot + OBJ_PARAM, ram8(g, 0x0001u));
        set_ram8(g, shot + 0x37u, ram8(g, 0x0002u));
        set_ram8(g, shot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram8(g, shot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_ram8(g, shot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, shot + OBJ_X, obj16(g, OBJ_X));
        g->a = obj16(g, OBJ_Y);
        set_ram16(g, shot + OBJ_Y, g->a);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void spawn_shot(Game *g, uint8_t type, uint8_t param, uint8_t variant) {
    set_a8(g, type);
    g->x = param;
    g->y = variant;
    sigma_spawn_shot(g);
}

static void clear_fixed_colour(Game *g) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
}

static void fill_fixed_colour(Game *g, uint8_t value) {
    set_ram8(g, WRAM_FIXED_RED, value);
    set_ram8(g, WRAM_FIXED_GREEN, value);
    set_ram8(g, WRAM_FIXED_BLUE, value);
}

static void load_sprites(Game *g, uint8_t section) {
    set_a8(g, section);
    set_ram8(g, WRAM_SECTION_DATA, section);
}

ROUTINE(update_sigma) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sigma_enter(g); break;
    case 2u: sigma_fight(g); break;
    case 4u: sigma_dying(g); break;
    case 6u: sigma_spawn_face(g); break;
    default: break;
    }
}

ROUTINE(sigma_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sigma_load(g); break;
    case 2u: sigma_enter_room(g); break;
    case 4u: sigma_gather(g); break;
    case 6u: sigma_enter_talk(g); break;
    case 8u: sigma_draw_claws(g); break;
    default: break;
    }
}

ROUTINE(sigma_load) {
    set_a8(g, obj8(g, OBJ_STEP));
    if (obj8(g, OBJ_STEP) == 0u) {
        player_enter_door(g);
        load_sprites(g, 0x0Fu);
        add_obj8(g, OBJ_STEP, 1);
        start_load_section_sprites_long(g);
        return;
    }
    set_a8(g, ram8(g, LOADING_FLAG));
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, BASE_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0x1Bu);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, DASHING, 0u);
    set_obj8(g, FLASH_TIMER, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_a8(g, 2u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(sigma_enter_room) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: sigma_enter_room_start(g); break;
    case 0x2u: sigma_enter_wait_player_land(g); break;
    case 0x4u: sigma_enter_wait(g); break;
    case 0x6u: sigma_enter_wait_player_walk(g); break;
    case 0x8u: sigma_lights_wait(g); break;
    case 0xAu: sigma_lights_on(g); break;
    default: break;
    }
}

ROUTINE(sigma_enter_room_start) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t effect = g->x;
        add_ram8(g, effect + OBJ_ACTIVE, 1);
        set_ram8(g, effect + OBJ_TYPE, 0x33u);
        set_ram8(g, effect + OBJ_PARAM, 0x3Bu);
        set_ram16(g, effect + OBJ_X, ROOM_MIDDLE_X);
        g->a = 0x0D00u;
        set_ram16(g, effect + OBJ_Y, 0x0D00u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    sigma_lights_off_palette(g);
    next_step(g, 2u);
}

ROUTINE(sigma_enter_wait_player_land) {
    set_a8(g, ram8(g, WRAM_PLAYER_TERRAIN_TOUCH));
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) == 0u) {
        return;
    }
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0D00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0D00u);
    set_obj16(g, OBJ_X, 0x0EC0u);
    set_obj16(g, OBJ_Y, 0x0D9Fu);
    g->a = 0x0D0Au;
    change_blocks(g);
    set_obj8(g, TIMER, 0x1Eu);
    next_step(g, 4u);
}

ROUTINE(sigma_enter_wait) {
    set_a8(g, obj8(g, TIMER));
    if (obj8(g, TIMER) != 0u) {
        set_a8(g, (uint8_t)(obj8(g, TIMER) - 1u));
        add_obj8(g, TIMER, -1);
        return;
    }
    set_a8(g, ram8(g, WRAM_PLAYER_TERRAIN_TOUCH));
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) != 0u) {
        force_scene_walk(g);
        next_step(g, 6u);
    }
}

ROUTINE(sigma_enter_wait_player_walk) {
    set_a8(g, ram8(g, WRAM_PLAYER_STEP));
    if (ram8(g, WRAM_PLAYER_STEP) == 8u) {
        set_obj8(g, TIMER, 0x1Eu);
        next_step(g, 8u);
    }
}

ROUTINE(sigma_lights_wait) {
    if (timer_ran_out(g)) {
        set_obj8(g, TIMER, 0x0Fu);
        set_obj8(g, COUNTER, 0u);
        next_step(g, 0x0Au);
    }
}

ROUTINE(sigma_lights_on) {
    if (!timer_ran_out(g)) {
        return;
    }
    set_obj8(g, TIMER, 0x0Fu);
    sigma_lights_palette(g);
    uint8_t shade = (uint8_t)(obj8(g, COUNTER) + 0x20u);
    set_a8(g, shade);
    set_obj8(g, COUNTER, shade);
    if (shade == 0xA0u) {
        go_sub_state(g, 4u);
    }
}

ROUTINE(sigma_gather) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sigma_gather_start(g); break;
    case 2u: sigma_gather_spawn_images(g); break;
    case 4u: sigma_gather_wait_images(g); break;
    default: break;
    }
}

ROUTINE(sigma_gather_start) {
    set_obj8(g, COUNTER, 0u);
    set_obj8(g, TIMER, 2u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x90u);
    fill_fixed_colour(g, 0x10u);
    start_anim(g, 0u);
    set_a8(g, 0x63u);
    sound_upload_long(g);
    set_a8(g, ram8(g, WRAM_BOSS_MUSIC_ON));
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x2Du);
        sound_play_song_long(g);
    }
    next_step(g, 2u);
}

ROUTINE(sigma_gather_spawn_images) {
    spawn_shot(g, 0x2Fu, 0x0Cu, obj8(g, COUNTER));
    spawn_shot(g, 0x2Fu, 0x0Cu, (uint8_t)(obj8(g, COUNTER) + 1u));
    set_a8(g, 2u);
    set_ram8(g, IMAGE_STATE, 2u);
    next_step(g, 4u);
}

ROUTINE(sigma_gather_wait_images) {
    set_a8(g, ram8(g, IMAGE_STATE));
    if (ram8(g, IMAGE_STATE) != 0u) {
        return;
    }
    add_obj8(g, COUNTER, 2);
    g->x = obj8(g, TIMER);
    add_ram8(g, WRAM_FIXED_RED + g->x, -4);
    g->x = (uint8_t)(g->x - 1u);
    if (g->x >= 0x80u) {
        g->x = 2u;
    }
    set_obj8(g, TIMER, (uint8_t)g->x);
    set_a8(g, obj8(g, COUNTER));
    if (obj8(g, COUNTER) != 0x1Au) {
        next_step(g, 2u);
        return;
    }
    set_a8(g, 0x10u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x10u);
    clear_fixed_colour(g);
    set_a8(g, 6u);
    go_sub_state(g, 6u);
    draw_on_screen(g);
}

ROUTINE(sigma_enter_talk) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sigma_enter_talk_start(g); break;
    case 2u: sigma_enter_talk_run(g); break;
    case 4u: sigma_enter_talk_end(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(sigma_enter_talk_start) {
    start_anim(g, 0x11u);
    set_a8(g, 0x35u);
    open_message_window(g);
    next_step(g, 2u);
}

ROUTINE(sigma_enter_talk_run) {
    set_a8(g, ram8(g, WRAM_MESSAGE_PAUSED));
    if (ram8(g, WRAM_MESSAGE_PAUSED) == 0u) {
        set_a8(g, ram8(g, WRAM_MESSAGE_CUE));
        if (ram8(g, WRAM_MESSAGE_CUE) == 1u) {
            step_anim(g);
        }
    }
    set_a8(g, ram8(g, WRAM_MESSAGE_STATE));
    if (ram8(g, WRAM_MESSAGE_STATE) < 0x80u) {
        start_anim(g, 1u);
        set_obj8(g, TIMER, 0x3Cu);
        next_step(g, 4u);
    }
}

ROUTINE(sigma_enter_talk_end) {
    step_anim(g);
    if (timer_ran_out(g)) {
        set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
        set_a8(g, 8u);
        go_sub_state(g, 8u);
    }
}

ROUTINE(sigma_draw_claws) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sigma_draw_claws_start(g); break;
    case 2u: sigma_draw_claws_wait(g); break;
    case 4u: sigma_draw_claws_wait_flash(g); break;
    case 6u: sigma_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(sigma_draw_claws_start) {
    start_anim(g, 2u);
    next_step(g, 2u);
}

ROUTINE(sigma_draw_claws_wait) {
    step_anim(g);
    if (animation_ended(g)) {
        sound(g, 0x7Au);
        spawn_shot(g, 0x2Fu, 0u, 0u);
        set_ram8(g, IMAGE_STATE, 0u);
        next_step(g, 4u);
    }
}

ROUTINE(sigma_draw_claws_wait_flash) {
    set_a8(g, ram8(g, IMAGE_STATE));
    if (ram8(g, IMAGE_STATE) != 0u) {
        set_obj8(g, TIMER, 0x1Eu);
        next_step(g, 6u);
    }
}

ROUTINE(sigma_fill_health) {
    if (!timer_ran_out(g)) {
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
    player_leave_door(g);
    set_ram8(g, IMAGE_STATE, 0xFFu);
    set_a8(g, 2u);
    set_obj8(g, OBJ_STATE, 2u);
    go_sub_state(g, 0u);
}

ROUTINE(sigma_fight) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        set_obj8(g, OBJ_INVULNERABLE, 1u);
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, BASE_ATTR)));
    do {
        g->x = obj8(g, OBJ_SUB_STATE);
        switch (g->x) {
        case 0x0u: sigma_choose(g); break;
        case 0x2u: sigma_dash(g); break;
        case 0x4u: sigma_slash(g); break;
        case 0x6u: sigma_big_shot(g); break;
        case 0x8u: sigma_wall_jump(g); break;
        case 0xAu: sigma_electric_balls(g); break;
        default: break;
        }
        set_a8(g, obj8(g, OBJ_STEP));
    } while (obj8(g, OBJ_STEP) == 0u);
    set_a8(g, obj8(g, DASHING));
    if (obj8(g, DASHING) == 0u) {
        hurt_player_on_touch(g);
    }
    sigma_take_hits(g);
}

static uint8_t weight(Game *g, uint32_t table, uint32_t offset, uint32_t to) {
    set_ram8(g, to, rom8(g, table + offset));
    return ram8(g, to);
}

ROUTINE(sigma_choose) {
    sigma_find_player_zone(g);
    bool healthy = obj8(g, OBJ_HEALTH) >= 0x10u;
    uint8_t offset = (uint8_t)(obj8(g, PLAYER_ZONE) << 2);
    uint8_t first = weight(g, healthy ? SIGMA_CHOOSE_DATA : SIGMA_CHOOSE_DATA_4, offset, 0x0000u);
    uint8_t second = weight(g, healthy ? SIGMA_CHOOSE_DATA_2 : SIGMA_CHOOSE_DATA_5, offset, 0x0002u);
    uint8_t third = weight(g, healthy ? SIGMA_CHOOSE_DATA_3 : SIGMA_CHOOSE_DATA_6, offset, 0x0004u);
    random(g);
    uint8_t roll = (uint8_t)g->a & 0x0Fu;
    g->x = roll < first ? 2u : roll < second ? 8u : roll < third ? 0x0Au : 6u;
    go_sub_state(g, (uint8_t)g->x);
    set_a8(g, 0x1Bu);
    set_obj8(g, OBJ_WEAKNESS, 0x1Bu);
    set_obj8(g, DASHING, 0u);
}

ROUTINE(sigma_dash) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sigma_dash_start(g); break;
    case 2u: sigma_dash_run(g); break;
    default: break;
    }
}

ROUTINE(sigma_dash_start) {
    face_player(g);
    set_obj16(g, OBJ_X_SPEED, (obj8(g, OBJ_ATTR) & MIRROR) != 0u ? 0x0300u : 0xFD00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 8u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    start_anim(g, 4u);
    hitbox(g, 0x0Au);
    add_obj8(g, DASHING, 1);
    set_obj8(g, COUNTER, 0u);
    sound(g, 0x74u);
    next_step(g, 2u);
}

ROUTINE(sigma_dash_run) {
    move_speed_up_x(g);
    sigma_spawn_trail(g);
    g->a = 0x0600u;
    limit_x_speed(g);
    uint16_t gap = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    if (gap >= 0x8000u) {
        gap = (uint16_t)(0u - gap);
    }
    g->a = gap;
    if (gap < 0x0028u) {
        spawn_shot(g, 0x30u, 0u, 0u);
        set_a8(g, 4u);
        go_sub_state(g, 4u);
        return;
    }
    collide_terrain(g);
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(sigma_slash) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sigma_slash_start(g); break;
    case 2u: sigma_slash_wait(g); break;
    default: break;
    }
}

ROUTINE(sigma_slash_start) {
    start_anim(g, 5u);
    hitbox(g, 0x14u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    sound(g, 0x72u);
    next_step(g, 2u);
}

ROUTINE(sigma_slash_wait) {
    step_anim(g);
    if (animation_ended(g)) {
        set_a8(g, 0u);
        go_sub_state(g, 0u);
    }
}

ROUTINE(sigma_big_shot) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: sigma_big_shot_start(g); break;
    case 0x2u: sigma_big_shot_brighten(g); break;
    case 0x4u: sigma_big_shot_darken(g); break;
    case 0x6u: sigma_big_shot_ready(g); break;
    case 0x8u: sigma_big_shot_fire(g); break;
    case 0xAu: sigma_big_shot_end(g); break;
    default: break;
    }
}

ROUTINE(sigma_big_shot_start) {
    face_player(g);
    start_anim(g, 8u);
    hitbox(g, 0u);
    set_obj8(g, FLASH_TIMER, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    next_step(g, 2u);
}

ROUTINE(sigma_big_shot_brighten) {
    uint8_t level = (uint8_t)(ram8(g, WRAM_FIXED_RED) + 1u);
    set_a8(g, level);
    set_ram8(g, WRAM_FIXED_RED, level);
    set_ram8(g, WRAM_FIXED_GREEN, level);
    if (level == 0x1Fu) {
        next_step(g, 4u);
    }
}

ROUTINE(sigma_big_shot_darken) {
    uint8_t level = (uint8_t)(ram8(g, WRAM_FIXED_RED) - 2u);
    set_a8(g, level);
    set_ram8(g, WRAM_FIXED_RED, level);
    set_ram8(g, WRAM_FIXED_GREEN, level);
    if (level >= 0x80u) {
        set_ram8(g, WRAM_FIXED_RED, 0u);
        set_ram8(g, WRAM_FIXED_GREEN, 0u);
        face_player(g);
        set_obj8(g, OBJ_WEAKNESS, 0x1Bu);
        next_step(g, 6u);
    }
}

ROUTINE(sigma_big_shot_ready) {
    step_anim(g);
    set_a8(g, obj8(g, OBJ_FRAME_FLAGS));
    if (obj8(g, OBJ_FRAME_FLAGS) != 0u) {
        hitbox(g, 0x1Eu);
        set_obj8(g, OBJ_FRAME_FLAGS, 0u);
        next_step(g, 8u);
    }
}

ROUTINE(sigma_big_shot_fire) {
    step_anim(g);
    uint8_t flags = obj8(g, OBJ_FRAME_FLAGS);
    set_a8(g, flags);
    if (flags == 0u) {
        return;
    }
    if (flags >= 0x80u) {
        set_obj8(g, TIMER, 0x10u);
        next_step(g, 0x0Au);
        return;
    }
    sound(g, 0x2Bu);
    spawn_shot(g, 0x30u, 2u, 0u);
}

ROUTINE(sigma_big_shot_end) {
    if (timer_ran_out(g)) {
        go_sub_state(g, 0u);
    }
}

ROUTINE(sigma_wall_jump) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: sigma_wall_jump_start(g); break;
    case 0x2u: sigma_wall_jump_to_wall(g); break;
    case 0x4u: sigma_wall_jump_kick(g); break;
    case 0x6u: sigma_wall_jump_vanish(g); break;
    case 0x8u: sigma_drop_appear(g); break;
    case 0xAu: sigma_drop_wait_images(g); break;
    case 0xCu: sigma_drop_fall(g); break;
    case 0xEu: sigma_drop_land(g); break;
    default: break;
    }
}

ROUTINE(sigma_wall_jump_start) {
    if (obj16(g, OBJ_X) >= ROOM_MIDDLE_X) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | MIRROR));
        set_obj16(g, OBJ_X_SPEED, 0x0400u);
    } else {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRROR));
        set_obj16(g, OBJ_X_SPEED, 0xFC00u);
    }
    set_obj16(g, OBJ_Y_SPEED, 0x0380u);
    g->x = 0x80u;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x1Cu);
    start_anim(g, 4u);
    hitbox(g, 0x0Au);
    next_step(g, 2u);
}

ROUTINE(sigma_wall_jump_to_wall) {
    move_brake_both(g);
    collide_terrain(g);
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        start_anim(g, 7u);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) ^ MIRROR));
        sound(g, 0x12u);
        next_step(g, 4u);
    }
}

ROUTINE(sigma_wall_jump_kick) {
    step_anim(g);
    if (animation_ended(g)) {
        set_obj16(g, OBJ_X_SPEED, (uint16_t)(0u - obj16(g, OBJ_X_SPEED)));
        set_obj16(g, OBJ_Y_SPEED, 0x0380u);
        start_anim(g, 4u);
        set_obj8(g, TIMER, 0x14u);
        next_step(g, 6u);
    }
}

static void lift_above_screen(Game *g) {
    set_obj16(g, OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) - 0x0100u));
}

ROUTINE(sigma_wall_jump_vanish) {
    move_brake_both(g);
    if (!timer_ran_out(g)) {
        return;
    }
    spawn_shot(g, 0x2Fu, 6u, 0u);
    lift_above_screen(g);
    random(g);
    g->x = g->a & 7u;
    set_obj8(g, TIMER, rom8(g, SIGMA_WALL_JUMP_VANISH_DATA + g->x));
    sound(g, 0x73u);
    next_step(g, 8u);
}

ROUTINE(sigma_drop_appear) {
    if (!timer_ran_out(g)) {
        return;
    }
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, 0x0D40u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xFB80u);
    hitbox(g, 0x28u);
    sigma_push_off_wall(g);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    spawn_shot(g, 0x2Fu, 8u, 0u);
    set_ram8(g, IMAGE_STATE, 0u);
    lift_above_screen(g);
    sound(g, 0x74u);
    next_step(g, 0x0Au);
}

ROUTINE(sigma_drop_wait_images) {
    set_a8(g, ram8(g, IMAGE_STATE));
    if (ram8(g, IMAGE_STATE) == 2u) {
        set_obj16(g, OBJ_Y, 0x0D40u);
        start_anim(g, 0x0Au);
        next_step(g, 0x0Cu);
    }
}

ROUTINE(sigma_drop_fall) {
    move_brake_both(g);
    collide_terrain(g);
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        face_player(g);
        start_anim(g, 0x0Bu);
        hitbox(g, 0u);
        next_step(g, 0x0Eu);
    }
}

ROUTINE(sigma_drop_land) {
    step_anim(g);
    if (animation_ended(g)) {
        go_sub_state(g, 0u);
    }
}

ROUTINE(sigma_electric_balls) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sigma_electric_balls_start(g); break;
    case 2u: sigma_electric_balls_spawn(g); break;
    case 4u: sigma_electric_balls_wait(g); break;
    case 6u: sigma_electric_balls_end(g); break;
    default: break;
    }
}

ROUTINE(sigma_electric_balls_start) {
    face_player(g);
    start_anim(g, 0x10u);
    hitbox(g, 0u);
    next_step(g, 2u);
}

ROUTINE(sigma_electric_balls_spawn) {
    step_anim(g);
    if (!animation_ended(g)) {
        return;
    }
    set_ram8(g, IMAGE_STATE, 0u);
    set_ram8(g, 0x0004u, 4u);
    do {
        spawn_shot(g, 0x30u, 4u, ram8(g, 0x0004u));
        add_ram8(g, 0x0004u, -1);
    } while (ram8(g, 0x0004u) < 0x80u);
    sound(g, 0x70u);
    next_step(g, 4u);
}

ROUTINE(sigma_electric_balls_wait) {
    set_a8(g, ram8(g, IMAGE_STATE));
    if (ram8(g, IMAGE_STATE) == 5u) {
        set_obj8(g, TIMER, 0x20u);
        next_step(g, 6u);
    }
}

ROUTINE(sigma_electric_balls_end) {
    if (timer_ran_out(g)) {
        go_sub_state(g, 0u);
    }
}

ROUTINE(sigma_dying) {
    set_a8(g, obj8(g, BASE_ATTR));
    if (obj8(g, BASE_ATTR) < 0x80u) {
        boss_explode(g);
        return;
    }
    set_ram8(g, WRAM_BOSS_BEATEN, 0u);
    g->x = 0x20u;
    g->y = 0x1Cu;
    load_palette_set_at(g);
    set_a8(g, 6u);
    set_obj8(g, OBJ_STATE, 6u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(sigma_spawn_face) {
    set_a8(g, obj8(g, OBJ_SUB_STATE));
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        player_enter_door(g);
        load_sprites(g, 0x0Eu);
        add_obj8(g, OBJ_SUB_STATE, 1);
        start_load_section_sprites_long(g);
        return;
    }
    set_a8(g, ram8(g, LOADING_FLAG));
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    find_enemy_slot(g);
    if (g->z) {
        uint16_t face = g->x;
        add_ram8(g, face + OBJ_ACTIVE, 1);
        set_ram8(g, face + OBJ_TYPE, 0x5Eu);
        set_ram16(g, face + OBJ_X, ROOM_MIDDLE_X);
        g->a = 0x0D80u;
        set_ram16(g, face + OBJ_Y, 0x0D80u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    remove_object(g);
}

ROUTINE(limit_x_speed) {
    uint16_t limit = g->a;
    set_ram16(g, 0x0000u, limit);
    uint16_t speed = obj16(g, OBJ_X_SPEED);
    if (speed >= 0x8000u) {
        limit = (uint16_t)(0u - limit);
        set_ram16(g, 0x0000u, limit);
        speed = (uint16_t)(0u - speed);
    }
    g->a = speed;
    if (speed >= limit) {
        set_obj16(g, OBJ_X_SPEED, limit);
        set_obj8(g, OBJ_X_SPEED, 0u);
        g->a = limit;
    }
}

ROUTINE(sigma_spawn_trail) {
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) & 3u);
    if ((uint8_t)g->a != 0u) {
        return;
    }
    spawn_shot(g, 0x2Fu, 2u, obj8(g, COUNTER));
    set_a8(g, obj8(g, COUNTER) ^ 1u);
    set_obj8(g, COUNTER, (uint8_t)g->a);
}

ROUTINE(sigma_push_off_wall) {
    collide_terrain(g);
    uint8_t touch = obj8(g, OBJ_TERRAIN_TOUCH);
    set_a8(g, touch);
    if ((touch & 3u) == 0u) {
        return;
    }
    uint16_t push = (touch & obj8(g, OBJ_STATE)) != 0u ? 0x0010u : 0xFFF0u;
    g->a = (uint16_t)(push + obj16(g, OBJ_X));
    set_obj16(g, OBJ_X, g->a);
    g->x = push & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sigma_take_hits) {
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            sound(g, 0x21u);
            set_ram8(g, WRAM_BOSS_BEATEN, 1u);
            set_obj8(g, BASE_ATTR, 0u);
            set_ram8(g, WRAM_COLOUR_SELECT, 0u);
            set_ram8(g, WRAM_COLOUR_MATH, 0u);
            clear_fixed_colour(g);
            set_a8(g, 4u);
            set_obj8(g, OBJ_STATE, 4u);
            go_sub_state(g, 0u);
            return;
        }
        sound(g, 0x21u);
        set_obj8(g, FLASH_TIMER, 0x3Cu);
        set_a8(g, 5u);
        set_obj8(g, OBJ_WEAKNESS, 5u);
    }
    if (obj8(g, FLASH_TIMER) != 0u) {
        add_obj8(g, FLASH_TIMER, -1);
        if (obj8(g, FLASH_TIMER) == 0u) {
            set_obj8(g, OBJ_WEAKNESS, 0x1Bu);
        }
        if ((ram8(g, WRAM_FRAME_COUNTER) & 2u) != 0u) {
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        }
    }
    draw_on_screen(g);
}

ROUTINE(sigma_find_player_zone) {
    uint8_t zone = 0u;
    g->a = ram16(g, WRAM_PLAYER_Y);
    if (g->a < 0x0D80u) {
        zone = 1u;
        g->a = ram16(g, WRAM_PLAYER_X);
        if (g->a >= 0x0E30u && g->a < 0x0ED0u) {
            zone = 2u;
        }
    }
    g->x = zone;
    set_obj8(g, PLAYER_ZONE, zone);
}

ROUTINE(sigma_set_hitbox) {
    g->a = (uint16_t)((g->a & 0x00FFu) + HITBOXES);
    set_obj16(g, OBJ_HITBOX, g->a);
}

ROUTINE(copy_palette_32) {
    set_ram8(g, 0x0000u, 0x20u);
    do {
        set_a8(g, mem8(g, ram24(g, 0x0010u) + g->y));
        set_ram8(g, WRAM_PALETTE + g->x, (uint8_t)g->a);
        g->x = (uint8_t)(g->x + 1u);
        g->y = (uint8_t)(g->y + 1u);
        add_ram8(g, 0x0000u, -1);
    } while (ram8(g, 0x0000u) != 0u);
}

static void point_at_palette(Game *g, uint32_t source) {
    set_ram16(g, 0x0010u, (uint16_t)source);
    set_ram8(g, 0x0012u, 0x05u);
}

static void load_lights(Game *g, uint8_t shade) {
    set_ram8(g, 0x0002u, shade);
    uint16_t dp = g->dp;
    g->dp = 0u;
    point_at_palette(g, SIGMA_LIGHTS_PALETTE_DATA);
    g->x = 0x20u;
    g->y = ram8(g, 0x0002u);
    copy_palette_32(g);
    point_at_palette(g, SIGMA_LIGHTS_PALETTE_DATA_2);
    g->x = 0xA0u;
    g->y = ram8(g, 0x0002u);
    copy_palette_32(g);
    g->dp = dp;
    set_a8(g, 1u);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
}

ROUTINE(sigma_lights_off_palette) {
    load_lights(g, 0u);
}

ROUTINE(sigma_lights_palette) {
    load_lights(g, obj8(g, COUNTER));
}
