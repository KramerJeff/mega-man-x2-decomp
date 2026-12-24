#include "common.h"

#define ENDING_PART 0xD3u
#define ENDING_STEP 0xD4u
#define ENDING_SUB_STEP 0xD5u
#define ENDING_TIMER 0xE0u
#define LIGHT_EDGE 0xDEu
#define EFFECT_PARAM 0x0Bu
#define WINDOW_LEFT 0x1E000u
#define WINDOW_RIGHT 0x1E100u
#define LIGHT_LINES 0x1E200u
#define LOGO_PART_PAGE_1 0x0D18u
#define LOGO_PART_PAGE_2 0x0D58u
#define LOGO_PART_PAGE_3 0x0D98u
#define LOGO_PART_PAGE_4 0x0DD8u
#define LOGO_PART_PAGE_5 0x0E18u
#define LOGO_PART_PAGE_6 0x0E58u

static void set_byte(Game *g, uint32_t field, uint8_t value) {
    set_a8(g, value);
    set_obj8(g, field, value);
}

static bool count_down(Game *g) {
    uint8_t left = (uint8_t)(obj8(g, ENDING_TIMER) - 1u);
    set_obj8(g, ENDING_TIMER, left);
    return left == 0u;
}

static bool odd_frame(Game *g) {
    uint8_t frame = ram8(g, WRAM_FRAME_COUNTER);
    set_a8(g, frame >> 1);
    return (frame & 1u) != 0u;
}

static void graphics_then_yield(Game *g, uint8_t set) {
    load_graphics(g, set);
    yield_task(g);
}

static void effect(Game *g, uint8_t param) {
    set_a8(g, param);
    spawn_ending_effect(g);
}

static void song(Game *g, uint8_t number) {
    set_a8(g, number);
    sound_play_song_long(g);
}

static void scene_stage(Game *g, uint8_t stage, uint8_t checkpoint) {
    set_ram8(g, WRAM_STAGE, stage);
    set_a8(g, checkpoint);
    set_ram8(g, WRAM_CHECKPOINT, checkpoint);
}

static void update_scene(Game *g) {
    update_objects(g);
    draw_sprites(g);
}

ROUTINE(run_ending) {
    g->x = obj8(g, PLAY_STEP + 1u);
    switch (g->x) {
    case 0u: ending_explosion(g); break;
    case 2u: ending_sea(g); break;
    case 4u: ending_ride(g); break;
    default: break;
    }
}

ROUTINE(ending_explosion) {
    g->x = obj8(g, ENDING_PART);
    switch (g->x) {
    case 0u: ending_explosion_load(g); break;
    case 2u: ending_explosion_run(g); break;
    case 4u: ending_explosion_end(g); break;
    default: break;
    }
}

ROUTINE(ending_explosion_load) {
    if (obj8(g, ENDING_STEP) == 0u) {
        prepare_scene(g);
        scene_stage(g, 5u, 7u);
        graphics_then_yield(g, 0x0Eu);
        load_ending_stage(g);
        set_a8(g, 5u);
        set_ram8(g, WRAM_FINAL_STAGE, 5u);
        set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
        set_obj8(g, ENDING_STEP, (uint8_t)(obj8(g, ENDING_STEP) + 1u));
        yield_task(g);
        return;
    }
    effect(g, 0u);
    clear_ending_window(g);
    ending_set_windows(g);
    set_ram8(g, WRAM_BRIGHTNESS, 0x0Fu);
    set_byte(g, ENDING_PART, 2u);
    set_obj8(g, ENDING_STEP, 0u);
}

ROUTINE(ending_explosion_run) {
    g->x = obj8(g, ENDING_STEP);
    switch (g->x) {
    case 0x0u: ending_explosion_wait(g); break;
    case 0x2u: ending_explosion_open_window(g); break;
    case 0x4u: ending_explosion_hold(g); break;
    case 0x6u: ending_explosion_long_wait(g); break;
    case 0x8u: ending_explosion_calm(g); break;
    case 0xAu: ending_explosion_close_window(g); break;
    default: break;
    }
    update_scene(g);
}

