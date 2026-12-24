#include "common.h"

#define ENDING_FLAGS_UNKNOWN 0x1FB0u
#define NEW_GAME_FLAGS 0x1FCFu
#define CURRENT_INTRO 0x1EFFC6u
#define DEMO_SEED 0x18406u
#define SCENE_COUNTERS 0x1E59u
#define SCENE_PAGE_D3 0x00D3u
#define SCENE_PAGE_D4 0x00D4u
#define SCENE_PAGE_D5 0x00D5u
#define SCENE_TIMER_HIGH 0x00D7u
#define CX4_PAGE_REGISTER 0x7F4Cu
#define READY_OBJECT_ACTIVE 0x1CF8u
#define READY_OBJECT_TYPE 0x1D02u
#define CAMERA_EVENT_X 0x1E62u
#define CAMERA_EVENT_Y 0x1E64u
#define PAUSE_OPENED 0x1F71u
#define SPRITE_COLUMNS_DIRTY 0x1E58u
#define TILE_COLUMNS_DIRTY 0x1E98u
#define PPU_STATUS 0x213Fu
#define PAL_CONSOLE 0x10u
#define SOUND_PAUSE 0xF1u
#define SLOW_TIME_ACTIVE 0x80u
#define TASK_WAIT_LAYER_3_ADDRESS 0x9371u
#define TASK_WAIT_LAYER_3_SLOT 0x50u

static void run_play_for_ever(Game *g) {
    for (;;) {
        g->x = obj8(g, PLAY_STATE);
        switch (g->x) {
        case 0u: init_new_game(g); break;
        case 2u: run_play(g); break;
        default: break;
        }
        yield_task(g);
    }
}

ROUTINE(start_new_game) {
    set_obj8(g, PLAY_STATE, 0u);
    set_obj8(g, PLAY_STEP, 0u);
    set_obj8(g, PLAY_SUB_STEP, 0u);
    set_obj8(g, SCENE_PAGE_D3, 0u);
    run_play_for_ever(g);
}

ROUTINE(play_loop) {
    run_play_for_ever(g);
}

static void set_play_state(Game *g, uint8_t state, uint8_t step, uint8_t sub_step) {
    set_obj8(g, PLAY_STATE, state);
    set_obj8(g, PLAY_STEP, step);
    set_obj8(g, PLAY_SUB_STEP, sub_step);
}

static void set_step(Game *g, uint8_t step, uint8_t sub_step) {
    set_obj8(g, PLAY_STEP, step);
    set_obj8(g, PLAY_SUB_STEP, sub_step);
}

ROUTINE(init_new_game) {
    static const uint32_t cleared[] = {
        WRAM_STAGE, WRAM_FINAL_STAGE, WRAM_STORY_SCENES, ENDING_FLAGS_UNKNOWN, WRAM_UPPERCUT,
        WRAM_ENDING_STARTED, WRAM_MAP_CURSOR, WRAM_HUNTER_STATE, WRAM_HUNTER_STATE + 1u,
        WRAM_HUNTER_STATE + 2u, WRAM_REMATCHES_WON,
    };
    unsigned i;
    for (i = 0u; i < sizeof cleared / sizeof cleared[0]; i++) {
        set_ram8(g, cleared[i], 0u);
    }
    set_ram8(g, WRAM_LIVES, 2u);
    set_ram8(g, WRAM_MAX_HEALTH, 0x10u);
    set_ram8(g, WRAM_ARMOUR, 0u);
    set_ram8(g, WRAM_OPENING_DONE, 0u);
    set_ram8(g, WRAM_STAGE_STARTED, 0u);
    set_ram8(g, WRAM_HEART_TANKS, 0u);
    set_ram16(g, WRAM_SUB_TANKS, 0u);
    set_ram16(g, WRAM_SUB_TANKS + 2u, 0u);
    clear_weapon_energy(g);
    set_ram8(g, NEW_GAME_FLAGS, 0x40u);
    set_play_state(g, 2u, 0u, 0u);
    set_a8(g, 2u);
    reset_screen(g);
}

ROUTINE(run_play) {
    g->x = obj8(g, PLAY_STEP);
    switch (g->x) {
    case 0x0u: open_stage_select(g); break;
    case 0x2u: run_stage_intro(g); break;
    case 0x4u: run_stage(g); break;
    case 0x6u: run_ending_step(g); break;
    case 0x8u: play_nothing(g); break;
    case 0xAu: run_game_over_step(g); break;
    default: break;
    }
}

