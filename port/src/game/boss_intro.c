#include "common.h"

#define BOSS_PAGE 0x0D18u
#define BOSS_ACTIVE 0x00u
#define BOSS_X 0x05u
#define BOSS_Y 0x08u
#define BOSS_POSE 0x0Cu
#define BOSS_ANIM_FLAGS 0x0Fu
#define BOSS_ATTR 0x11u
#define BOSS_LAYER 0x12u
#define BOSS_TILE_BASE 0x16u
#define BOSS_TILE_HIGH 0x18u
#define BOSS_SET 0x1Au
#define BOSS_NAME 0x33u
#define SCENE_COUNT 0x34u
#define INTRO_CORNER_ACTIVE 0x0D58u
#define INTRO_STAGE 0x0D4Bu
#define INTRO_BOSS_STEP 0x00D4u
#define FIXED_COLOURS 0x00CBu
#define ROM_DATA_BANK 0x060000u
#define INTRO_STAGE_NUMBER 0x0Du

static void next_intro_step(Game *g, uint8_t step) {
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, step);
}

ROUTINE(run_boss_intro) {
    uint16_t page = g->dp;
    g->dp = BOSS_PAGE;
    g->x = ram8(g, WRAM_PLAY_SUB_SUB_STEP);
    switch (g->x) {
    case 0x00u: boss_intro_load(g); break;
    case 0x02u: boss_intro_brighten(g); break;
    case 0x04u: boss_intro_start_flash(g); break;
    case 0x06u: boss_intro_fade_flash(g); break;
    case 0x08u: boss_intro_second_flash(g); break;
    case 0x0Au: boss_intro_fade_second_flash(g); break;
    case 0x0Cu: boss_intro_boss(g); break;
    case 0x0Eu: boss_intro_fade_name_flash(g); break;
    case 0x10u: boss_intro_end(g); break;
    default: break;
    }
    g->dp = page;
    update_enemies(g);
    update_effects(g);
    g->dp = 0u;
    draw_sprites(g);
}

static void wait_for_slot(Game *g, uint32_t slot) {
    do {
        yield_task(g);
    } while (ram8(g, slot) != 0u);
}

static void load_and_wait(Game *g, uint8_t set) {
    load_graphics(g, set);
    yield_task(g);
}

static void load_intro_palette(Game *g, uint16_t set) {
    g->y = set;
    load_palette_set(g);
}

ROUTINE(boss_intro_load) {
    uint16_t page;
    int i;
    clear_objects(g);
    bump_obj8(g, BOSS_ACTIVE, 1);
    bump8(g, INTRO_CORNER_ACTIVE, 1);
    page = g->dp;
    g->dp = 0u;
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_BOSS_BAR_STATE, 4u);
    set_ram8(g, WRAM_PLAYER_HEALTH, 4u);
    for (i = 2; i >= 0; i--) {
        set_ram8(g, WRAM_BOSS_VARS + 64u + (uint32_t)i, ram8(g, FIXED_COLOURS + (uint32_t)i));
    }
    clear_screen(g);
    clear_hdma(g);
    load_and_wait(g, 0x34u);
    load_and_wait(g, 0x36u);
    load_and_wait(g, 0x38u);
    load_and_wait(g, 0x20u);
    set_ram8(g, INTRO_STAGE, ram8(g, WRAM_STAGE));
    set_a8(g, (uint8_t)(ram8(g, WRAM_STAGE) - 1u));
    set_ram8(g, WRAM_SECTION_DATA, (uint8_t)g->a);
    set_ram8(g, WRAM_STAGE, INTRO_STAGE_NUMBER);
    start_load_section_sprites(g);
    wait_for_slot(g, TASK_SLOT_1);
    load_intro_palette(g, 0x007Au);
    load_intro_palette(g, 0x000Eu);
    load_intro_palette(g, 0x0114u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_ram8(g, WRAM_MAIN_LAYERS, 0x16u);
    g->dp = page;
    spawn_boss_intro_corners(g);
    clear_sprite_palettes(g);
    g->dp = BOSS_PAGE;
    set_a8(g, 0x20u);
    sound_play_song_long(g);
    set_obj8(g, BOSS_SET, 0u);
    set_obj8(g, SCENE_COUNT, 0u);
    set_a8(g, 2u);
    next_intro_step(g, 2u);
}

ROUTINE(boss_intro_brighten) {
    uint8_t level = obj8(g, SCENE_COUNT);
    if (level < 0x20u) {
        set_a8(g, level >> 1);
        set_ram8(g, WRAM_BRIGHTNESS, level >> 1);
        bump_obj8(g, SCENE_COUNT, 1);
        return;
    }
    set_obj8(g, SCENE_COUNT, 0x1Cu);
    set_a8(g, 4u);
    next_intro_step(g, 4u);
}

static void start_grey_flash(Game *g) {
    set_obj8(g, SCENE_COUNT, 0x1Fu);
    set_a8(g, 0x1Fu);
    set_fixed_colour_grey(g);
}

static void flash_sound(Game *g, uint8_t number) {
    set_a8(g, number);
    play_boss_intro_flash_sound(g);
}

ROUTINE(boss_intro_start_flash) {
    bump_obj8(g, SCENE_COUNT, -1);
    if (obj8(g, SCENE_COUNT) != 0u) {
        return;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x3Eu);
    start_grey_flash(g);
    flash_sound(g, 0u);
    set_a8(g, 6u);
    next_intro_step(g, 6u);
}

static bool fade_grey(Game *g) {
    uint8_t level = obj8(g, SCENE_COUNT);
    set_a8(g, level);
    if ((level & 0x80u) != 0u) {
        return false;
    }
    set_fixed_colour_grey(g);
    bump_obj8(g, SCENE_COUNT, -1);
    return true;
}