ROUTINE(ending_explosion_wait) {
    set_a8(g, ram8(g, WRAM_SCENE_VARS + 1u));
    if ((uint8_t)g->a != 0u) {
        set_obj8(g, ENDING_TIMER, 2u);
        set_byte(g, ENDING_STEP, 2u);
    }
}

ROUTINE(ending_explosion_open_window) {
    set_a8(g, obj8(g, ENDING_TIMER));
    build_ending_window(g);
    set_byte(g, ENDING_TIMER, (uint8_t)(obj8(g, ENDING_TIMER) + 4u));
    if ((uint8_t)g->a == 0x52u) {
        effect(g, 2u);
        effect(g, 6u);
        effect(g, 0x0Cu);
        set_obj8(g, ENDING_TIMER, 0x32u);
        set_byte(g, ENDING_STEP, 4u);
    }
}

ROUTINE(ending_explosion_hold) {
    if (count_down(g)) {
        set_ram8(g, WRAM_SCENE_VARS, 1u);
        set_obj16(g, ENDING_TIMER, 0x0168u);
        g->a = 0x0168u;
        set_byte(g, ENDING_STEP, 6u);
    }
}

ROUTINE(ending_explosion_long_wait) {
    uint16_t left = (uint16_t)(obj16(g, ENDING_TIMER) - 1u);
    set_obj16(g, ENDING_TIMER, left);
    if (left == 0u) {
        set_ram8(g, WRAM_SCENE_VARS, 0xFFu);
        set_obj8(g, ENDING_TIMER, 0x1Cu);
        set_byte(g, ENDING_STEP, 8u);
    }
}

ROUTINE(ending_explosion_calm) {
    if (count_down(g)) {
        set_obj8(g, ENDING_TIMER, 0x52u);
        set_byte(g, ENDING_STEP, 0x0Au);
    }
}

ROUTINE(ending_explosion_close_window) {
    set_a8(g, obj8(g, ENDING_TIMER));
    build_ending_window(g);
    set_byte(g, ENDING_TIMER, (uint8_t)(obj8(g, ENDING_TIMER) - 4u));
    if ((uint8_t)g->a == 2u) {
        set_ram8(g, WRAM_BRIGHTNESS, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 1u, 0xFFu);
        set_byte(g, ENDING_PART, 4u);
        set_obj8(g, ENDING_STEP, 0u);
    }
}

ROUTINE(ending_explosion_end) {
    set_byte(g, PLAY_STEP + 1u, 2u);
    set_obj8(g, ENDING_PART, 0u);
    set_obj8(g, ENDING_STEP, 0u);
}

ROUTINE(ending_sea) {
    g->x = obj8(g, ENDING_PART);
    switch (g->x) {
    case 0u: ending_sea_load(g); break;
    case 2u: ending_sea_run(g); break;
    case 4u: ending_sea_end(g); break;
    default: break;
    }
}