ROUTINE(open_stage_select) {
    g->x = obj8(g, PLAY_SUB_STEP);
    if (g->x == 0u) {
        bump_obj8(g, PLAY_SUB_STEP, 1);
        reset_display(g);
        clear_objects(g);
        clear_hdma(g);
        clear_screen(g);
        set_a8(g, ram8(g, WRAM_OPENING_DONE));
        if ((uint8_t)g->a == 0u) {
            set_ram8(g, WRAM_STAGE, 0u);
            set_ram8(g, WRAM_ARMOUR, 0u);
            set_a8(g, 2u);
            set_step(g, 2u, 0u);
            set_obj8(g, SCENE_PAGE_D3, 0u);
            set_obj8(g, SCENE_PAGE_D4, 0u);
            set_obj8(g, SCENE_PAGE_D5, 0u);
            set_ram8(g, SCENE_COUNTERS, 0u);
            set_ram8(g, SCENE_COUNTERS + 1u, 0u);
            set_ram8(g, SCENE_COUNTERS + 2u, 0u);
            return;
        }
    }
    run_stage_select(g);
}

ROUTINE(run_stage_intro) {
    g->x = obj8(g, PLAY_SUB_STEP);
    switch (g->x) {
    case 0u: stage_intro_check(g); break;
    case 2u: stage_intro_show_boss(g); break;
    case 4u: stage_intro_load(g); break;
    default: break;
    }
}

static bool boss_intro_skipped(Game *g) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    g->x = stage;
    if (stage == 0u || rom8(g, STAGE_INTRO_CHECK_DATA + stage) == 0u) {
        return true;
    }
    count_weapons(g);
    g->x = ram8(g, WRAM_STAGE);
    set_a8(g, (uint8_t)(g->a & rom8(g, STAGE_INTRO_CHECK_DATA_2 + g->x)));
    return (uint8_t)g->a != 0u;
}

ROUTINE(stage_intro_check) {
    set_ram8(g, WRAM_SKIP_WEAPON_GET, 0u);
    if (boss_intro_skipped(g)) {
        set_ram8(g, WRAM_SKIP_WEAPON_GET, 1u);
        set_a8(g, 4u);
        set_obj8(g, PLAY_SUB_STEP, 4u);
    } else {
        set_a8(g, 2u);
        set_obj8(g, PLAY_SUB_STEP, 2u);
    }
}

ROUTINE(stage_intro_show_boss) {
    run_boss_intro(g);
}

ROUTINE(stage_intro_load) {
    uint8_t set;
    set_ram8(g, WRAM_BG_MODE, 0x09u);
    set_ram8(g, CURRENT_INTRO, 1u);
    reset_screen(g);
    load_palettes(g, 0x12u);
    yield_task(g);
    g->x = 1u;
    clear_tilemap(g);
    load_graphics(g, 0x20u);
    yield_task(g);
    set = (uint8_t)(ram8(g, WRAM_STAGE) * 2u + 4u);
    set_a8(g, set);
    load_graphics(g, set);
    set_ram8(g, WRAM_CHECKPOINT, 0u);
    if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
        set_ram8(g, WRAM_CHECKPOINT, 3u);
    }
    refill_weapons(g);
    set_a8(g, 4u);
    set_step(g, 4u, 0u);
    set_obj8(g, SCENE_PAGE_D3, 0u);
}

ROUTINE(run_stage) {
    g->x = obj8(g, PLAY_SUB_STEP);
    switch (g->x) {
    case 0x0u: stage_load(g); break;
    case 0x2u: stage_fade_in(g); break;
    case 0x4u: stage_play(g); break;
    case 0x6u: stage_player_died(g); break;
    case 0x8u: stage_clear_wait(g); break;
    case 0xAu: run_stage_exit(g); break;
    case 0xCu: play_nothing(g); break;
    case 0xEu: run_section_change(g); break;
    default: break;
    }
}

static void save_demo_seed(Game *g) {
    set_ram8(g, WRAM_DEMO_STATE, 0u);
    set_ram16(g, DEMO_SEED, ram16(g, WRAM_RANDOM_SEED));
}

