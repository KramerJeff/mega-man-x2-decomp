#include "helpers.h"

#define AT_X 0x0000u
#define AT_Y 0x0002u
#define TILE_STEP 0x0008u
#define BLOCKS_LEFT 0x000Au
#define RUN_VRAM 0x000Cu
#define REST_VRAM 0x0012u
#define FIRST_LINE 0x0014u
#define SECOND_LINE 0x0018u
#define RUN_BLOCKS 0x001Cu
#define REST_BLOCKS 0x001Eu
#define PATCH 0x0020u
#define VIEW_EDGE 0x0022u
#define BLOCK_NUMBERS 0x0024u
#define REST_COUNT 0x0026u
#define LAYER_OFFSET 0x0028u
#define OFFSET_X 0x002Cu
#define OFFSET_Y 0x002Eu

#define RUN_COUNT WRAM_DRAW_X
#define RUN_STARTED WRAM_DRAW_Y
#define RUN_MODE WRAM_DRAW_LAST_X
#define RUN_AXIS WRAM_DRAW_LAST_Y

#define PATCH_BANK 0x040000u
#define RAM_BANK 0x7Eu
#define FRONT_VRAM 0x5000u
#define BACK_VRAM 0x5800u
#define END_OF_BACK_VRAM 0x6000u
#define BACK_OFFSET 0x7E00u
#define LONG_QUEUE_MASK 0x07FFu
#define TILEMAP_ROW 0x001Fu
#define TILEMAP_COLUMN 0x03E0u
#define TILES_ACROSS 0x20u
#define TILES_DOWN 0x01u

ROUTINE(change_blocks) {
    set_ram16(g, OFFSET_X, 0u);
    set_ram16(g, OFFSET_Y, 0u);
    change_blocks_at(g);
}

static uint16_t patch_word(Game *g, uint32_t at) {
    return mem16(g, PATCH_BANK | at);
}

static void start_layer(Game *g, bool is_front) {
    set_ram16(g, WRAM_DRAW_VRAM, FRONT_VRAM);
    set_ram16(g, WRAM_DRAW_BLOCKS, ram16(g, WRAM_BLOCKS_FRONT));
    if (!is_front) {
        set_ram16(g, WRAM_DRAW_VRAM, BACK_VRAM);
        set_ram16(g, WRAM_DRAW_BLOCKS, ram16(g, WRAM_BLOCKS_BACK));
    }
}

static void change_block(Game *g) {
    uint16_t offset = ram16(g, LAYER_OFFSET);
    if (offset == 0u) {
        block_address_front_long(g);
    } else {
        block_address_back_long(g);
    }
    set_ram16(g, WRAM_BLOCK_MAP + (uint16_t)(g->a + offset), patch_word(g, ram16(g, BLOCK_NUMBERS)));
    change_blocks_add_visible(g);
    add_ram16(g, BLOCK_NUMBERS, 2);
    add_ram16(g, AT_X + ram16(g, RUN_AXIS), 0x10);
}

static bool change_run(Game *g, uint16_t entry) {
    uint16_t head = patch_word(g, entry);
    bool is_column = (head & 1u) != 0u;
    set_ram16(g, RUN_STARTED, 0u);
    set_ram16(g, RUN_COUNT, 0u);
    set_ram16(g, RUN_AXIS, 0u);
    if ((head & 0x7Fu) == 0u) {
        return false;
    }
    set_ram16(g, RUN_AXIS, is_column ? 2u : 0u);
    set_ram16(g, TILE_STEP, is_column ? TILES_DOWN : TILES_ACROSS);
    set_ram16(g, RUN_MODE, head & 0x81u);
    set_ram16(g, AT_X, (uint16_t)(patch_word(g, entry + 1u) + ram16(g, OFFSET_X)));
    set_ram16(g, AT_Y, (uint16_t)(patch_word(g, entry + 3u) + ram16(g, OFFSET_Y)));
    set_ram16(g, BLOCK_NUMBERS, (uint16_t)(patch_word(g, entry + 5u) + ram16(g, PATCH)));
    set_ram16(g, BLOCKS_LEFT, (head & 0x7Fu) >> 1);
    do {
        change_block(g);
        add_ram16(g, BLOCKS_LEFT, -1);
    } while (ram16(g, BLOCKS_LEFT) != 0u);
    if (ram16(g, RUN_COUNT) != 0u) {
        change_blocks_upload_run(g);
    }
    return true;
}