ROUTINE(ending_sea_load) {
    if (obj8(g, ENDING_STEP) == 0u) {
        prepare_scene(g);
        scene_stage(g, 3u, 5u);
        graphics_then_yield(g, 0x0Au);
        graphics_then_yield(g, 0x5Cu);
        load_ending_stage(g);
        set_ram8(g, WRAM_FINAL_STAGE, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
        load_palettes(g, 0x0Eu);
        load_palettes(g, 0xACu);
        set_a8(g, 4u);
        set_ram8(g, WRAM_TILEMAP_DIRTY, ram8(g, WRAM_TILEMAP_DIRTY) | 4u);
        set_obj8(g, ENDING_STEP, (uint8_t)(obj8(g, ENDING_STEP) + 1u));
        yield_task(g);
        return;
    }
    ending_set_one_window(g);
    ending_clear_colour_lines(g);
    ending_start_colour_add(g);
    effect(g, 4u);
    set_byte(g, ENDING_PART, 2u);
    set_obj8(g, ENDING_STEP, 0u);
    set_obj8(g, ENDING_SUB_STEP, 0u);
    fade_in(g);
}

ROUTINE(ending_sea_run) {
    g->x = obj8(g, ENDING_STEP);
    switch (g->x) {
    case 0u: ending_sea_start(g); break;
    case 2u: ending_sea_light(g); break;
    case 4u: ending_sea_pan_down(g); break;
    case 6u: ending_sea_text(g); break;
    default: break;
    }
    update_scene(g);
}

ROUTINE(ending_sea_start) {
    if (obj8(g, ENDING_SUB_STEP) == 0u) {
        set_a8(g, 4u);
        set_ram8(g, 0x1E59u, 4u);
        set_obj8(g, ENDING_SUB_STEP, (uint8_t)(obj8(g, ENDING_SUB_STEP) + 1u));
        return;
    }
    player_hold_for_scene(g);
    set_obj8(g, ENDING_TIMER, 0x3Cu);
    set_byte(g, ENDING_STEP, 2u);
    set_obj8(g, ENDING_SUB_STEP, 0u);
}

ROUTINE(ending_sea_light) {
    g->x = obj8(g, ENDING_SUB_STEP);
    switch (g->x) {
    case 0x0u: ending_sea_light_wait(g); break;
    case 0x2u: ending_sea_light_rise(g); break;
    case 0x4u: ending_sea_light_brighten(g); break;
    case 0x6u: ending_sea_light_hold(g); break;
    case 0x8u: ending_sea_light_fade(g); break;
    case 0xAu: ending_sea_start_music(g); break;
    default: break;
    }
}

ROUTINE(ending_sea_light_wait) {
    if (count_down(g)) {
        set_obj8(g, LIGHT_EDGE, 0x0Cu);
        set_byte(g, ENDING_SUB_STEP, 2u);
    }
}

ROUTINE(ending_sea_light_rise) {
    uint8_t at;
    if (!odd_frame(g)) {
        return;
    }
    at = obj8(g, LIGHT_EDGE);
    if (at != 0u) {
        set_ram8(g, LIGHT_LINES + at, 0xE6u);
    }
    at++;
    set_a8(g, 0xE8u);
    set_ram8(g, LIGHT_LINES + at, 0xE8u);
    for (;;) {
        at++;
        if (at == 0x0Eu) {
            break;
        }
        set_ram8(g, LIGHT_LINES + at, 0xE8u);
    }
    g->x = at;
    set_obj8(g, LIGHT_EDGE, (uint8_t)(obj8(g, LIGHT_EDGE) - 2u));
    if ((obj8(g, LIGHT_EDGE) & 0x80u) != 0u) {
        set_a8(g, 0x29u);
        sound_queue_centred_long(g);
        set_byte(g, ENDING_SUB_STEP, 4u);
    }
}

ROUTINE(ending_sea_light_brighten) {
    int at;
    if (!odd_frame(g)) {
        return;
    }
    for (at = 0x0D; at >= 0; at--) {
        uint8_t line = (uint8_t)(ram8(g, LIGHT_LINES + (uint32_t)at) + 1u);
        if (line != 0u) {
            set_ram8(g, LIGHT_LINES + (uint32_t)at, line);
        }
    }
    g->x = 0xFFu;
    set_ram8(g, LIGHT_LINES, 0xE0u);
    set_a8(g, ram8(g, LIGHT_LINES + 1u));
    if ((uint8_t)g->a == 0xFFu) {
        set_obj8(g, ENDING_TIMER, 0x3Cu);
        set_byte(g, ENDING_SUB_STEP, 6u);
    }
}

ROUTINE(ending_sea_light_hold) {
    if (count_down(g)) {
        set_byte(g, ENDING_SUB_STEP, 8u);
    }
}

ROUTINE(ending_sea_light_fade) {
    uint8_t level;
    int at;
    if (!odd_frame(g)) {
        return;
    }
    level = (uint8_t)(ram8(g, LIGHT_LINES + 0x0Du) - 1u);
    for (at = 0x0D; at > 0; at--) {
        set_ram8(g, LIGHT_LINES + (uint32_t)at, level);
    }
    g->x = 0u;
    set_a8(g, ram8(g, LIGHT_LINES + 1u));
    if ((uint8_t)g->a == 0xE0u) {
        effect(g, 8u);
        effect(g, 0x0Au);
        set_obj8(g, ENDING_TIMER, 0x1Eu);
        set_byte(g, ENDING_SUB_STEP, 0x0Au);
    }
}

ROUTINE(ending_sea_start_music) {
    if (count_down(g)) {
        song(g, 0x2Fu);
        set_obj8(g, ENDING_TIMER, 0x1Eu);
        set_byte(g, ENDING_STEP, 4u);
        set_obj8(g, ENDING_SUB_STEP, 0u);
    }
}

ROUTINE(ending_sea_pan_down) {
    uint16_t at;
    if (obj8(g, ENDING_SUB_STEP) == 0u) {
        if (count_down(g)) {
            set_obj8(g, ENDING_SUB_STEP, (uint8_t)(obj8(g, ENDING_SUB_STEP) + 1u));
        }
        return;
    }
    if (!odd_frame(g)) {
        return;
    }
    set_ram16(g, WRAM_PLAYER_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) + 1u));
    at = ram16(g, WRAM_CAMERA_Y);
    set_ram16(g, WRAM_CAMERA_LAST_Y, at);
    at++;
    g->a = at;
    set_ram16(g, WRAM_CAMERA_Y, at);
    set_ram16(g, WRAM_CAMERA_MIN_Y, at);
    set_ram16(g, WRAM_CAMERA_MAX_Y, at);
    if (at == 0x02E8u) {
        set_obj8(g, ENDING_TIMER, 0x78u);
        set_byte(g, ENDING_STEP, 6u);
        set_obj8(g, ENDING_SUB_STEP, 0u);
    }
}