static void begin_stage_load(Game *g) {
    g->x = 0u;
    set_a8(g, 2u);
    cx4_load_page(g);
    reg_write8(g, CX4_PAGE_REGISTER, 1u);
    bump_obj8(g, SCENE_PAGE_D3, 1);
    clear_both_tilemaps(g);
    load_graphics(g, 0x20u);
    clear_screen(g);
    yield_task(g);
    save_demo_seed(g);
    load_graphics(g, 0x2Au);
    yield_task(g);
    if (ram8(g, WRAM_STAGE_STARTED) == 0u) {
        clear_spawn_flags(g);
    }
    load_stage_full_health(g);
    set_ram8(g, WRAM_STAGE_STARTED, 1u);
    start_camera_below(g);
}

static void play_stage_song(Game *g) {
    if (ram8(g, WRAM_FINAL_STAGE) == 4u && ram8(g, WRAM_STAGE) == 5u) {
        set_a8(g, 0x2Bu);
    } else {
        g->x = ram8(g, WRAM_STAGE);
        set_a8(g, rom8(g, STAGE_LOAD_DATA + g->x));
    }
    sound_play_song(g);
}

ROUTINE(stage_load) {
    g->x = obj8(g, SCENE_PAGE_D3);
    if (g->x == 0u) {
        begin_stage_load(g);
        return;
    }
    if (!camera_arrived(g)) {
        return;
    }
    place_player(g);
    set_obj8(g, PLAY_SUB_STEP, 2u);
    set_obj8(g, SCENE_PAGE_D3, 0u);
    play_stage_song(g);
}

static void begin_stage_fade_in(Game *g) {
    bump_obj8(g, SCENE_PAGE_D3, 1);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    reg_write16(g, SRAM_RANDOM_SEED, ram16(g, WRAM_RANDOM_SEED));
    draw_sprites(g);
    bump8(g, READY_OBJECT_ACTIVE, 1);
    set_ram8(g, READY_OBJECT_TYPE, 0x0Au);
    set_a8(g, (uint8_t)(ram8(g, WRAM_STAGE) | ram8(g, WRAM_SECTION_DATA)));
    if ((uint8_t)g->a == 0u) {
        with_page_kept(g, update_camera);
        set_ram8(g, WRAM_CAMERA_TARGET_MIN_X + 1u, 5u);
        set_ram8(g, CAMERA_EVENT_Y, 4u);
        set_ram8(g, CAMERA_EVENT_X, 4u);
    } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
        set_ram8(g, READY_OBJECT_ACTIVE, 0u);
    }
    set_camera_window(g, 0x60u, 0x80u, 0x80u, 0x80u);
    start_fade_in(g);
}

static void run_layers(Game *g) {
    update_effects(g);
    update_camera(g);
    update_back_layer(g);
}

ROUTINE(stage_fade_in) {
    g->x = obj8(g, SCENE_PAGE_D3);
    if (g->x == 0u) {
        begin_stage_fade_in(g);
        return;
    }
    with_page_kept(g, run_layers);
    draw_sprites(g);
    if (ram8(g, READY_OBJECT_ACTIVE) == 0u) {
        set_obj8(g, PLAY_SUB_STEP, 4u);
        set_obj8(g, SCENE_PAGE_D3, 0u);
        bump8(g, WRAM_BOSS_MUSIC_ON, 1);
    }
}

static void open_stage_pause(Game *g) {
    uint8_t request = ram8(g, WRAM_PAUSE_REQUEST);
    if ((request & 0x80u) == 0u) {
        run_pause_menu(g);
        return;
    }
    set_a8(g, (uint8_t)(request >> 1));
    if ((request & 1u) != 0u) {
        set_obj8(g, PLAY_SUB_STEP, 0x0Au);
        set_obj8(g, SCENE_PAGE_D3, 0u);
        set_a8(g, 0x0Au);
        set_ram8(g, WRAM_SKIP_WEAPON_GET, 0x0Au);
        return;
    }
    set_ram8(g, PAUSE_OPENED, 1u);
    load_draw_lists(g);
    if ((ram8(g, WRAM_PAUSE_REQUEST) & 0x40u) != 0u) {
        reload_weapon_graphics(g);
    }
    draw_sprites(g);
    set_ram8(g, WRAM_PAUSE_REQUEST, 0u);
    set_a8(g, obj8(g, SCENE_TIMER));
    set_ram8(g, WRAM_NMI_MODE, (uint8_t)g->a);
    set_a8(g, ram8(g, WRAM_STAGE));
    if ((uint8_t)g->a == 2u) {
        fade_in_from_pause(g);
        return;
    }
    g->x = 1u;
    g->y = 2u;
    fade_in_step(g);
}

