#include "common.h"

#define TASK_SLOT_1 (WRAM_TASKS + 0x10u)
#define TASK_SLOT_4 (WRAM_TASKS + 0x40u)
#define VRAM_MODE_REGISTER 0x2115u
#define VRAM_ADDRESS_LOW 0x2116u
#define VRAM_ADDRESS_HIGH 0x2117u
#define VRAM_DATA_LOW 0x2118u
#define VRAM_DATA_HIGH 0x2119u
#define TITLE_OBJECT 0x0D18u
#define TITLE_OBJECT_TYPE 0x0D22u
#define TITLE_OBJECT_PARAM 0x0D23u
#define TILEMAP_BUFFER 0x10000u
#define SAVED_PALETTE_LOW 0x1A400u
#define SAVED_PALETTE_HIGH 0x1A500u
#define SPRITE_PALETTE_PART 0x0480u
#define FLASH_PHASE 0x0058u
#define FLASH_COUNT 0x0059u
#define FLASH_COLOUR 0x005Au
#define COLOUR_STEP 0x0000u
#define UPLOAD_PALETTE_BITS 0x0000u
#define PAD_UP 0x08u
#define PAD_DOWN_OR_SELECT 0x24u

ROUTINE(run_title_menu) {
    g->x = obj8(g, SCREEN_STATE);
    switch (g->x) {
    case 0u: title_menu_load(g); break;
    case 2u: title_menu_choose(g); break;
    case 4u: title_menu_shoot(g); break;
    default: break;
    }
}

static void menu_text(Game *g, uint8_t text) {
    set_a8(g, text);
    draw_text(g);
}

static void load_palette_at(Game *g, uint8_t set, uint8_t at) {
    g->x = at;
    g->y = set;
    load_palette_set_at(g);
}

static void place_menu_player(Game *g) {
    set_ram8(g, WRAM_PLAYER_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_SHOT_FLAGS, (uint8_t)(ram8(g, WRAM_PLAYER_SHOT_FLAGS) | 0x10u));
    set_ram8(g, WRAM_STAGE, 0u);
    set_ram8(g, WRAM_CHECKPOINT, 0u);
    update_player(g);
    set_ram8(g, WRAM_PLAYER_SUB_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_STEP, 0u);
    set_ram8(g, WRAM_PLAYER_TERRAIN_TOUCH, 4u);
    set_ram8(g, WRAM_PLAYER_HEALTH, 0x1Eu);
    set_a8(g, 0x1Eu);
    update_player(g);
    set_ram8(g, WRAM_PLAYER_FACING, 0x40u);
    set_ram8(g, WRAM_PLAYER_ATTR, 0x72u);
    set_ram8(g, WRAM_PLAYER_FLOOR_SNAP_OFF, 0u);
    set_ram16(g, WRAM_PLAYER_X, 0x20u);
    set_ram16(g, WRAM_PLAYER_Y, 0xA6u);
    g->a = 0xA6u;
    set_ram16(g, WRAM_PLAYER_PAD_HELD, 0u);
    set_ram16(g, WRAM_PLAYER_PAD_HELD + 1u, 0u);
    set_ram16(g, WRAM_CAMERA_X, 0u);
    set_ram16(g, WRAM_CAMERA_Y, 0u);
}

ROUTINE(title_menu_load) {
    uint16_t page;
    uint8_t frame;
    set_obj8(g, SCREEN_STATE, 2u);
    set_obj8(g, SCENE_PHASE, 0u);
    set_a8(g, 0x1Eu);
    task_stop_mask(g);
    fade_out(g);
    g->y = 2u;
    sound_fade_out(g);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    clear_both_tilemaps(g);
    set_display_defaults(g);
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    clear_screen(g);
    set_ram8(g, WRAM_ARMOUR, 0u);
    clear_tile_tables(g);
    clear_maps(g);
    clear_block_map(g);
    load_palette_at(g, 0x00u, 0x10u);
    load_palettes(g, 0x12u);
    load_palette_at(g, 0x40u, 0x30u);
    load_graphics(g, 0x20u);
    yield_task(g);
    place_menu_player(g);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    draw_sprites(g);
    set_ram8(g, WRAM_BAR_X, 0u);
    set_ram8(g, WRAM_BAR_SPRITE_COUNT, 0u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 8u);
    menu_text(g, 0x04u);
    menu_text(g, 0x10u);
    screen_off(g);
    load_title_graphics(g);
    load_title_palette(g);
    set_ram8(g, TITLE_OBJECT, 1u);
    set_ram8(g, TITLE_OBJECT_TYPE, 0x6Cu);
    set_ram8(g, TITLE_OBJECT_PARAM, 1u);
    load_palettes(g, 0x02u);
    for (frame = 4u; frame != 0u; frame--) {
        page = g->dp;
        g->x = frame;
        update_enemies(g);
        draw_sprites(g);
        yield_task(g);
        g->dp = page;
    }
    g->x = 0u;
    set_ram8(g, WRAM_BRIGHTNESS, 0u);
    start_fade_in(g);
    set_a8(g, 0xFFu);
    set_obj8(g, SCENE_STEP, 0xFFu);
}

