#include "common.h"

#define PAUSED_BRIGHTNESS (WRAM_SCENE_VARS + 8u)
#define SAVED_DRAW_COUNTS 0x1B400u
#define SAVED_DRAW_LISTS 0x1B40Cu
#define SOUND_PAUSE 0xF1u
#define WEAPON_ENERGY_WORDS (WRAM_WEAPON_ENERGY - 1u)
#define FULL_ENERGY 0xDC00u
#define DRAW_LIST_BYTES 0x40u
#define SPRITE_PALETTE 0x04A0u
#define SPRITE_PALETTE_COPY 0x04C0u
#define SCRATCH_COLUMN 0x0000u
#define SCRATCH_ROWS 0x0002u
#define SCRATCH_X 0x0000u
#define DRIFT_X 0x00D8u
#define DRIFT_Y 0x00DAu
#define DRIFT_X_STEP 0x00DCu
#define DRIFT_Y_STEP 0x00DEu
#define SCENE_PAGE_FLAGS 0x04u

ROUTINE(check_pause) {
    if (ram8(g, WRAM_PAUSE_OFF) != 0u
        || (ram8(g, WRAM_PLAYER_SHOT_FLAGS) & 1u) != 0u
        || (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u
        || (ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & PAD_START) == 0u) {
        return;
    }
    if (ram8(g, WRAM_STAGE) == 2u) {
        set_ram8(g, PAUSED_BRIGHTNESS, obj8(g, WRAM_BRIGHTNESS) & 0x0Fu);
    }
    set_a8(g, SOUND_PAUSE);
    sound_queue(g);
    set_ram8(g, WRAM_PAUSE_REQUEST, 1u);
    set_ram8(g, WRAM_FREEZE_PLAYER, 0u);
    save_draw_lists(g);
    draw_sprites(g);
    set_a8(g, SOUND_PAUSE);
    sound_queue(g);
    g->x = 1u;
    g->y = 2u;
    fade_out_step(g);
    do {
        yield_task(g);
    } while (ram8(g, TASK_SLOT_1) != 0u);
    set_obj8(g, SCENE_TIMER, ram8(g, WRAM_NMI_MODE));
    set_a8(g, ram8(g, WRAM_NMI_MODE));
    set_ram8(g, WRAM_NMI_MODE, 0u);
    g->y = 0x80u;
    sound_lower_music(g);
    open_pause_menu(g);
}

static void copy_block(Game *g, uint32_t to, uint32_t from, uint32_t size) {
    uint32_t i;
    for (i = 0u; i < size; i++) {
        set_ram8(g, to + i, ram8(g, from + i));
    }
}

ROUTINE(save_draw_lists) {
    copy_block(g, SAVED_DRAW_COUNTS, WRAM_DRAW_COUNTS - 6u, 0x0Cu);
    copy_block(g, SAVED_DRAW_LISTS, WRAM_DRAW_LIST_0, 0x180u);
}

ROUTINE(load_draw_lists) {
    copy_block(g, WRAM_DRAW_COUNTS - 6u, SAVED_DRAW_COUNTS, 0x0Cu);
    copy_block(g, WRAM_DRAW_LIST_0, SAVED_DRAW_LISTS, 0x180u);
    g->a = 0xFFFFu;
    g->x = 0x80u;
    g->y = 0x80u;
}

ROUTINE(clear_weapon_energy) {
    int at;
    for (at = 0x14; at >= 0; at -= 2) {
        set_ram16(g, WEAPON_ENERGY_WORDS + (uint32_t)at, 0u);
    }
    g->x = 0xFEu;
}

ROUTINE(refill_weapons) {
    int at;
    for (at = 0x14; at >= 0; at -= 2) {
        if ((ram16(g, WEAPON_ENERGY_WORDS + (uint32_t)at) & 0x4000u) != 0u && at != 0x10) {
            set_ram16(g, WEAPON_ENERGY_WORDS + (uint32_t)at, FULL_ENERGY);
            g->a = FULL_ENERGY;
        }
    }
    g->x = 0xFEu;
}

static void hide_in_list(Game *g, uint32_t list) {
    int at;
    for (at = DRAW_LIST_BYTES - 2; at >= 0; at -= 2) {
        uint16_t object = ram16(g, list + (uint32_t)at);
        g->a = object;
        if ((object >= 0x10D8u && object < 0x1318u) || (object >= 0x0B48u && object < 0x0CC8u)) {
            g->y = object;
            g->a = obj16(g, SCRATCH_X);
            set_ram16(g, object + 5u, g->a);
        }
    }
}

ROUTINE(hide_shots_off_screen) {
    set_obj16(g, SCRATCH_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x180u));
    hide_in_list(g, WRAM_DRAW_LIST_1);
    hide_in_list(g, WRAM_DRAW_LIST_2);
    hide_in_list(g, WRAM_DRAW_LIST_3);
    hide_in_list(g, WRAM_DRAW_LIST_4);
    g->x = 0xFEu;
    g->y &= 0xFFu;
}

static void run_effects_and_layers(Game *g) {
    update_effects(g);
    update_camera(g);
    update_back_layer(g);
}

ROUTINE(update_effects_and_layers) {
    with_page_kept(g, run_effects_and_layers);
}

static void drift(Game *g, uint32_t speed, uint32_t step, uint32_t position) {
    uint16_t moved = (uint16_t)(obj16(g, speed) + obj16(g, step));
    uint32_t sum;
    uint8_t sign;
    set_obj16(g, speed, moved);
    sum = (uint32_t)ram16(g, position) + moved;
    set_ram16(g, position, (uint16_t)sum);
    sign = (obj8(g, speed + 1u) & 0x80u) != 0u ? 0xFFu : 0u;
    set_ram8(g, SCRATCH_X, sign);
    set_ram8(g, position + 2u, (uint8_t)(ram8(g, position + 2u) + sign + (sum >> 16)));
}