ROUTINE(ending_sea_text) {
    g->x = obj8(g, ENDING_SUB_STEP);
    switch (g->x) {
    case 0u: ending_sea_release_player(g); break;
    case 2u: ending_sea_wait_landing(g); break;
    case 4u: ending_sea_start_text(g); break;
    case 6u: ending_sea_wait_text(g); break;
    default: break;
    }
}

ROUTINE(ending_sea_release_player) {
    if (count_down(g)) {
        player_resume(g);
        set_byte(g, ENDING_SUB_STEP, 2u);
    }
}

ROUTINE(ending_sea_wait_landing) {
    set_a8(g, ram8(g, WRAM_PLAYER_TERRAIN_TOUCH));
    if ((g->a & 0x04u) != 0u) {
        set_obj8(g, ENDING_TIMER, 0x3Cu);
        ending_start_colour_subtract(g);
        set_byte(g, ENDING_SUB_STEP, 4u);
    }
}

ROUTINE(ending_sea_start_text) {
    if (count_down(g)) {
        set_a8(g, 0x61u);
        start_message(g);
        set_a8(g, 1u);
        set_ram8(g, WRAM_MESSAGE_SCROLL_SPEED, 1u);
        set_ram8(g, WRAM_MESSAGE_SCROLL_SLOW, 1u);
        set_byte(g, ENDING_SUB_STEP, 6u);
    }
}

ROUTINE(ending_sea_wait_text) {
    set_a8(g, ram8(g, WRAM_MESSAGE_RUNNING));
    if ((uint8_t)g->a != 0u) {
        return;
    }
    set_byte(g, ENDING_PART, 4u);
    set_obj8(g, ENDING_STEP, 0u);
    set_obj8(g, ENDING_SUB_STEP, 0u);
    g->y = 2u;
    sound_fade_out(g);
    fade_out(g);
}

ROUTINE(ending_sea_end) {
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0xFFu);
    set_byte(g, PLAY_STEP + 1u, 4u);
    set_obj8(g, ENDING_PART, 0u);
    set_obj8(g, ENDING_STEP, 0u);
}

ROUTINE(ending_ride) {
    g->x = obj8(g, ENDING_PART);
    switch (g->x) {
    case 0u: ending_ride_load(g); break;
    case 2u: ending_ride_run(g); break;
    case 4u: ending_logo(g); break;
    default: break;
    }
}

