#include "common.h"

#define CAMERA_EVENT_X 0x1E62u
#define CAMERA_EVENT_Y 0x1E64u
#define BOSS_SCENE_STEP 0x1E59u

static void next_scene_state(Game *g) {
    set_obj8(g, SCENE_STATE, (uint8_t)(obj8(g, SCENE_STATE) + 2u));
}

ROUTINE(attract_mode_start) {
    set_obj8(g, SCREEN_STATE, 2u);
    set_obj8(g, SCENE_STATE, 0u);
    set_obj8(g, SCENE_TIMER, 0x3Cu);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    set_obj8(g, WRAM_HDMA_ENABLE, 0u);
    reset_screen(g);
}

ROUTINE(run_opening) {
    g->x = obj8(g, SCENE_STATE);
    switch (g->x) {
    case 0x00u: opening_load_arrival(g); break;
    case 0x02u:
    case 0x0Au:
    case 0x12u:
    case 0x1Au: opening_scroll_in(g); break;
    case 0x04u:
    case 0x0Cu:
    case 0x14u:
    case 0x1Cu: opening_play_scene(g); break;
    case 0x06u:
    case 0x0Eu:
    case 0x16u:
    case 0x1Eu: opening_fade_scene(g); break;
    case 0x08u: opening_load_second_scene(g); break;
    case 0x10u: opening_load_third_scene(g); break;
    case 0x18u: opening_load_fourth_scene(g); break;
    case 0x20u: opening_end(g); break;
    default: break;
    }
}

ROUTINE(opening_load_arrival) {
    fade_out(g);
    set_obj8(g, SCENE_STATE, 2u);
    prepare_scene(g);
    set_ram8(g, WRAM_STAGE, 0u);
    set_ram8(g, WRAM_ARMOUR, 0u);
    load_graphics(g, 0x04u);
    set_ram8(g, WRAM_CHECKPOINT, 3u);
    yield_task(g);
    set_a8(g, 0u);
    start_scene_text(g);
    set_a8(g, 0x25u);
    sound_play_song(g);
    load_scene(g);
}

static void start_scrolled_scene(Game *g) {
    uint16_t page = g->dp;
    update_camera(g);
    update_effects(g);
    update_effects(g);
    update_effects(g);
    g->dp = page;
    set_ram16(g, WRAM_CAMERA_WINDOW_TOP, 0u);
    set_ram16(g, WRAM_CAMERA_WINDOW_BOTTOM, 0xE0u);
    set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, 0u);
    set_ram16(g, WRAM_CAMERA_WINDOW_RIGHT, 0xE0u);
    g->a = 0xE0u;
    set_a8(g, obj8(g, SCENE_STATE));
    if ((uint8_t)g->a == 2u) {
        set_ram8(g, WRAM_CAMERA_TARGET_MIN_X + 1u, 0x1Fu);
        set_a8(g, 3u);
        set_ram8(g, CAMERA_EVENT_Y, 3u);
        set_ram8(g, CAMERA_EVENT_X, 3u);
    }
    next_scene_state(g);
    set_a8(g, 1u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1u);
    set_ram8(g, WRAM_PAUSE_OFF, 1u);
    start_fade_in(g);
}

ROUTINE(opening_scroll_in) {
    uint16_t camera = (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x20u);
    uint16_t target = obj16(g, SCENE_TIMER);
    set_ram16(g, WRAM_CAMERA_Y, camera);
    g->a = camera;
    if (camera == target || (uint16_t)(camera - target) >= 0x8000u) {
        spawn_on_scroll(g);
        return;
    }
    set_ram16(g, WRAM_CAMERA_Y, target);
    set_ram16(g, WRAM_CAMERA_LAST_Y, target);
    g->a = target;
    start_scrolled_scene(g);
}

ROUTINE(opening_play_scene) {
    update_objects(g);
    spawn_on_scroll(g);
    draw_sprites(g);
    set_a8(g, ram8(g, WRAM_STAGE_END));
    if ((g->a & 0x80u) != 0u) {
        start_fade_out(g);
        next_scene_state(g);
    }
}

ROUTINE(opening_fade_scene) {
    if (obj8(g, WRAM_BRIGHTNESS) == 0u) {
        next_scene_state(g);
    }
    update_objects(g);
    draw_sprites(g);
}

static void load_next_scene(Game *g, uint8_t text) {
    yield_task(g);
    set_a8(g, text);
    start_scene_text(g);
    load_scene(g);
}

ROUTINE(opening_load_second_scene) {
    set_obj8(g, SCENE_STATE, 0x0Au);
    prepare_scene(g);
    set_ram8(g, WRAM_STAGE, 0u);
    load_graphics(g, 0x04u);
    set_ram8(g, WRAM_CHECKPOINT, 4u);
    load_next_scene(g, 0x01u);
    set_obj8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_a8(g, 4u);
    set_ram8(g, BOSS_SCENE_STEP, 4u);
}

ROUTINE(opening_load_third_scene) {
    set_obj8(g, SCENE_STATE, 0x12u);
    prepare_scene(g);
    set_ram8(g, WRAM_STAGE, 5u);
    load_graphics(g, 0x0Eu);
    set_ram8(g, WRAM_CHECKPOINT, 6u);
    load_next_scene(g, 0x0Fu);
    set_obj8(g, WRAM_MAIN_LAYERS, 1u);
    set_a8(g, 4u);
    set_ram8(g, BOSS_SCENE_STEP, 4u);
}

ROUTINE(opening_load_fourth_scene) {
    set_obj8(g, SCENE_STATE, 0x1Au);
    reset_screen(g);
    load_palettes(g, 0x12u);
    load_graphics(g, 0x20u);
    yield_task(g);
    set_ram8(g, WRAM_STAGE, 0u);
    load_graphics(g, 0x04u);
    set_ram8(g, WRAM_CHECKPOINT, 5u);
    yield_task(g);
    clear_vram_tile_2000(g);
    build_picture_tilemap_long(g);
    start_opening_hdma(g);
    load_scene(g);
    set_ram8(g, BOSS_SCENE_STEP, 4u);
    g->y = 0x0Eu;
    queue_uploads(g);
    yield_task(g);
    load_palettes(g, 0x12u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0u);
    set_ram8(g, WRAM_PALETTE, 0u);
    set_ram8(g, WRAM_PALETTE + 1u, 0u);
    set_ram8(g, WRAM_PALETTE_DIRTY, (uint8_t)(ram8(g, WRAM_PALETTE_DIRTY) + 1u));
}