ROUTINE(boss_intro_fade_flash) {
    if (!fade_grey(g)) {
        set_obj8(g, SCENE_COUNT, 0x3Cu);
        set_a8(g, 8u);
        next_intro_step(g, 8u);
    }
}

ROUTINE(boss_intro_second_flash) {
    bump_obj8(g, SCENE_COUNT, -1);
    if (obj8(g, SCENE_COUNT) != 0u) {
        return;
    }
    load_boss_intro_sprite_palettes(g);
    set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
    start_grey_flash(g);
    flash_sound(g, 1u);
    set_a8(g, 0x0Au);
    next_intro_step(g, 0x0Au);
}

ROUTINE(boss_intro_fade_second_flash) {
    if (!fade_grey(g)) {
        set_a8(g, 0x0Cu);
        next_intro_step(g, 0x0Cu);
    }
}

ROUTINE(boss_intro_boss) {
    g->x = ram8(g, INTRO_BOSS_STEP);
    switch (g->x) {
    case 0u: boss_intro_boss_start(g); break;
    case 2u: boss_intro_boss_appear(g); break;
    case 4u: boss_intro_boss_pose(g); break;
    case 6u: boss_intro_show_name(g); break;
    default: break;
    }
}

static uint8_t pose_byte(Game *g) {
    return mem8(g, ROM_DATA_BANK | obj16(g, BOSS_POSE));
}

static void show_pose(Game *g) {
    set_a8(g, pose_byte(g) & 0x3Fu);
    set_anim(g);
}

ROUTINE(boss_intro_boss_start) {
    uint8_t boss;
    set_obj8(g, BOSS_TILE_HIGH, 0u);
    set_obj8(g, BOSS_ATTR, 0x39u);
    boss = ram8(g, WRAM_SECTION_DATA);
    set_obj8(g, BOSS_TILE_BASE, rom8(g, BOSS_INTRO_BOSS_START_DATA + boss));
    g->x = (uint8_t)(boss * 2u);
    set_obj16(g, BOSS_POSE, rom16(g, BOSS_INTRO_BOSS_START_DATA_2 + g->x));
    set_obj16(g, BOSS_X, 0x80u);
    set_obj16(g, BOSS_Y, 0x70u);
    g->a = 0x70u;
    show_pose(g);
    if (ram8(g, WRAM_SECTION_DATA) == 1u) {
        spawn_boss_intro_smoke(g);
    }
    set_obj8(g, BOSS_LAYER, 2u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x90u);
    start_grey_flash(g);
    set_obj8(g, BOSS_SET, 1u);
    set_a8(g, 2u);
    set_ram8(g, INTRO_BOSS_STEP, 2u);
}

ROUTINE(boss_intro_boss_appear) {
    if (!fade_grey(g)) {
        set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
        set_a8(g, 4u);
        set_ram8(g, INTRO_BOSS_STEP, 4u);
    }
    draw_on_screen(g);
}

ROUTINE(boss_intro_boss_pose) {
    set_a8(g, obj8(g, BOSS_ANIM_FLAGS));
    if ((g->a & 0x80u) == 0u) {
        step_anim(g);
        draw_on_screen(g);
        return;
    }
    set_obj16(g, BOSS_POSE, (uint16_t)(obj16(g, BOSS_POSE) + 1u));
    set_a8(g, pose_byte(g));
    if ((g->a & 0x80u) != 0u) {
        set_obj8(g, SCENE_COUNT, 0x14u);
        set_a8(g, 6u);
        set_ram8(g, INTRO_BOSS_STEP, 6u);
        draw_on_screen(g);
        return;
    }
    if (ram8(g, WRAM_SECTION_DATA) == 1u && (pose_byte(g) & 0x40u) != 0u) {
        remove_boss_intro_smoke(g);
    }
    show_pose(g);
    draw_on_screen(g);
}

ROUTINE(boss_intro_show_name) {
    bump_obj8(g, SCENE_COUNT, -1);
    if (obj8(g, SCENE_COUNT) == 0u) {
        start_grey_flash(g);
        set_ram8(g, WRAM_MAIN_LAYERS, 0x15u);
        set_a8(g, (uint8_t)(obj8(g, BOSS_NAME) + 0x37u));
        g->dp = 0u;
        draw_text(g);
        g->dp = BOSS_PAGE;
        set_a8(g, 0x60u);
        sound_queue_centred_long(g);
        set_a8(g, 0x0Eu);
        next_intro_step(g, 0x0Eu);
    }
    draw_on_screen(g);
}

ROUTINE(boss_intro_fade_name_flash) {
    if (!fade_grey(g)) {
        set_obj8(g, SCENE_COUNT, 0x5Au);
        set_a8(g, 0x10u);
        next_intro_step(g, 0x10u);
    }
    draw_on_screen(g);
}

ROUTINE(boss_intro_end) {
    bump_obj8(g, SCENE_COUNT, -1);
    if (obj8(g, SCENE_COUNT) == 0u) {
        g->y = 4u;
        sound_fade_out(g);
        g->dp = 0u;
        fade_out(g);
        g->dp = BOSS_PAGE;
        set_a8(g, ram8(g, INTRO_STAGE));
        set_ram8(g, WRAM_STAGE, (uint8_t)g->a);
        set_ram8(g, WRAM_PLAY_SUB_STEP, 4u);
        set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, 0u);
        set_ram8(g, INTRO_BOSS_STEP, 0u);
        set_ram8(g, INTRO_BOSS_STEP + 1u, 0u);
    }
    draw_on_screen(g);
}
