#include "hardware.h"

#define FADE_STEP 0x0000u
#define FADE_OLD_COLOUR 0x08C4u
#define FADE_NEW_COLOUR 0x08C6u
#define PALETTE_LINE_SHIFT 5u
#define FULL_BRIGHTNESS 0x0Fu
#define SCREEN_OFF 0x80u
#define BIG_SPRITE_LIST 0x1E28u
#define BIG_SPRITE_BYTES 8u
#define BIG_SPRITES_END 0x1F69u
#define BIG_SPRITE_TARGET 0x6295u
#define BIG_SPRITE_PROGRAM 8u
#define OBJECT_PROGRAM 2u
#define POINT_A 0x0000u
#define POINT_B 0x0002u

ROUTINE(save_fade_palette) {
    uint16_t first = (uint16_t)((g->a & 0xFFu) << PALETTE_LINE_SHIFT);
    uint32_t at = 0u;
    set_ram16(g, WRAM_FADE_PALETTE_INDEX, first);
    do {
        set_ram16(g, WRAM_FADE_PALETTE + at, ram16(g, WRAM_PALETTE + first + at));
        at += 2u;
    } while (at != g->y);
}

ROUTINE(fade_palette_long) {
    uint16_t bytes = g->y;
    set_ram16(g, WRAM_FADE_PALETTE_AMOUNT, g->a & 0xFFu);
    g->x = ram16(g, WRAM_FADE_PALETTE_INDEX);
    g->y = 0u;
    do {
        g->a = ram16(g, WRAM_FADE_PALETTE + g->y);
        fade_colour(g);
        set_ram16(g, WRAM_PALETTE + g->x, g->a);
        g->x = (uint16_t)(g->x + 2u);
        g->y = (uint16_t)(g->y + 2u);
    } while (g->y != bytes);
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
}

static uint16_t fade_channel(const Game *g, uint16_t channel) {
    uint16_t left = (uint16_t)((ram16(g, FADE_OLD_COLOUR) & channel) - ram16(g, FADE_STEP));
    return left < 0x8000u ? left : 0u;
}

ROUTINE(fade_colour) {
    set_ram16(g, FADE_OLD_COLOUR, g->a);
    set_ram16(g, FADE_STEP, ram16(g, WRAM_FADE_PALETTE_AMOUNT));
    set_ram16(g, FADE_NEW_COLOUR, fade_channel(g, 0x001Fu));
    fade_colour_next_channel(g);
    set_ram16(g, FADE_NEW_COLOUR, ram16(g, FADE_NEW_COLOUR) | fade_channel(g, 0x03E0u));
    fade_colour_next_channel(g);
    g->a = ram16(g, FADE_NEW_COLOUR) | fade_channel(g, 0x7C00u);
}

ROUTINE(fade_colour_next_channel) {
    set_ram16(g, FADE_STEP, (uint16_t)(ram16(g, FADE_STEP) << 5));
}

ROUTINE(screen_off) {
    uint8_t level = ram8(g, WRAM_BRIGHTNESS) | SCREEN_OFF;
    if ((reg_read8(g, RDNMI) & 0x80u) != 0u) {
        reg_read8(g, RDNMI);
    }
    reg_write8(g, INIDISP, level);
    set_ram8(g, WRAM_BRIGHTNESS, level);
}

ROUTINE(screen_on) {
    set_ram8(g, WRAM_BRIGHTNESS, FULL_BRIGHTNESS);
}

ROUTINE(nmi_on) {
    set_a8(g, ram8(g, WRAM_NMITIMEN) | NMI_ON);
    reg_write8(g, NMITIMEN, (uint8_t)g->a);
}

ROUTINE(nmi_off) {
    reg_write8(g, NMITIMEN, ram8(g, WRAM_NMITIMEN) & PAD_READ_ON);
}

static void draw_big_sprite(Game *g, uint8_t at) {
    uint32_t sprite = BIG_SPRITE_LIST + at;
    reg_write16(g, CX4_REGISTERS, rom16(g, CX4_PICTURES + ram8(g, sprite)));
    reg_write16(g, CX4_REGISTERS + 2u, 0x28u);
    reg_write16(g, BIG_SPRITE_TARGET, ram16(g, sprite + 7u));
    reg_write8(g, CX4_REGISTERS + 0x06u, ram8(g, sprite + 1u));
    reg_write8(g, CX4_REGISTERS + 0x07u, ram8(g, sprite + 2u));
    reg_write8(g, CX4_REGISTERS + 0x08u, ram8(g, sprite + 3u));
    reg_write8(g, CX4_REGISTERS + 0x0Fu, 0u);
    reg_write8(g, CX4_REGISTERS + 0x10u, ram8(g, sprite + 4u));
    reg_write8(g, CX4_REGISTERS + 0x11u, ram8(g, sprite + 5u));
    reg_write8(g, CX4_REGISTERS + 0x24u, 0u);
    reg_write8(g, CX4_REGISTERS + 0x25u, ram8(g, sprite + 6u));
    reg_write8(g, CX4_REGISTERS + 0x26u, 0u);
    set_a8(g, BIG_SPRITE_PROGRAM);
    g->x = 1u;
    g->y = at == 0u ? 1u : 0u;
    cx4_load_and_run(g);
}

ROUTINE(cx4_draw_big_sprites) {
    uint8_t at = 0u;
    if (ram8(g, BIG_SPRITES_END) == 0u) {
        return;
    }
    reg_write8(g, CX4_LOCK_PAGES, 0u);
    do {
        draw_big_sprite(g, at);
        at = (uint8_t)(at + BIG_SPRITE_BYTES);
    } while (at != ram8(g, BIG_SPRITES_END));
    g->y = at;
    set_a8(g, OBJECT_PROGRAM);
    g->x = 0u;
    cx4_load_page(g);
    reg_write8(g, CX4_LOCK_PAGES, 1u);
    set_ram8(g, BIG_SPRITES_END, 0u);
    add_ram8(g, WRAM_BIG_UPLOAD, 1);
}

static void check_range(Game *g, uint16_t a, uint16_t b, uint32_t ranges) {
    uint32_t between = (uint32_t)a + (uint16_t)~b + (g->c ? 1u : 0u);
    uint16_t from_edge = (uint16_t)(between + rom16(g, ranges + (uint8_t)g->x) + (between >> 16));
    g->c = from_edge >= rom16(g, ranges + 2u + (uint8_t)g->x);
}

static void check_box(Game *g, uint16_t x, uint16_t y) {
    g->c = true;
    check_range(g, x, obj16(g, OBJ_X), POINT_IN_BOX_DATA);
    if (!g->c) {
        g->c = true;
        check_range(g, y, obj16(g, OBJ_Y), POINT_IN_BOX_DATA_3);
    }
}

ROUTINE(point_in_box) {
    check_box(g, ram16(g, POINT_A), ram16(g, POINT_B));
}

ROUTINE(point_in_range) {
    check_range(g, ram16(g, POINT_A), ram16(g, POINT_B), POINT_IN_RANGE_DATA);
}

ROUTINE(player_in_x_range) {
    g->c = true;
    check_range(g, obj16(g, OBJ_X), ram16(g, WRAM_PLAYER_X), POINT_IN_RANGE_DATA);
}

ROUTINE(player_in_y_range) {
    g->c = true;
    check_range(g, ram16(g, WRAM_PLAYER_Y), obj16(g, OBJ_X), PLAYER_IN_Y_RANGE_DATA);
}

ROUTINE(player_in_box) {
    check_box(g, ram16(g, WRAM_PLAYER_X), ram16(g, WRAM_PLAYER_Y));
}
