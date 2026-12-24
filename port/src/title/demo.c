#include "common.h"

#define DEMO_SEED 0x18406u
#define DEMO_STAGE_CHECKPOINT 0x1840Cu
#define DEMO_FINISHED 0x04u
#define CX4_PAGE_REGISTER 0x7F4Cu
#define READY_OBJECT_ACTIVE 0x1CF8u
#define READY_OBJECT_TYPE 0x1D02u
#define CAMERA_EVENT_X 0x1E62u
#define CAMERA_EVENT_Y 0x1E64u
#define DEMO_UNFROZEN 0x1E18u
#define PAUSE_OPENED 0x1F71u
#define SLOW_TIME_ACTIVE 0x80u
#define BAR_OFFSETS_E4 0x00E4u
#define BAR_OFFSETS_E7 0x00E7u
#define BAR_OFFSETS_E9 0x00E9u
#define BAR_OFFSETS_EB 0x00EBu

static void keep_page(Game *g, void (*routine)(Game *)) {
    uint16_t page = g->dp;
    routine(g);
    g->dp = page;
}

static void set_up_demo(Game *g) {
    set_obj8(g, SCENE_STATE, 2u);
    set_ram8(g, WRAM_ARMOUR, 0u);
    set_ram8(g, WRAM_MAX_HEALTH, 0x10u);
    set_ram8(g, WRAM_DEMO_STATE, 0u);
    set_ram8(g, WRAM_CHECKPOINT, ram8(g, DEMO_STAGE_CHECKPOINT));
    clear_both_tilemaps(g);
    set_display_defaults(g);
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    clear_screen(g);
}

ROUTINE(run_demo) {
    if (obj8(g, SCENE_STATE) == 0u) {
        set_up_demo(g);
        return;
    }
    g->x = obj8(g, SCENE_STEP);
    switch (g->x) {
    case 0u: demo_load_stage(g); break;
    case 2u: demo_fade_in(g); break;
    case 4u: demo_run(g); break;
    case 6u: demo_end(g); break;
    default: break;
    }
}

static void begin_demo_stage(Game *g) {
    uint16_t camera;
    g->x = 0u;
    set_a8(g, 2u);
    cx4_load_page(g);
    reg_write8(g, CX4_PAGE_REGISTER, 1u);
    set_obj8(g, SCENE_PHASE, (uint8_t)(obj8(g, SCENE_PHASE) + 1u));
    clear_both_tilemaps(g);
    load_graphics(g, 0x20u);
    clear_screen(g);
    yield_task(g);
    set_ram8(g, WRAM_DEMO_STATE, 0u);
    set_ram16(g, WRAM_RANDOM_SEED, ram16(g, DEMO_SEED));
    load_graphics(g, 0x2Au);
    yield_task(g);
    if (ram8(g, WRAM_STAGE_STARTED) == 0u) {
        clear_spawn_flags(g);
    }
    load_stage_full_health(g);
    camera = ram16(g, WRAM_CAMERA_Y);
    set_obj16(g, SCENE_TIMER, camera);
    set_ram16(g, WRAM_CAMERA_Y, (uint16_t)(camera - 0x100u));
    set_ram16(g, WRAM_CAMERA_LAST_Y, (uint16_t)(camera - 0x120u));
    g->a = (uint16_t)(camera - 0x120u);
}

ROUTINE(demo_load_stage) {
    uint16_t camera;
    uint16_t target;
    uint16_t page;
    g->x = obj8(g, SCENE_PHASE);
    if (g->x == 0u) {
        begin_demo_stage(g);
        return;
    }
    camera = (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x20u);
    target = obj16(g, SCENE_TIMER);
    set_ram16(g, WRAM_CAMERA_Y, camera);
    g->a = camera;
    if (camera == target || (uint16_t)(camera - target) >= 0x8000u) {
        spawn_on_scroll(g);
        return;
    }
    set_ram16(g, WRAM_CAMERA_Y, target);
    set_ram16(g, WRAM_CAMERA_LAST_Y, target);
    g->a = target;
    page = g->dp;
    g->dp = PLAYER_PAGE;
    place_player_at_checkpoint(g);
    g->dp = page;
    set_obj8(g, SCENE_STEP, 2u);
    set_obj8(g, SCENE_PHASE, 0u);
}

static void begin_demo_fade_in(Game *g) {
    set_obj8(g, SCENE_PHASE, (uint8_t)(obj8(g, SCENE_PHASE) + 1u));
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    draw_sprites(g);
    set_ram8(g, READY_OBJECT_ACTIVE, (uint8_t)(ram8(g, READY_OBJECT_ACTIVE) + 1u));
    set_ram8(g, READY_OBJECT_TYPE, 0x0Au);
    set_a8(g, (uint8_t)(ram8(g, WRAM_STAGE) | ram8(g, WRAM_SECTION_DATA)));
    if ((uint8_t)g->a == 0u) {
        keep_page(g, update_camera);
        set_ram8(g, WRAM_CAMERA_TARGET_MIN_X + 1u, 5u);
        set_ram8(g, CAMERA_EVENT_Y, 4u);
        set_ram8(g, CAMERA_EVENT_X, 4u);
    } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
        set_ram8(g, READY_OBJECT_ACTIVE, 0u);
    }
    set_ram16(g, WRAM_CAMERA_WINDOW_TOP, 0x60u);
    set_ram16(g, WRAM_CAMERA_WINDOW_BOTTOM, 0x80u);
    set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, 0x80u);
    set_ram16(g, WRAM_CAMERA_WINDOW_RIGHT, 0x80u);
    g->a = 0x80u;
    start_fade_in(g);
}