ROUTINE(stage_play) {
    uint8_t slow = ram8(g, WRAM_SLOW_TIME);
    if ((slow & SLOW_TIME_ACTIVE) != 0u) {
        set_ram8(g, WRAM_SLOW_TIME, (uint8_t)((slow + 1u) | SLOW_TIME_ACTIVE));
        set_a8(g, (uint8_t)(ram8(g, WRAM_SLOW_TIME) & ram8(g, WRAM_SLOW_TIME_MASK)));
        if ((uint8_t)g->a != 0u) {
            return;
        }
    }
    if (ram8(g, WRAM_FREEZE_PLAYER) == 0u) {
        read_player_pad(g);
    }
    if (ram8(g, WRAM_PAUSE_REQUEST) != 0u) {
        open_stage_pause(g);
        return;
    }
    random(g);
    update_objects(g);
    spawn_on_scroll(g);
    check_pause(g);
    draw_sprites(g);
    set_ram8(g, PAUSE_OPENED, 0u);
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH));
    if ((uint8_t)g->a == 0u) {
        set_obj8(g, PLAY_SUB_STEP, 6u);
        set_obj8(g, SCENE_TIMER, 0xF0u);
        set_ram16(g, WRAM_PLAYER_PAD_HELD, 0u);
        set_ram16(g, WRAM_PLAYER_PAD_LAST, 0u);
        set_ram16(g, WRAM_PLAYER_PAD_PRESSED, 0u);
        return;
    }
    set_a8(g, ram8(g, WRAM_STAGE_END));
    if ((uint8_t)g->a == 0u) {
        return;
    }
    if ((g->a & 0x80u) != 0u) {
        set_obj8(g, PLAY_SUB_STEP, 0x0Eu);
        set_ram8(g, WRAM_FREEZE_PLAYER, 0u);
        set_a8(g, 0x0Eu);
        return;
    }
    set_obj8(g, PLAY_SUB_STEP, 8u);
    set_ram8(g, WRAM_FREEZE_PLAYER, 0u);
    set_obj8(g, SCENE_TIMER, 0xE0u);
    set_obj8(g, SCENE_TIMER_HIGH, 0x01u);
    set_a8(g, 0x01u);
}

static bool death_shown(Game *g) {
    bump_obj8(g, SCENE_TIMER, -1);
    if (obj8(g, SCENE_TIMER) == 0u) {
        return true;
    }
    bump8(g, WRAM_FRAME_COUNTER, 1);
    update_objects(g);
    spawn_on_scroll(g);
    draw_sprites(g);
    set_a8(g, ram8(g, WRAM_DEATH_DONE));
    return (uint8_t)g->a != 0u;
}

ROUTINE(stage_player_died) {
    if (!death_shown(g)) {
        return;
    }
    g->y = 4u;
    sound_fade_out(g);
    set_a8(g, SOUND_PAUSE);
    sound_queue(g);
    set_a8(g, 0x04u);
    task_stop_mask(g);
    if (ram8(g, WRAM_LIVES) == 0u) {
        set_step(g, 0x0Au, 0u);
        set_obj8(g, SCENE_PAGE_D3, 0u);
        return;
    }
    bump8(g, WRAM_LIVES, -1);
    set_step(g, 4u, 0u);
    set_obj8(g, SCENE_PAGE_D3, 0u);
    fade_out(g);
    set_a8(g, ram8(g, WRAM_STAGE));
    if ((uint8_t)g->a == 0x0Cu) {
        set_ram8(g, WRAM_CHECKPOINT, 1u);
    }
    reset_screen(g);
}