ROUTINE(drift_layers) {
    drift(g, DRIFT_X, DRIFT_X_STEP, WRAM_CAMERA_X + 2u);
    drift(g, DRIFT_Y, DRIFT_Y_STEP, WRAM_BACK_LAYER_X + 2u);
}

ROUTINE(count_weapons_long) {
    uint16_t page = g->dp;
    g->dp = 0u;
    count_weapons(g);
    g->dp = page;
}

ROUTINE(count_weapons) {
    int at;
    uint8_t owned;
    set_obj8(g, 0x00u, 0u);
    set_obj8(g, 0x01u, 0u);
    for (at = 0x0E; at >= 0; at -= 2) {
        set_obj8(g, 0x00u, (uint8_t)(obj8(g, 0x00u) << 1));
        if ((ram8(g, WRAM_WEAPON_ENERGY + (uint32_t)at) & 0x40u) != 0u) {
            set_obj8(g, 0x00u, obj8(g, 0x00u) | 1u);
            bump_obj8(g, 0x01u, 1);
        }
    }
    owned = obj8(g, 0x00u);
    set_a8(g, owned);
    g->x = 0xFEu;
    g->z = owned == 0xFFu;
    g->c = owned == 0xFFu;
    g->n = ((uint8_t)(owned - 0xFFu) & 0x80u) != 0u;
}

ROUTINE(save_sprite_palette) {
    copy_block(g, SPRITE_PALETTE_COPY, SPRITE_PALETTE, 0x20u);
    g->x = 0xFEu;
}

ROUTINE(load_sprite_palette) {
    copy_block(g, SPRITE_PALETTE, SPRITE_PALETTE_COPY, 0x20u);
    g->x = 0xFEu;
    bump8(g, WRAM_PALETTE_DIRTY, 1);
}

ROUTINE(build_picture_tilemap_long) {
    build_picture_tilemap(g);
}

ROUTINE(build_picture_tilemap) {
    uint32_t at;
    uint16_t tile = 0x2000u;
    for (at = 0u; at < 0x1000u; at += 2u) {
        set_ram16(g, WRAM_AGILE_TRAIL_HEIGHTS + at, 0x0200u);
    }
    set_ram16(g, SCRATCH_COLUMN, 0u);
    set_ram16(g, SCRATCH_ROWS, 0x000Cu);
    do {
        uint16_t place = ram16(g, SCRATCH_COLUMN);
        unsigned i;
        for (i = 0u; i < 0x0Cu; i++) {
            set_ram16(g, WRAM_AGILE_TRAIL_HEIGHTS + place, tile);
            tile = (uint16_t)(tile + 1u);
            place = (uint16_t)(place + 2u);
        }
        set_ram16(g, SCRATCH_COLUMN, (uint16_t)(ram16(g, SCRATCH_COLUMN) + 0x40u));
        set_ram16(g, SCRATCH_ROWS, (uint16_t)(ram16(g, SCRATCH_ROWS) - 1u));
        g->x = (uint8_t)place;
    } while (ram16(g, SCRATCH_ROWS) != 0u);
    g->a = tile;
    g->y = 0u;
}

ROUTINE(reload_weapon_graphics) {
    if (ram8(g, WRAM_PLAYER_FIRST_SHOT_READY) == 0u) {
        g->a = (uint16_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x100u);
        g->y = g->a;
        load_palette_set(g);
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL, 0u);
        set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_TIMER, 0u);
        set_ram8(g, WRAM_PLAYER_FIRST_SHOT_READY, 0u);
        set_ram8(g, WRAM_PLAYER_SECOND_SHOT_READY, 0u);
    }
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    set_ram8(g, WRAM_SLOW_TIME, 0u);
    set_ram8(g, WRAM_SHOT_SLOTS_USED, 0u);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0u);
    set_a8(g, SCENE_PAGE_FLAGS);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & (uint8_t)~SCENE_PAGE_FLAGS);
    hide_shots_off_screen(g);
}

ROUTINE(prepare_scene) {
    reset_screen(g);
    load_palettes(g, 0x12u);
    load_graphics(g, 0x20u);
    yield_task(g);
}

ROUTINE(load_scene) {
    clear_spawn_flags(g);
    load_stage_full_health(g);
    set_a8(g, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    yield_task(g);
    start_camera_below(g);
}

ROUTINE(load_stage_3_scene) {
    set_ram8(g, WRAM_STAGE, 3u);
    set_ram8(g, WRAM_CHECKPOINT, 4u);
    prepare_scene(g);
    load_graphics(g, 0x0Au);
    yield_task(g);
    load_scene(g);
}

ROUTINE(fade_in_from_pause) {
    for (;;) {
        uint8_t level = obj8(g, WRAM_BRIGHTNESS);
        uint8_t wanted = ram8(g, PAUSED_BRIGHTNESS);
        uint8_t next;
        set_a8(g, level);
        if (level == wanted) {
            return;
        }
        next = (uint8_t)((2u + level + (level >= wanted ? 1u : 0u)) & 0x7Fu);
        if (next >= wanted) {
            next = ram8(g, PAUSED_BRIGHTNESS);
        }
        set_obj8(g, WRAM_BRIGHTNESS, next);
        set_a8(g, next);
        yield_task(g);
    }
}