ROUTINE(change_blocks_at) {
    uint8_t number = (uint8_t)(g->a * 2u);
    uint16_t page = g->dp;
    uint8_t bank = g->db;
    uint16_t stage_list = rom16(g, BLOCK_PATCHES + ram8(g, WRAM_STAGE) * 2u);
    uint16_t patch = rom16(g, BLOCK_PATCHES + (uint16_t)(number + stage_list));
    uint16_t head = patch_word(g, patch);
    uint16_t place = 1u;
    g->dp = 0u;
    g->db = (uint8_t)(PATCH_BANK >> 16);
    set_ram16(g, PATCH, patch);
    start_layer(g, head == 0u || (head & 1u) != 0u);
    if (head != 0u) {
        set_ram16(g, LAYER_OFFSET, (head & 1u) != 0u ? 0u : BACK_OFFSET);
        while (change_run(g, (uint16_t)(patch + place))) {
            place = (uint16_t)(place + 7u);
        }
        g->y = (uint8_t)place;
    } else {
        g->y = number;
    }
    g->dp = page;
    g->db = bank;
}

ROUTINE(change_blocks_add_visible) {
    change_blocks_check_near_screen(g);
    if (!g->z && g->c) {
        return;
    }
    add_ram16(g, RUN_COUNT, 1);
    if (ram16(g, RUN_STARTED) == 0u) {
        set_ram16(g, RUN_STARTED, 1u);
        set_ram16(g, RUN_BLOCKS, ram16(g, BLOCK_NUMBERS));
        change_blocks_vram_address(g);
    }
}

static bool is_near(Game *g, uint32_t place, uint32_t layer_place, uint16_t half_view, uint16_t reach) {
    uint16_t middle = (uint16_t)(ram16(g, layer_place) + half_view);
    uint16_t distance = (uint16_t)((ram16(g, place) & 0xFFF0u) + 8u - middle + reach);
    uint16_t limit = (uint16_t)(reach * 2u);
    set_ram16(g, VIEW_EDGE, middle);
    g->c = distance >= limit;
    g->z = distance == limit;
    return !g->c;
}

ROUTINE(change_blocks_check_near_screen) {
    bool is_front = ram16(g, LAYER_OFFSET) == 0u;
    if (is_near(g, AT_X, is_front ? WRAM_CAMERA_X : WRAM_BACK_LAYER_X, 0x80u, 0x98u)) {
        is_near(g, AT_Y, is_front ? WRAM_CAMERA_Y : WRAM_BACK_LAYER_Y, 0x70u, 0x78u);
    }
}

ROUTINE(change_blocks_upload_run) {
    uint16_t place = g->y;
    if ((ram16(g, TILE_STEP) & 1u) != 0u) {
        change_blocks_split_column(g);
    } else {
        change_blocks_split_row(g);
    }
    if (!g->c) {
        change_blocks_queue_tiles(g);
        set_ram16(g, RUN_VRAM, ram16(g, REST_VRAM));
        set_ram16(g, RUN_BLOCKS, ram16(g, REST_BLOCKS));
        set_ram16(g, RUN_COUNT, ram16(g, REST_COUNT));
    }
    change_blocks_queue_tiles(g);
    g->y = place;
}

static void split_run(Game *g, uint16_t first_count) {
    set_ram16(g, REST_VRAM, ram16(g, RUN_VRAM));
    set_ram16(g, REST_BLOCKS, ram16(g, RUN_BLOCKS));
    set_ram16(g, REST_COUNT, first_count);
    add_ram16(g, RUN_COUNT, -(int)first_count);
    add_ram16(g, RUN_BLOCKS, first_count * 2);
}

ROUTINE(change_blocks_split_row) {
    uint16_t vram = ram16(g, RUN_VRAM);
    uint16_t line_end = vram | TILEMAP_ROW;
    uint16_t end = (uint16_t)(ram16(g, RUN_COUNT) * 2u - 1u + vram);
    uint16_t next = (uint16_t)((vram & ~TILEMAP_ROW) + 0x400u);
    uint16_t layer_end = ram16(g, LAYER_OFFSET) == 0u ? BACK_VRAM : END_OF_BACK_VRAM;
    set_ram16(g, VIEW_EDGE, end);
    g->c = line_end >= end;
    if (g->c) {
        return;
    }
    split_run(g, (uint16_t)(line_end + 1u - vram) >> 1);
    set_ram16(g, VIEW_EDGE, layer_end);
    set_ram16(g, RUN_VRAM, next < layer_end ? next : (uint16_t)(next - 0x800u));
}