ROUTINE(stage_clear_wait) {
    uint16_t timer = (uint16_t)(obj16(g, SCENE_TIMER) - 1u);
    set_obj16(g, SCENE_TIMER, timer);
    if (timer != 0u) {
        update_objects(g);
        draw_sprites(g);
        set_a8(g, ram8(g, WRAM_STAGE_END));
        if ((g->a & 0x80u) == 0u) {
            return;
        }
    }
    if ((reg_read8(g, PPU_STATUS) & PAL_CONSOLE) != 0u) {
        for (;;) {
            wait_a_little(g);
        }
    }
    set_a8(g, 0x0Au);
    set_obj8(g, PLAY_SUB_STEP, 0x0Au);
    set_obj8(g, SCENE_PAGE_D3, 0u);
}

ROUTINE(run_stage_exit) {
    g->x = obj8(g, SCENE_PAGE_D3);
    switch (g->x) {
    case 0x00u: stage_exit_start(g); break;
    case 0x02u: stage_exit_choose_scene(g); break;
    case 0x04u:
    case 0x0Cu:
    case 0x12u:
    case 0x18u:
    case 0x1Eu: stage_exit_scroll_in(g); break;
    case 0x06u:
    case 0x0Eu:
    case 0x14u:
    case 0x1Au:
    case 0x20u: stage_exit_fade_in(g); break;
    case 0x08u:
    case 0x10u:
    case 0x16u:
    case 0x1Cu:
    case 0x22u: stage_exit_play_scene(g); break;
    case 0x0Au: stage_exit_text_wait(g); break;
    default: break;
    }
}

ROUTINE(stage_exit_start) {
    set_ram8(g, WRAM_STAGE_STARTED, 0u);
    set_obj8(g, SCENE_PAGE_D3, 2u);
    g->y = 2u;
    sound_fade_out(g);
    set_obj8(g, SCENE_TIMER, 0x3Cu);
    set_a8(g, 0x3Cu);
}

static void enter_scene(Game *g, uint8_t state) {
    set_a8(g, state);
    set_obj8(g, SCENE_PAGE_D3, state);
}

static void mark_story(Game *g, uint8_t flags) {
    set_ram8(g, WRAM_STORY_SCENES, ram8(g, WRAM_STORY_SCENES) | flags);
}

static void sigma_scene(Game *g) {
    set_a8(g, 0x2Cu);
    sound_play_song(g);
    load_stage_5_scene(g);
    enter_scene(g, 0x0Cu);
}

static void hunter_scene(Game *g) {
    set_a8(g, 0x31u);
    sound_play_song(g);
    load_stage_3_scene(g);
    set_a8(g, 0x40u);
    mark_story(g, 0x40u);
    enter_scene(g, 0x1Eu);
}

static void last_part_scene(Game *g) {
    uint8_t all = (uint8_t)(ram8(g, WRAM_HUNTER_STATE) & ram8(g, WRAM_HUNTER_STATE + 1u) & ram8(g, WRAM_HUNTER_STATE + 2u));
    g->x = (all & 0x80u) != 0u ? 0x31u : 0x2Cu;
    set_a8(g, (uint8_t)g->x);
    sound_play_song(g);
    load_stage_3_scene(g);
    set_a8(g, 0xE0u);
    mark_story(g, 0xE0u);
    enter_scene(g, 0x18u);
}

static void show_passwords(Game *g) {
    run_password_display(g);
    set_step(g, 0u, 0u);
}

static uint8_t hunter_parts(const Game *g) {
    return (uint8_t)(ram8(g, WRAM_HUNTER_STATE) | ram8(g, WRAM_HUNTER_STATE + 1u) | ram8(g, WRAM_HUNTER_STATE + 2u));
}

static void choose_story_scene(Game *g) {
    count_weapons(g);
    g->y = (uint8_t)g->a;
    if (g->y == 0u && (ram8(g, WRAM_STORY_SCENES) & 0x40u) == 0u) {
        load_stage_5_scene(g);
        return;
    }
    set_a8(g, obj8(g, 0x01u));
    if ((uint8_t)g->a == 2u && hunter_parts(g) == 0u) {
        sigma_scene(g);
        return;
    }
    count_weapons(g);
    if (g->z && ram8(g, WRAM_FINAL_STAGE) == 0u && (ram8(g, WRAM_STORY_SCENES) & 0x80u) == 0u) {
        last_part_scene(g);
        return;
    }
    set_a8(g, (uint8_t)(ram8(g, WRAM_HUNTER_STATE) & ram8(g, WRAM_HUNTER_STATE + 1u) & ram8(g, WRAM_HUNTER_STATE + 2u)));
    if ((g->a & 0x80u) != 0u) {
        set_a8(g, hunter_parts(g));
        if ((g->a & 0x40u) != 0u) {
            hunter_scene(g);
            return;
        }
    }
    show_passwords(g);
}

