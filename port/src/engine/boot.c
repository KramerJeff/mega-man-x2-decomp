#include "hardware.h"

#define INTERRUPT_BLOCK_BYTES 0x5DEu
#define INTERRUPT_BLOCK_IN_ROM 0x88000u
#define INTERRUPT_BLOCK 0x2000u
#define VECTORS_IN_ROM 0x68075u
#define VECTORS 0x1FEFu
#define VECTOR_BYTES 0x0Cu
#define NMI_VECTOR 0x1FEFu
#define IRQ_VECTOR 0x1FF3u
#define CLEARED_RAM 0x1FDEu
#define FIRST_SEED 0x0D37u
#define TASK_START_AT (WRAM_TASKS + 2u)
#define TASK_STACK_TOP (WRAM_TASKS + 6u)
#define TASK_BYTES 0x10u
#define TASK_COUNT 7u
#define TASK_READY 0x0101u

#define SCREEN_OFF 0x80u
#define FULL_BRIGHTNESS 0x0Fu
#define IS_PAL 0x10u
#define NO_FIXED_COLOUR 0xE0u
#define FADE_LAYERS 0xBFu
#define COLOUR_LEVELS 0x1Fu
#define CAPCOM_SONG 0x11u
#define PAD_CONFIG_BYTES 0x1Bu
#define HEADER_BYTES 0x20u
#define OPTION_SOUND 0xFFCAu
#define OPTION_FLAG 0xFFC7u
#define NOTHING_LOADED 0xFFFCu
#define LOAD_SAMPLES 0xF9u
#define LOGO_COLOURS 0x20u
#define LOGO_STEPS 6u
#define SKIP_LOGO WRAM_STAGE

static void set_hardware_registers(Game *g) {
    uint32_t at = RESET_DATA;
    uint8_t head;
    while ((head = rom8(g, at)) != 0u) {
        uint16_t target = rom16(g, at + 1u);
        bool is_double = (head & 1u) != 0u;
        at += 3u;
        for (uint8_t left = head >> 1; left != 0u; left--) {
            reg_write8(g, target, rom8(g, at++));
            if (is_double) {
                reg_write8(g, target, rom8(g, at++));
            }
            target++;
        }
    }
}

ROUTINE(reset) {
    reg_write8(g, NMITIMEN, 0u);
    reg_write8(g, HDMAEN, 0u);
    reg_write8(g, MDMAEN, 0u);
    set_ram8(g, WRAM_SOUND_LOADED, 0u);
    g->dp = 0u;
    g->db = 0u;
    cx4_setup(g);
    cx4_copy_stubs(g);
    for (uint32_t i = 0u; i < INTERRUPT_BLOCK_BYTES; i++) {
        set_ram8(g, INTERRUPT_BLOCK + i, rom8(g, INTERRUPT_BLOCK_IN_ROM + i));
    }
    g->db = 6u;
    for (uint32_t i = 0u; i < VECTOR_BYTES; i++) {
        set_ram8(g, VECTORS + i, rom8(g, VECTORS_IN_ROM + i));
    }
    set_hardware_registers(g);
    for (uint32_t i = 0u; i < CLEARED_RAM; i++) {
        set_ram8(g, i, 0u);
    }
    for (uint32_t slot = 0u; slot < TASK_COUNT; slot++) {
        set_ram16(g, TASK_STACK_TOP + slot * TASK_BYTES, rom16(g, RESET_DATA_2 + slot * 2u));
    }
    set_ram16(g, WRAM_RANDOM_SEED, FIRST_SEED);
    g->x = 0u;
    g->a = TASK_BOOT;
    task_start(g);
    set_display_defaults(g);
    set_ram8(g, WRAM_BRIGHTNESS, SCREEN_OFF);
    set_ram8(g, WRAM_NMITIMEN, 0xB1u);
    reg_write8(g, NMITIMEN, 0xB1u);
    scheduler(g);
}