ROUTINE(change_blocks_split_column) {
    uint16_t vram = ram16(g, RUN_VRAM);
    uint16_t column_end = vram | TILEMAP_COLUMN;
    uint16_t end = (uint16_t)((ram16(g, RUN_COUNT) - 1u) * 0x40u + vram);
    set_ram16(g, VIEW_EDGE, end);
    g->c = column_end >= end;
    if (g->c) {
        return;
    }
    split_run(g, (uint16_t)(column_end + 0x20u - vram) >> 6);
    set_ram16(g, RUN_VRAM, vram & (uint16_t)~TILEMAP_COLUMN);
}

static void start_line(Game *g, uint32_t line, uint16_t at, uint16_t vram) {
    uint32_t to = at;
    set_ram16(g, line, at);
    set_ram16(g, line + 2u, RAM_BANK);
    set_ram8(g, to, ram8(g, RUN_MODE));
    set_ram16(g, to + 1u, vram);
    set_ram8(g, to + 3u, (uint8_t)(ram16(g, RUN_COUNT) * 4u));
}

ROUTINE(change_blocks_queue_tiles) {
    uint16_t first = (uint16_t)((ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) & LONG_QUEUE_MASK) + (uint16_t)WRAM_VRAM_LONG_QUEUE);
    uint16_t second = (uint16_t)(ram16(g, RUN_COUNT) * 4u + 4u + first);
    uint16_t vram = ram16(g, RUN_VRAM);
    uint32_t bank_place = ram16(g, LAYER_OFFSET) == 0u ? WRAM_BLOCKS_FRONT : WRAM_BLOCKS_BACK;
    uint8_t bank = g->db;
    start_line(g, FIRST_LINE, first, vram);
    start_line(g, SECOND_LINE, second, (uint16_t)(vram + ram16(g, TILE_STEP)));
    g->y = 4u;
    do {
        uint16_t number = patch_word(g, ram16(g, RUN_BLOCKS));
        set_ram16(g, BLOCK_NUMBERS, (uint16_t)(number * 8u + ram16(g, WRAM_DRAW_BLOCKS)));
        g->db = ram8(g, bank_place + 2u);
        if (ram16(g, RUN_AXIS) != 0u) {
            change_blocks_copy_down(g);
        } else {
            change_blocks_copy_across(g);
        }
        add_ram16(g, RUN_BLOCKS, 2);
        add_ram16(g, RUN_COUNT, -1);
    } while (ram16(g, RUN_COUNT) != 0u);
    g->db = bank;
    set_ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE, (uint16_t)(g->y + second - (uint16_t)WRAM_VRAM_LONG_QUEUE));
}

static void copy_tile(Game *g, uint32_t line, uint32_t offset) {
    uint16_t from = ram16(g, BLOCK_NUMBERS);
    uint16_t tile = mem16(g, ((uint32_t)g->db << 16) | from);
    set_ram16(g, BLOCK_NUMBERS, (uint16_t)(from + 2u));
    set_ram16(g, ram24(g, line) + g->y + offset, tile);
}

ROUTINE(change_blocks_copy_across) {
    copy_tile(g, FIRST_LINE, 0u);
    copy_tile(g, FIRST_LINE, 2u);
    copy_tile(g, SECOND_LINE, 0u);
    copy_tile(g, SECOND_LINE, 2u);
    g->y = (uint16_t)(g->y + 4u);
}

ROUTINE(change_blocks_copy_down) {
    copy_tile(g, FIRST_LINE, 0u);
    copy_tile(g, SECOND_LINE, 0u);
    copy_tile(g, FIRST_LINE, 2u);
    copy_tile(g, SECOND_LINE, 2u);
    g->y = (uint16_t)(g->y + 4u);
}

ROUTINE(change_blocks_vram_address) {
    uint16_t x = ram16(g, AT_X);
    uint16_t y = ram16(g, AT_Y);
    set_ram16(g, RUN_VRAM, (uint16_t)(ram16(g, WRAM_DRAW_VRAM) + ((x & 0x100u) << 2) + ((x & 0xF0u) >> 3) + ((y & 0xF0u) << 2)));
}