ROUTINE(stage_exit_choose_scene) {
    bump_obj8(g, SCENE_TIMER, -1);
    if (obj8(g, SCENE_TIMER) != 0u) {
        return;
    }
    set_obj8(g, SCENE_PAGE_D3, 4u);
    set_obj8(g, SCENE_TIMER, 0x3Cu);
    fade_out(g);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    prepare_scene(g);
    set_a8(g, ram8(g, WRAM_SKIP_WEAPON_GET));
    if ((uint8_t)g->a == 0u) {
        run_weapon_get(g);
    }
    prepare_scene(g);
    set_a8(g, ram8(g, WRAM_FINAL_STAGE));
    if ((uint8_t)g->a == 5u) {
        start_ending(g);
        return;
    }
    choose_story_scene(g);
}

ROUTINE(load_stage_5_scene) {
    set_ram8(g, WRAM_STAGE, 5u);
    set_a8(g, 0x40u);
    mark_story(g, 0x40u);
    set_ram8(g, WRAM_SECTION_DATA, 0u);
    set_a8(g, 0x2Cu);
    sound_play_song(g);
    prepare_scene(g);
    load_graphics(g, 0x0Eu);
    set_ram8(g, WRAM_CHECKPOINT, 5u);
    yield_task(g);
    load_scene(g);
}

ROUTINE(start_ending) {
    set_step(g, 6u, 0u);
    set_obj8(g, SCENE_PAGE_D3, 0u);
    set_obj8(g, SCENE_PAGE_D4, 0u);
    set_obj8(g, SCENE_PAGE_D5, 0u);
    set_a8(g, 1u);
    set_ram8(g, WRAM_ENDING_STARTED, 1u);
}

ROUTINE(show_stage_exit_text) {
    prepare_scene(g);
    set_ram8(g, WRAM_FINAL_STAGE, 0u);
    set_ram8(g, WRAM_ENDING_STARTED, 0u);
    set_obj8(g, SCENE_PAGE_D3, 0x0Au);
    set_obj8(g, SCENE_TIMER, 0x3Cu);
    set_a8(g, 3u);
    draw_text(g);
    fade_in(g);
}

ROUTINE(stage_exit_text_wait) {
    bump_obj8(g, SCENE_TIMER, -1);
    if (obj8(g, SCENE_TIMER) != 0u) {
        return;
    }
    fade_out(g);
    main_loop(g);
}

ROUTINE(stage_exit_scroll_in) {
    if (!camera_arrived(g)) {
        return;
    }
    place_player(g);
    set_camera_window(g, 0u, 0xE0u, 0u, 0xE0u);
    bump_obj8(g, SCENE_PAGE_D3, 2);
    start_fade_in(g);
}

static void lock_controls(Game *g) {
    set_a8(g, 1u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1u);
    set_ram8(g, WRAM_PAUSE_OFF, 1u);
}

ROUTINE(stage_exit_fade_in) {
    if ((obj8(g, WRAM_BRIGHTNESS) & 0x0Fu) == 0x0Fu) {
        bump_obj8(g, SCENE_PAGE_D3, 2);
    }
    lock_controls(g);
    update_objects(g);
    draw_sprites(g);
}

ROUTINE(stage_exit_play_scene) {
    bump8(g, WRAM_FRAME_COUNTER, 1);
    read_player_pad(g);
    lock_controls(g);
    update_objects(g);
    draw_sprites(g);
    set_a8(g, ram8(g, WRAM_STAGE_END));
    if ((g->a & 0x80u) == 0u) {
        return;
    }
    g->y = 2u;
    sound_fade_out(g);
    fade_out(g);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    set_a8(g, obj8(g, SCENE_PAGE_D3));
    if ((uint8_t)g->a != 0x10u) {
        prepare_scene(g);
        show_passwords(g);
        return;
    }
    set_obj8(g, SCENE_PAGE_D3, 0x12u);
    set_a8(g, 0x31u);
    sound_play_song(g);
    set_ram8(g, WRAM_STAGE, 3u);
    set_ram8(g, WRAM_CHECKPOINT, 4u);
    prepare_scene(g);
    load_graphics(g, 0x0Au);
    yield_task(g);
    load_scene(g);
}