ROUTINE(demo_fade_in) {
    g->x = obj8(g, SCENE_PHASE);
    if (g->x == 0u) {
        begin_demo_fade_in(g);
        return;
    }
    {
        uint16_t page = g->dp;
        update_effects(g);
        update_camera(g);
        update_back_layer(g);
        g->dp = page;
    }
    draw_sprites(g);
    if (ram8(g, READY_OBJECT_ACTIVE) == 0u) {
        set_obj8(g, SCENE_STEP, 4u);
        set_obj8(g, SCENE_PHASE, 0u);
        set_ram8(g, WRAM_BOSS_MUSIC_ON, (uint8_t)(ram8(g, WRAM_BOSS_MUSIC_ON) + 1u));
    }
}

static void end_demo(Game *g) {
    set_obj8(g, SCREEN_STATE, 0u);
    set_obj8(g, SCENE_STATE, 0u);
    set_obj8(g, SCENE_STEP, 0u);
    set_obj8(g, SCENE_PHASE, 0u);
    g->x = 0x30u;
    task_stop(g);
    g->x = 0x40u;
    task_stop(g);
    fade_out(g);
}

static void finish_demo_frame(Game *g) {
    set_a8(g, ram8(g, WRAM_DEMO_STATE));
    if ((uint8_t)g->a != DEMO_FINISHED) {
        set_a8(g, ram8(g, WRAM_STAGE_END));
        if ((g->a & 0x80u) != 0u) {
            end_demo(g);
            return;
        }
        set_ram8(g, PAUSE_OPENED, 0u);
        set_a8(g, ram8(g, WRAM_PLAYER_HEALTH));
        if ((uint8_t)g->a != 0u) {
            return;
        }
    }
    set_obj8(g, SCENE_STEP, 6u);
    set_ram8(g, WRAM_PLAYER_PAD_HELD, 0u);
    set_ram8(g, WRAM_PLAYER_PAD_LAST, 0u);
    set_ram8(g, WRAM_PLAYER_PAD_PRESSED, 0u);
}

static void open_pause(Game *g) {
    if ((ram8(g, WRAM_PAUSE_REQUEST) & 0x80u) == 0u) {
        run_pause_menu(g);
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
    g->x = 1u;
    g->y = 2u;
    fade_in_step(g);
}

static void demo_frame(Game *g) {
    uint8_t slow = ram8(g, WRAM_SLOW_TIME);
    if ((slow & SLOW_TIME_ACTIVE) != 0u) {
        set_ram8(g, WRAM_SLOW_TIME, (uint8_t)((slow + 1u) | SLOW_TIME_ACTIVE));
        set_a8(g, (uint8_t)(ram8(g, WRAM_SLOW_TIME) & ram8(g, WRAM_SLOW_TIME_MASK)));
        if ((uint8_t)g->a != 0u) {
            return;
        }
    }
    if (ram8(g, WRAM_FREEZE_PLAYER) == 0u) {
        read_demo_pad(g);
    }
    set_a8(g, ram8(g, WRAM_PAUSE_REQUEST));
    if ((uint8_t)g->a != 0u) {
        open_pause(g);
        return;
    }
    random(g);
    update_objects(g);
    spawn_on_scroll(g);
    check_pause(g);
    draw_sprites(g);
    finish_demo_frame(g);
}

ROUTINE(demo_run) {
    set_ram8(g, DEMO_UNFROZEN, 1u);
    demo_frame(g);
}

ROUTINE(demo_draw_unless_frozen) {
    if (ram8(g, DEMO_UNFROZEN) == 0u) {
        draw_sprites(g);
    }
    finish_demo_frame(g);
}

ROUTINE(demo_reset_bar_and_run) {
    set_obj16(g, BAR_OFFSETS_E4, 0u);
    set_obj16(g, BAR_OFFSETS_E7, 0u);
    set_obj16(g, BAR_OFFSETS_E9, 0u);
    set_obj16(g, BAR_OFFSETS_EB, 0u);
    demo_frame(g);
}

ROUTINE(demo_nothing) {
    (void)g;
}

ROUTINE(demo_end) {
    set_ram8(g, WRAM_FRAME_COUNTER, (uint8_t)(ram8(g, WRAM_FRAME_COUNTER) + 1u));
    update_objects(g);
    spawn_on_scroll(g);
    draw_sprites(g);
    set_a8(g, ram8(g, WRAM_DEMO_STATE));
    if ((uint8_t)g->a == DEMO_FINISHED || ram8(g, WRAM_DEATH_DONE) != 0u) {
        end_demo(g);
    }
}