static void move_menu_cursor(Game *g, uint8_t entry) {
    set_obj8(g, SCENE_PHASE, entry);
    g->x = entry;
    set_ram8(g, WRAM_PLAYER_Y, rom8(g, TITLE_MENU_CHOOSE_PLAYER_Y + entry));
    menu_text(g, (uint8_t)(obj8(g, SCENE_PHASE) + 0x10u));
    set_obj8(g, SCENE_STEP, 0xF0u);
}

static void update_menu_enemies(Game *g) {
    uint16_t page = g->dp;
    update_enemies(g);
    g->dp = page;
}

ROUTINE(title_menu_choose) {
    uint8_t pad = obj8(g, PAD_PRESSED_HIGH);
    set_a8(g, pad);
    if ((pad & PAD_UP) != 0u) {
        uint8_t entry = (uint8_t)(obj8(g, SCENE_PHASE) - 1u);
        move_menu_cursor(g, (entry & 0x80u) != 0u ? 2u : entry);
    } else if ((pad & PAD_DOWN_OR_SELECT) != 0u) {
        uint8_t entry = (uint8_t)(obj8(g, SCENE_PHASE) + 1u);
        move_menu_cursor(g, entry != 3u ? entry : 0u);
    }
    if ((obj8(g, PAD_PRESSED_HIGH) & PAD_START) != 0u) {
        set_obj8(g, SCREEN_STATE, 4u);
        set_obj8(g, SCENE_STEP, 0x3Cu);
        set_ram8(g, WRAM_PLAYER_SHOT_LEVEL, 8u);
        set_a8(g, 8u);
        return;
    }
    update_menu_enemies(g);
    draw_sprites(g);
    random(g);
    set_obj8(g, SCENE_STEP, (uint8_t)(obj8(g, SCENE_STEP) - 1u));
    if (obj8(g, SCENE_STEP) != 0u) {
        return;
    }
    restart_title_state(g, 0u);
    g->y = 4u;
    sound_fade_out(g);
    fade_out(g);
}

ROUTINE(title_menu_shoot) {
    uint16_t page;
    set_ram8(g, WRAM_PLAYER_TERRAIN_TOUCH, 4u);
    set_a8(g, 4u);
    update_player(g);
    page = g->dp;
    update_shots(g);
    update_shot_effects(g);
    update_enemies(g);
    g->dp = page;
    draw_sprites(g);
    set_a8(g, obj8(g, SCENE_STEP));
    if (obj8(g, SCENE_STEP) != 0u) {
        set_obj8(g, SCENE_STEP, (uint8_t)(obj8(g, SCENE_STEP) - 1u));
        set_a8(g, ram8(g, PAD_PRESSED_HIGH));
        if ((g->a & PAD_START) != 0u) {
            set_obj8(g, SCENE_STEP, 0u);
        }
        return;
    }
    g->x = obj8(g, SCENE_STATE);
    if (g->x == 0u) {
        set_obj8(g, SCENE_STATE, (uint8_t)(obj8(g, SCENE_STATE) + 1u));
        start_fade_out(g);
        return;
    }
    set_a8(g, obj8(g, TASK_SLOT_4));
    if ((uint8_t)g->a != 0u) {
        return;
    }
    clear_player_and_slots(g);
    g->y = 2u;
    sound_fade_out(g);
    set_a8(g, (uint8_t)(obj8(g, SCENE_PHASE) * 2u));
    g->x = (uint8_t)g->a;
    switch (g->x) {
    case 0u: title_menu_new_game(g); break;
    case 2u: title_menu_password(g); break;
    case 4u: title_menu_options(g); break;
    default: break;
    }
}

ROUTINE(title_menu_new_game) {
    set_ram8(g, WRAM_PLAYER_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_SUB_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_STEP, 0u);
    start_new_game(g);
}

ROUTINE(title_menu_password) {
    reset_screen(g);
    run_password_entry(g);
    set_a8(g, 2u);
    set_obj8(g, WRAM_PLAY_MODE, 2u);
    set_obj8(g, WRAM_PLAY_STEP, 0u);
    set_obj8(g, WRAM_PLAY_SUB_STEP, 0u);
    play_loop(g);
}