ROUTINE(run_section_change) {
    g->x = obj8(g, SCENE_PAGE_D3);
    switch (g->x) {
    case 0u: section_change_load(g); break;
    case 2u: section_change_scroll_in(g); break;
    case 4u: section_change_fade_in(g); break;
    default: break;
    }
}

ROUTINE(section_change_load) {
    set_obj8(g, SCENE_PAGE_D3, 2u);
    fade_out(g);
    set_a8(g, SOUND_PAUSE);
    sound_queue(g);
    set_a8(g, 0x20u);
    task_stop_mask(g);
    clear_both_tilemaps(g);
    set_ram8(g, WRAM_PART_LIST, ram8(g, WRAM_PLAYER_HEALTH));
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH));
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    load_graphics(g, 0x20u);
    clear_screen(g);
    yield_task(g);
    save_demo_seed(g);
    load_stage(g);
    set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PART_LIST));
    set_a8(g, ram8(g, WRAM_PART_LIST));
    draw_sprites(g);
    start_camera_below(g);
}

ROUTINE(section_change_scroll_in) {
    if (!camera_arrived(g)) {
        return;
    }
    reg_write16(g, SRAM_RANDOM_SEED, ram16(g, WRAM_RANDOM_SEED));
    set_camera_window(g, 0x60u, 0x80u, 0x80u, 0x80u);
    place_player(g);
    set_a8(g, 4u);
    set_obj8(g, SCENE_PAGE_D3, 4u);
    if (ram8(g, WRAM_STAGE) == 0x0Cu && ram8(g, WRAM_CHECKPOINT) == 9u) {
        g->a = TASK_WAIT_LAYER_3_ADDRESS;
        g->x = TASK_WAIT_LAYER_3_SLOT;
        task_start_long(g);
        start_layer_3_scene(g);
    }
    start_fade_in(g);
}

ROUTINE(section_change_fade_in) {
    with_page_kept(g, run_layers);
    draw_sprites(g);
    set_a8(g, (uint8_t)(obj8(g, WRAM_BRIGHTNESS) & 0x0Fu));
    if ((uint8_t)g->a == 0x0Fu) {
        set_obj8(g, PLAY_SUB_STEP, 4u);
        set_obj8(g, SCENE_PAGE_D3, 0u);
        bump8(g, WRAM_BOSS_MUSIC_ON, 1);
        g->x = 0x40u;
        task_stop(g);
    }
}

ROUTINE(run_ending_step) {
    run_ending(g);
}

ROUTINE(play_nothing) {
    (void)g;
}