ROUTINE(cx4_setup) {
    reg_write8(g, CX4_ROM_MODE, 0u);
    reg_write8(g, CX4_IRQ_VECTOR, (uint8_t)IRQ_VECTOR);
    reg_write8(g, CX4_IRQ_VECTOR + 1u, high_byte(IRQ_VECTOR));
    reg_write8(g, CX4_NMI_VECTOR, (uint8_t)NMI_VECTOR);
    reg_write8(g, CX4_NMI_VECTOR + 1u, high_byte(NMI_VECTOR));
    reg_write8(g, CX4_WAIT_STATES, 0x44u);
    reg_write8(g, CX4_IRQ_OFF, 1u);
    reg_write8(g, CX4_PROGRAM_BASE, (uint8_t)CX4_BUILD_SPRITES);
    reg_write8(g, CX4_PROGRAM_BASE + 1u, high_byte(CX4_BUILD_SPRITES));
    reg_write8(g, CX4_PROGRAM_BASE + 2u, (uint8_t)(CX4_BUILD_SPRITES >> 16));
    reg_write8(g, CX4_LOCK_PAGES, 0u);
}

ROUTINE(task_start) {
    uint8_t slot = (uint8_t)g->x;
    set_obj16(g, TASK_START_AT + slot, g->a);
    set_obj16(g, WRAM_TASKS + slot, TASK_READY);
}

ROUTINE(task_start_long) {
    uint16_t page = g->dp;
    g->dp = 0u;
    task_start(g);
    g->dp = page;
}

ROUTINE(task_stop) {
    set_obj16(g, WRAM_TASKS + (uint8_t)g->x, 0u);
}

ROUTINE(task_stop_mask) {
    for (uint32_t slot = 0u; slot < TASK_COUNT; slot++) {
        if ((g->a >> slot & 1u) != 0u) {
            set_obj16(g, WRAM_TASKS + slot * TASK_BYTES, 0u);
        }
    }
}

static void wait_frames(Game *g, uint8_t frames) {
    set_a8(g, frames);
    task_wait(g);
}

static void load_graphics(Game *g, uint8_t set) {
    g->y = set;
    load_graphics_set(g);
    task_yield(g);
}

static void load_palettes(Game *g, uint8_t set) {
    g->y = set;
    load_palette_set(g);
}

static void show_text(Game *g, uint8_t text) {
    set_a8(g, text);
    draw_text(g);
}

static void clear_both_tilemaps(Game *g) {
    g->x = 0u;
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
}

static void set_fixed_colour(Game *g, uint8_t level) {
    uint8_t colour = level | NO_FIXED_COLOUR;
    set_ram8(g, WRAM_FIXED_RED, colour);
    set_ram8(g, WRAM_FIXED_GREEN, colour);
    set_ram8(g, WRAM_FIXED_BLUE, colour);
}

static void show_region_warning(Game *g) {
    load_palettes(g, 0x12u);
    show_text(g, 0x15u);
    fade_in(g);
    wait_frames(g, 0x78u);
    fade_out(g);
    clear_screen(g);
    task_yield(g);
}

static void load_sounds(Game *g, uint8_t number) {
    set_a8(g, number);
    g->y = LOAD_SAMPLES;
    sound_upload(g);
}

static void load_sound_driver(Game *g) {
    set_a8(g, 0u);
    sound_upload(g);
    set_ram8(g, OPTION_FLAG, 0u);
    set_ram8(g, WRAM_SOUND_LOADED, 1u);
    load_sounds(g, 1u);
    load_sounds(g, 2u);
    set_ram8(g, NOTHING_LOADED, 0xFFu);
    set_ram8(g, WRAM_SONG, 0xFFu);
}

static void start_sound(Game *g) {
    if (ram8(g, WRAM_SOUND_LOADED) == 0u) {
        clear_screen(g);
        task_yield(g);
        show_text(g, 0x06u);
        fade_in(g);
        wait_frames(g, 0x78u);
    }
    if (ram8(g, WRAM_SOUND_LOADED) == 0u) {
        load_sound_driver(g);
    }
}