ROUTINE(title_menu_options) {
    run_options_menu(g);
    restart_title_state(g, 0u);
}

ROUTINE(load_title_graphics) {
    load_title_palette(g);
    load_title_layers(g);
    yield_task(g);
}

ROUTINE(load_title_tilemap_long) {
    load_title_tilemap(g);
}

ROUTINE(load_title_palette) {
    load_palettes(g, 0x12u);
    yield_task(g);
    load_graphics(g, 0x26u);
    yield_task(g);
    load_title_tilemap(g);
}

ROUTINE(load_title_tilemap) {
    load_palettes(g, 0x2Eu);
    g->y = 0x12u;
    queue_uploads(g);
    yield_task(g);
}

static void copy_layer(Game *g, uint8_t bits, uint16_t address) {
    set_a8(g, bits);
    g->y = address;
    copy_tilemap_to_vram(g);
}

ROUTINE(load_title_layers) {
    uint16_t tile;
    load_graphics(g, 0x28u);
    set_ram8(g, WRAM_VRAM_QUEUE_SIZE, (uint8_t)(ram8(g, WRAM_VRAM_QUEUE_SIZE) - 8u));
    nmi_off(g);
    copy_layer(g, 0x08u, 0x5000u);
    copy_layer(g, 0x0Cu, 0x5800u);
    reg_write8(g, VRAM_ADDRESS_LOW, 0u);
    reg_write8(g, VRAM_ADDRESS_HIGH, 0x38u);
    for (tile = 0x400u; tile != 0u; tile--) {
        reg_write8(g, VRAM_DATA_LOW, 0x20u);
        reg_write8(g, VRAM_DATA_HIGH, 0u);
    }
    g->x = 0u;
    nmi_on(g);
    load_graphics(g, 0x78u);
}

ROUTINE(copy_tilemap_to_vram) {
    uint16_t i;
    set_obj8(g, UPLOAD_PALETTE_BITS, (uint8_t)g->a);
    reg_write8(g, VRAM_MODE_REGISTER, 0x80u);
    reg_write16(g, VRAM_ADDRESS_LOW, g->y);
    for (i = 0u; i < 0x800u; i = (uint16_t)(i + 2u)) {
        reg_write8(g, VRAM_DATA_LOW, ram8(g, TILEMAP_BUFFER + i));
        reg_write8(g, VRAM_DATA_HIGH, (uint8_t)((ram8(g, TILEMAP_BUFFER + 1u + i) & 0xE3u) | obj8(g, UPLOAD_PALETTE_BITS)));
    }
    g->x = 0x800u;
    g->y = 0u;
}

ROUTINE(clear_player_and_slots) {
    int at;
    for (at = 0x10E; at >= 0; at -= 2) {
        set_ram16(g, WRAM_PLAYER_ACTIVE + (uint32_t)at, 0u);
    }
    g->x = 0xFEu;
}

static void clear_words(Game *g, uint32_t from, uint32_t size) {
    uint32_t at;
    for (at = 0u; at < size; at += 2u) {
        set_ram16(g, from + at, 0u);
    }
    g->x = 0xFEu;
}

ROUTINE(clear_block_map) {
    clear_words(g, WRAM_BLOCK_MAP, 0x7E00u);
    g->db = 0x06u;
}

ROUTINE(clear_maps) {
    clear_words(g, WRAM_MAP_FRONT, 0x400u);
    g->db = 0x06u;
}

static void add_to_fixed_colour(Game *g, int amount) {
    add_ram8(g, WRAM_FIXED_RED, amount);
    add_ram8(g, WRAM_FIXED_GREEN, amount);
    add_ram8(g, WRAM_FIXED_BLUE, amount);
    yield_task(g);
    set_a8(g, ram8(g, WRAM_FIXED_RED));
}

ROUTINE(task_title_flash) {
    set_a8(g, 0x1Du);
    sound_queue_at_object_long(g);
    yield_task(g);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    do {
        add_to_fixed_colour(g, 1);
    } while (ram8(g, WRAM_FIXED_RED) != 0x1Fu);
    set_a8(g, 0x01u);
    draw_text_long(g);
    load_title_tilemap_long(g);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    wait_frames(g, 0x1Fu);
    do {
        add_to_fixed_colour(g, -1);
    } while (ram8(g, WRAM_FIXED_RED) != 0u);
    task_end(g);
}