ROUTINE(ending_ride_load) {
    g->x = obj8(g, ENDING_STEP);
    if (g->x == 0u) {
        prepare_scene(g);
        scene_stage(g, 7u, 4u);
        graphics_then_yield(g, 0x12u);
        load_ending_stage(g);
        set_ram8(g, WRAM_FINAL_STAGE, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
        load_palettes(g, 0x0Eu);
        set_obj8(g, ENDING_STEP, (uint8_t)(obj8(g, ENDING_STEP) + 1u));
        yield_task(g);
        return;
    }
    song(g, 0x30u);
    set_byte(g, ENDING_PART, 2u);
    set_obj8(g, ENDING_STEP, 0u);
    start_fade_in(g);
}

ROUTINE(ending_ride_run) {
    set_a8(g, ram8(g, WRAM_STAGE_END));
    if ((g->a & 0x80u) != 0u) {
        set_ram8(g, WRAM_BRIGHTNESS, 0u);
        set_byte(g, ENDING_PART, 4u);
        set_obj8(g, ENDING_STEP, 0u);
        set_obj8(g, ENDING_SUB_STEP, 0u);
        return;
    }
    update_scene(g);
}

ROUTINE(ending_logo) {
    g->x = obj8(g, ENDING_STEP);
    switch (g->x) {
    case 0u: ending_logo_load(g); break;
    case 2u: ending_logo_wait(g); break;
    case 4u: ending_logo_run(g); break;
    default: break;
    }
}

ROUTINE(ending_logo_load) {
    static const uint32_t scroll[] = {
        WRAM_CAMERA_X, WRAM_CAMERA_Y, WRAM_BG1_X, WRAM_BG1_Y, WRAM_BG2_X, WRAM_BG2_Y,
    };
    static const uint16_t parts[] = {
        LOGO_PART_PAGE_1, LOGO_PART_PAGE_2, LOGO_PART_PAGE_3, LOGO_PART_PAGE_4, LOGO_PART_PAGE_5, LOGO_PART_PAGE_6,
    };
    static const uint8_t used[] = {1u, 1u, 0u, 0u, 0u, 1u};
    unsigned i;
    prepare_scene(g);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_BOSS_BAR_STATE, 6u);
    graphics_then_yield(g, 0x2Cu);
    graphics_then_yield(g, 0x5Eu);
    load_palettes(g, 0x5Eu);
    load_palettes(g, 0x12u);
    load_palettes(g, 0xD0u);
    for (i = 0u; i < 6u; i++) {
        set_ram16(g, scroll[i], 0u);
    }
    set_a8(g, 0x63u);
    sound_upload_long(g);
    song(g, 0x1Cu);
    for (i = 0u; i < 6u; i++) {
        set_ram8(g, parts[i], used[i]);
        set_ram8(g, parts[i] + 1u, 0u);
    }
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
    set_obj8(g, ENDING_TIMER, 0x0Eu);
    set_byte(g, ENDING_STEP, 2u);
    fade_in(g);
}

ROUTINE(ending_logo_wait) {
    if (count_down(g)) {
        set_byte(g, ENDING_STEP, 4u);
        set_obj8(g, ENDING_SUB_STEP, 0u);
    }
}

ROUTINE(ending_logo_run) {
    for (;;) {
        bump8(g, WRAM_FRAME_COUNTER, 1);
        g->x = obj8(g, ENDING_SUB_STEP);
        switch (g->x) {
        case 0u: ending_logo_thanks_text(g); break;
        case 2u: ending_logo_presented_text(g); break;
        case 4u: ending_logo_capcom_text(g); break;
        case 6u: ending_logo_change_palette(g); break;
        default: break;
        }
        update_ending_logo(g);
        draw_sprites(g);
        yield_task(g);
    }
}

static bool logo_reached(Game *g, uint8_t count) {
    set_a8(g, ram8(g, WRAM_SCENE_VARS + 1u));
    return (uint8_t)g->a == count;
}

static void logo_text(Game *g, uint8_t number) {
    set_a8(g, number);
    draw_text(g);
}

ROUTINE(ending_logo_thanks_text) {
    if (logo_reached(g, 1u)) {
        logo_text(g, 0x48u);
        set_byte(g, ENDING_SUB_STEP, 2u);
    }
}

ROUTINE(ending_logo_presented_text) {
    if (logo_reached(g, 2u)) {
        logo_text(g, 0x49u);
        set_byte(g, ENDING_SUB_STEP, 4u);
    }
}

ROUTINE(ending_logo_capcom_text) {
    if (logo_reached(g, 3u)) {
        logo_text(g, 0x4Au);
        set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 3u, 0x4Bu);
        set_byte(g, ENDING_SUB_STEP, 6u);
    }
}