static bool copy_rom_header(Game *g) {
    bool is_new = false;
    for (uint32_t i = 0u; i < HEADER_BYTES; i++) {
        uint8_t value = rom8(g, ROM_HEADER + i);
        is_new = is_new || value != ram8(g, WRAM_HEADER_COPY + i);
        set_ram8(g, WRAM_HEADER_COPY + i, value);
    }
    return is_new;
}

static void set_default_options(Game *g) {
    for (uint32_t i = 0u; i < PAD_CONFIG_BYTES; i++) {
        set_ram8(g, WRAM_PAD_CONFIG + i, rom8(g, TASK_BOOT_PAD_CONFIG + i));
    }
    wait_frames(g, 0x1Eu);
}

static bool is_logo_skipped(Game *g) {
    check_logo_skip(g);
    return !g->z;
}

static void show_logo(Game *g) {
    for (uint8_t level = COLOUR_LEVELS; level > 0u; level--) {
        set_fixed_colour(g, level);
        wait_frames(g, 2u);
        if (is_logo_skipped(g)) {
            return;
        }
    }
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    wait_frames(g, 0x1Cu);
    for (uint32_t left = LOGO_STEPS; left > 0u; left--) {
        uint8_t step = rom8(g, TASK_BOOT_DATA_2 + left - 1u);
        copy_ram(g, WRAM_PALETTE + 0x40u, WRAM_PALETTE + (step & 0xF0u), LOGO_COLOURS);
        set_ram8(g, WRAM_PALETTE_DIRTY, LOGO_COLOURS);
        wait_frames(g, step & 0x0Fu);
        if (is_logo_skipped(g)) {
            return;
        }
    }
    wait_frames(g, 0x32u);
}

static void hide_logo(Game *g) {
    uint8_t level = (uint8_t)((ram8(g, WRAM_FIXED_RED) & COLOUR_LEVELS) - 1u);
    set_ram8(g, WRAM_COLOUR_MATH, FADE_LAYERS);
    while (++level != COLOUR_LEVELS) {
        set_fixed_colour(g, level);
        task_yield(g);
    }
    set_ram8(g, WRAM_BRIGHTNESS, SCREEN_OFF);
    task_yield(g);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    set_fixed_colour(g, 0u);
    set_ram8(g, SKIP_LOGO, 0u);
}

ROUTINE(task_boot) {
    load_graphics(g, 0x20u);
    load_graphics(g, 0x2Cu);
    load_palettes(g, 0x5Eu);
    clear_both_tilemaps(g);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    clear_screen(g);
    task_yield(g);
    if ((reg_read8(g, STAT78) & IS_PAL) != 0u) {
        show_region_warning(g);
    }
    load_palettes(g, 0x12u);
    boot_cx4(g);
    start_sound(g);
    fade_out(g);
    sound_stop_all(g);
    wait_frames(g, 0x1Eu);
    clear_both_tilemaps(g);
    clear_screen(g);
    show_text(g, 0x05u);
    if (copy_rom_header(g)) {
        set_default_options(g);
    }
    set_a8(g, ram8(g, OPTION_SOUND));
    sound_queue(g);
    task_yield(g);
    set_a8(g, CAPCOM_SONG);
    sound_play_song(g);
    g->y = 0xFFu;
    sound_raise_music(g);
    wait_frames(g, 0x1Eu);
    set_ram8(g, WRAM_BRIGHTNESS, FULL_BRIGHTNESS);
    set_ram8(g, WRAM_COLOUR_MATH, FADE_LAYERS);
    show_logo(g);
    hide_logo(g);
    main_loop(g);
}

ROUTINE(jump_title_screen) {
    run_wireframe_logo(g);
}

ROUTINE(check_logo_skip) {
    uint8_t pressed = (ram8(g, WRAM_PAD1_HELD) | ram8(g, WRAM_PAD1_HELD + 1u)) & 0xF0u;
    if (ram8(g, SKIP_LOGO) == 0u && pressed != 0u) {
        set_ram8(g, SKIP_LOGO, pressed);
        sound_stop_all(g);
    }
    g->z = ram8(g, SKIP_LOGO) == 0u;
}