ROUTINE(task_wait_layer_3) {
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram8(g, WRAM_BG3_MAP, 0x09u);
    set_ram8(g, WRAM_BG3_Y, 0xFFu);
    set_ram8(g, WRAM_BG3_Y + 1u, 0xFFu);
    for (;;) {
        set_ram16(g, WRAM_BG3_X, ram16(g, WRAM_BG1_X));
        g->a = ram16(g, WRAM_BG1_X);
        yield_task(g);
        set_a8(g, ram8(g, WRAM_BG3_X));
        if ((uint8_t)g->a != 0u) {
            continue;
        }
        g->x = ram8(g, WRAM_STAGE);
        set_a8(g, g->x == 8u ? 0x0Fu : 0x03u);
        if ((uint8_t)g->a == ram8(g, WRAM_BG3_X + 1u)) {
            break;
        }
    }
    task_end(g);
}

static void copy_bytes(Game *g, uint32_t to, uint32_t from, uint32_t count) {
    uint32_t i;
    for (i = 0u; i < count; i++) {
        set_ram8(g, to + i, ram8(g, from + i));
    }
}

static void add_colours(Game *g, uint16_t from, uint16_t end, void (*change)(Game *)) {
    g->x = from;
    g->y = end;
    change(g);
}

static void fade_colours(Game *g, uint16_t step, bool both, uint16_t second_step, void (*second)(Game *)) {
    set_ram16(g, COLOUR_STEP, step);
    add_colours(g, 0u, 0x100u, palette_add);
    if (both && ram8(g, WRAM_CLEAR_ENEMIES) == 0u) {
        if (second_step != 0u) {
            set_ram16(g, COLOUR_STEP, second_step);
        }
        add_colours(g, 0x180u, 0x200u, second);
    }
}

static void run_fade(Game *g, uint16_t step, bool both, uint16_t second_step, void (*second)(Game *)) {
    set_ram8(g, FLASH_COUNT, 0x1Fu);
    do {
        wait_frames(g, 2u);
        fade_colours(g, step, both, second_step, second);
        set_ram8(g, FLASH_COUNT, (uint8_t)(ram8(g, FLASH_COUNT) - 1u));
    } while (ram8(g, FLASH_COUNT) != 0u);
}

static void next_flash_phase(Game *g) {
    set_ram8(g, FLASH_PHASE, (uint8_t)(ram8(g, FLASH_PHASE) + 1u));
}

static void fade_back_from_white(Game *g) {
    uint16_t colour;
    next_flash_phase(g);
    set_ram16(g, FLASH_COLOUR, 0x7FFFu);
    g->a = 0x7FFFu;
    do {
        yield_task(g);
        load_palette_saved(g);
        set_ram16(g, COLOUR_STEP, ram16(g, FLASH_COLOUR));
        add_colours(g, 0u, 0x100u, palette_add);
        add_colours(g, 0x180u, 0x200u, palette_add);
        colour = (uint16_t)(ram16(g, FLASH_COLOUR) - 0x421u);
        set_ram16(g, FLASH_COLOUR, colour);
        g->a = colour;
    } while ((colour & 0x8000u) == 0u);
    set_ram8(g, FLASH_PHASE, 0xFFu);
    set_a8(g, 0xFFu);
}

ROUTINE(task_flash_to_white) {
    set_ram8(g, FLASH_PHASE, 0u);
    copy_bytes(g, SAVED_PALETTE_LOW, WRAM_PALETTE, 0x100u);
    copy_bytes(g, SAVED_PALETTE_HIGH, SPRITE_PALETTE_PART, 0x80u);
    run_fade(g, 0x400u, true, 0u, palette_add);
    next_flash_phase(g);
    flash_white(g);
    run_fade(g, 0x20u, false, 0u, palette_add);
    next_flash_phase(g);
    flash_white(g);
    run_fade(g, 0x01u, true, 0x421u, palette_subtract);
    next_flash_phase(g);
    if (ram8(g, WRAM_CLEAR_ENEMIES) == 0u) {
        wait_frames(g, 0x3Cu);
        set_ram8(g, FLASH_COUNT, 0x1Fu);
        do {
            wait_frames(g, 2u);
            set_ram16(g, COLOUR_STEP, 0x421u);
            add_colours(g, 0x180u, 0x200u, palette_add);
            set_ram8(g, FLASH_COUNT, (uint8_t)(ram8(g, FLASH_COUNT) - 1u));
        } while (ram8(g, FLASH_COUNT) != 0u);
    }
    next_flash_phase(g);
    set_a8(g, ram8(g, WRAM_CLEAR_ENEMIES));
    if ((uint8_t)g->a == 0u) {
        wait_frames(g, 0x78u);
        fade_back_from_white(g);
    }
    task_end(g);
}
