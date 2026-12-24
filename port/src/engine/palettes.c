#include "hardware.h"

#define SAVED_PALETTE 0x1A400u
#define WHITE_PALETTE 0x1A600u
#define SPRITE_COLOURS 0x180u
#define BACK_BYTES 0x100u
#define SPRITE_BYTES 0x80u
#define COLOUR_CHANGE 0x0000u
#define OLD_COLOUR 0x0002u
#define RED 0x001Fu
#define GREEN 0x03E0u
#define BLUE 0x7C00u
#define WHITE 0x7FFFu
#define FLASHES_LEFT 0x0059u

ROUTINE(save_palette_white) {
    copy_ram(g, WHITE_PALETTE, WRAM_PALETTE, BACK_BYTES);
    copy_ram(g, WHITE_PALETTE + BACK_BYTES, WRAM_PALETTE + SPRITE_COLOURS, SPRITE_BYTES);
}

static void load_palette_copy(Game *g, uint32_t from) {
    copy_ram(g, WRAM_PALETTE, from, BACK_BYTES);
    copy_ram(g, WRAM_PALETTE + SPRITE_COLOURS, from + BACK_BYTES, SPRITE_BYTES);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
}

ROUTINE(load_palette_white) {
    load_palette_copy(g, WHITE_PALETTE);
}

ROUTINE(load_palette_saved) {
    load_palette_copy(g, SAVED_PALETTE);
}

static void change_palette(Game *g, void (*change_channel)(Game *g)) {
    static const uint16_t CHANNELS[] = {RED, GREEN, BLUE};
    uint16_t end = g->y;
    do {
        set_ram16(g, OLD_COLOUR, ram16(g, WRAM_PALETTE + g->x));
        set_ram16(g, WRAM_PALETTE + g->x, 0u);
        for (uint32_t i = 0u; i < 3u; i++) {
            g->a = CHANNELS[i];
            change_channel(g);
        }
        g->x = (uint16_t)(g->x + 2u);
    } while (g->x != end);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
}

static void add_colour_bits(Game *g, uint16_t bits) {
    set_ram16(g, WRAM_PALETTE + g->x, ram16(g, WRAM_PALETTE + g->x) | bits);
}

ROUTINE(palette_add_long) {
    palette_add(g);
}

ROUTINE(palette_add) {
    change_palette(g, palette_add_channel);
}

ROUTINE(palette_add_channel) {
    uint16_t channel = g->a;
    uint16_t sum = (uint16_t)((ram16(g, COLOUR_CHANGE) & channel) + (ram16(g, OLD_COLOUR) & channel));
    add_colour_bits(g, sum < channel ? sum : channel);
}

ROUTINE(palette_subtract_long) {
    palette_subtract(g);
}

ROUTINE(palette_subtract) {
    change_palette(g, palette_subtract_channel);
}

ROUTINE(palette_subtract_channel) {
    uint16_t channel = g->a;
    uint16_t left = (uint16_t)((ram16(g, OLD_COLOUR) & channel) - (ram16(g, COLOUR_CHANGE) & channel));
    add_colour_bits(g, left < 0x8000u ? left : 0u);
}

static void whiten(Game *g, uint16_t first, uint16_t end) {
    g->x = first;
    g->y = end;
    palette_add(g);
}

static void wait_frames(Game *g, uint8_t frames) {
    set_a8(g, frames);
    task_wait(g);
}

ROUTINE(flash_white) {
    set_ram8(g, FLASHES_LEFT, 3u);
    save_palette_white(g);
    do {
        wait_frames(g, 8u);
        set_ram16(g, COLOUR_CHANGE, WHITE);
        whiten(g, 0u, BACK_BYTES);
        whiten(g, SPRITE_COLOURS, SPRITE_COLOURS + SPRITE_BYTES);
        wait_frames(g, 2u);
        load_palette_white(g);
        add_ram8(g, FLASHES_LEFT, -1);
    } while (ram8(g, FLASHES_LEFT) != 0u);
}