ROUTINE(ending_logo_change_palette) {
    fade_last_scene_text(g);
    if (!g->z) {
        set_byte(g, ENDING_SUB_STEP, 8u);
    }
}

ROUTINE(ending_logo_nothing) {
    (void)g;
}

ROUTINE(load_ending_stage) {
    clear_spawn_flags(g);
    load_stage_full_health(g);
    set_a8(g, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    yield_task(g);
}

ROUTINE(spawn_ending_effect) {
    set_ram8(g, 0x0000u, (uint8_t)g->a);
    find_enemy_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_ram8(g, slot + OBJ_ACTIVE, (uint8_t)(ram8(g, slot + OBJ_ACTIVE) + 1u));
        set_ram8(g, slot + OBJ_TYPE, 0x6Bu);
        set_ram8(g, (uint16_t)(g->dp + EFFECT_PARAM + slot), ram8(g, 0x0000u));
        set_ram16(g, slot + OBJ_X, ram16(g, WRAM_CAMERA_X));
        g->a = ram16(g, WRAM_CAMERA_Y);
        set_ram16(g, slot + OBJ_Y, g->a);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(clear_ending_window) {
    int at;
    for (at = 0xFF; at >= 0; at--) {
        set_ram8(g, WINDOW_LEFT + (uint32_t)at, 0xFFu);
        set_ram8(g, WINDOW_RIGHT + (uint32_t)at, 0xFFu);
    }
    set_a8(g, 0xFFu);
    g->x = 0xFFu;
    g->y &= 0xFFu;
}

static void window_lines(Game *g, uint8_t left, uint8_t right) {
    set_ram8(g, 0x0002u, left);
    set_ram8(g, 0x0003u, right);
}

ROUTINE(build_ending_window) {
    set_ram8(g, 0x0000u, (uint8_t)g->a);
    set_ram8(g, 0x0001u, (uint8_t)((uint8_t)g->a >> 1));
    set_ram8(g, 0x0004u, (uint8_t)(0x70u - ram8(g, 0x0001u)));
    window_lines(g, 0xFFu, 0u);
    g->x = 0u;
    g->y = ram8(g, 0x0004u);
    fill_ending_window_lines(g);
    window_lines(g, 0u, 0xFFu);
    g->x = (uint8_t)(ram8(g, 0x0004u) + 1u);
    g->y = ram8(g, 0x0000u);
    fill_ending_window_lines(g);
    window_lines(g, 0xFFu, 0u);
    g->x = (uint8_t)(ram8(g, 0x0004u) + 1u + ram8(g, 0x0000u));
    g->y = ram8(g, 0x0004u);
    fill_ending_window_lines(g);
}

static void fill_lines(Game *g, uint32_t window, uint8_t value) {
    uint8_t at = (uint8_t)g->x;
    uint8_t left = (uint8_t)g->y;
    do {
        set_ram8(g, window + at, value);
        at++;
        left--;
    } while ((left & 0x80u) == 0u);
}

ROUTINE(fill_ending_window_lines) {
    fill_lines(g, WINDOW_LEFT, ram8(g, 0x0002u));
    set_a8(g, ram8(g, 0x0003u));
    fill_lines(g, WINDOW_RIGHT, (uint8_t)g->a);
}

static void run_part(Game *g, uint16_t page, void (*part)(Game *)) {
    g->dp = page;
    set_a8(g, obj8(g, 0x00u));
    if ((uint8_t)g->a != 0u) {
        part(g);
    }
}

ROUTINE(update_ending_logo) {
    uint16_t page = g->dp;
    g->dp = LOGO_PART_PAGE_1;
    last_scene_hero(g);
    run_part(g, LOGO_PART_PAGE_2, last_scene_hero_trail);
    run_part(g, LOGO_PART_PAGE_3, last_scene_shot);
    run_part(g, LOGO_PART_PAGE_4, last_scene_shot);
    run_part(g, LOGO_PART_PAGE_5, last_scene_shot);
    run_part(g, LOGO_PART_PAGE_6, last_scene_hero_flicker);
    g->dp = page;
}