ROUTINE(run_game_over_step) {
    fade_out(g);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    set_ram8(g, WRAM_STAGE_STARTED, 0u);
    set_ram8(g, WRAM_REMATCHES_WON, 0u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    reset_display(g);
    clear_hdma(g);
    g->x = 0x10u;
    g->y = 0u;
    load_palette_set_at(g);
    load_palettes(g, 0x12u);
    yield_task(g);
    reset_screen(g);
    run_password_display(g);
    set_ram8(g, WRAM_LIVES, 2u);
    set_a8(g, 2u);
    set_step(g, 0u, 0u);
    set_obj8(g, SCENE_PAGE_D3, 0u);
}

ROUTINE(load_stage_full_health) {
    set_ram8(g, WRAM_PLAYER_HEALTH, 0xA0u);
    load_stage(g);
}

static bool stage_is(const Game *g, uint8_t stage) {
    return ram8(g, WRAM_STAGE) == stage;
}

static void load_and_yield(Game *g, uint8_t set) {
    load_graphics(g, set);
    yield_task(g);
}

static void load_two_layers(Game *g, uint8_t first, uint8_t second) {
    set_obj8(g, WRAM_MAIN_LAYERS, 0x13u);
    load_and_yield(g, first);
    load_and_yield(g, second);
}

static void load_stage_graphics(Game *g) {
    load_and_yield(g, 0x20u);
    if (stage_is(g, 0x02u)) {
        load_two_layers(g, 0x68u, 0x6Eu);
    }
    if (stage_is(g, 0x03u) || stage_is(g, 0x0Au) || (stage_is(g, 0x0Cu) && ram8(g, WRAM_SECTION_DATA) == 4u)) {
        load_two_layers(g, 0x6Au, 0x22u);
    }
    if (stage_is(g, 0x04u)) {
        set_ram8(g, WRAM_BG_MODE, 1u);
        load_and_yield(g, 0x3Au);
        load_and_yield(g, 0x3Cu);
    }
    if (stage_is(g, 0x05u)) {
        set_obj8(g, WRAM_MAIN_LAYERS, 0x13u);
        build_picture_tilemap(g);
    }
    if (stage_is(g, 0x07u) && ram8(g, WRAM_ENDING_STARTED) == 0u) {
        load_two_layers(g, 0x76u, 0x74u);
    }
    if (stage_is(g, 0x08u) || (stage_is(g, 0x0Cu) && ram8(g, WRAM_SECTION_DATA) == 9u)) {
        set_obj8(g, WRAM_MAIN_LAYERS, 0x13u);
        load_and_yield(g, 0x30u);
        load_graphics(g, 0x32u);
    }
    yield_task(g);
}

static void draw_back_screen_further(Game *g) {
    set_ram16(g, WRAM_BACK_LAYER_X, (uint16_t)(ram16(g, WRAM_BACK_LAYER_X) + 0x100u));
    draw_back_screen(g);
    yield_task(g);
    set_ram16(g, WRAM_BACK_LAYER_X, (uint16_t)(ram16(g, WRAM_BACK_LAYER_X) + 0xFF00u));
}

static void load_palettes_at(Game *g, uint16_t at, uint16_t set) {
    g->x = at;
    g->y = set;
    load_palette_set_at(g);
}

static void load_stage_screens(Game *g) {
    load_stage_maps(g);
    g->x = 0u;
    clear_tilemap(g);
    yield_task(g);
    start_camera(g);
    draw_front_screen(g);
    draw_back_screen(g);
    yield_task(g);
    if (stage_is(g, 0x00u)) {
        set_obj8(g, WRAM_MAIN_LAYERS, 0x13u);
        if (ram8(g, WRAM_SECTION_DATA) == 0u) {
            draw_back_screen_further(g);
        }
    }
    if (stage_is(g, 0x07u) && (ram8(g, WRAM_CHECKPOINT) == 4u || ram8(g, WRAM_CHECKPOINT) == 3u)) {
        draw_back_screen_further(g);
    }
}

static void read_stage_section(Game *g) {
    static const uint32_t tables[] = {
        STAGE_SECTIONS, LOAD_STAGE_SECTION_DATA, LOAD_STAGE_SECTION_DATA_2, LOAD_STAGE_SECTION_DATA_3,
    };
    unsigned i;
    find_checkpoint(g);
    for (i = 0u; i < 4u; i++) {
        set_ram8(g, WRAM_SECTION_DATA + i, rom8(g, tables[i] + g->x));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(load_stage) {
    set_ram8(g, WRAM_BG_MODE, 0x09u);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    read_stage_section(g);
    set_ram8(g, WRAM_DEATH_DONE, 0u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
    clear_tile_tables(g);
    load_stage_graphics(g);
    load_palettes(g, (uint8_t)(ram8(g, WRAM_STAGE) * 2u + 0x60u));
    load_stage_screens(g);
    load_palettes_at(g, 0x10u, 0x00u);
    load_palettes_at(g, 0x30u, 0x40u);
    load_graphics(g, 0x00u);
    load_palettes_at(g, 0x20u, 0x1Cu);
    load_palettes(g, 0xA0u);
    yield_task(g);
    start_load_section_sprites(g);
    do {
        yield_task(g);
    } while (ram8(g, TASK_SLOT_1) != 0u);
    start_load_section_tiles(g);
    do {
        yield_task(g);
    } while (ram8(g, TASK_SLOT_2) != 0u);
    load_section_palettes(g);
    bump8(g, SPRITE_COLUMNS_DIRTY, 1);
    bump8(g, TILE_COLUMNS_DIRTY, 1);
    build_spawn_columns(g);
    g->x = 0u;
    clear_tilemap(g);
    yield_task(g);
}
