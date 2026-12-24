#include "helpers.h"

#define AT_X 0x00u
#define AT_Y 0x02u
#define CELL_VRAM 0x10u
#define CELL_LAYOUT 0x14u
#define TOP_RUN 0x20u
#define BOTTOM_RUN 0x24u
#define LAYOUT_FROM 0x10u
#define SCREENS_FROM 0x18u
#define BIG_BLOCKS_FROM 0x20u
#define LAYER 0xD6u

#define FRONT_VRAM 0x5000u
#define BACK_VRAM 0x5800u
#define NEXT_TILEMAP 0x0400u
#define TILE_ROW 0x20u
#define BLOCK_PIXELS 0x10u
#define SCREEN_BLOCKS 0x10u
#define VIEW_WIDTH 0x100u
#define VIEW_HEIGHT 0xE8u
#define ROW_BLOCKS 0x12u
#define LAYOUT_WIDTH 0x20u
#define LAYOUT_BYTES 0x400u
#define RUN_HEAD 4u
#define COLUMN_BYTES 0x40u
#define COLUMN_RUN (RUN_HEAD + COLUMN_BYTES)
#define LONG_QUEUE_MASK 0x07FFu
#define ACROSS 0x80u
#define DOWN 0x81u
#define END_OF_LAYOUT 0xFFu
#define SAME_VALUE 0x80u
#define LAYER_RECORD 3u

static void draw_screen(Game *g) {
    uint8_t bank = g->db;
    g->a = 0xF0u;
    for (;;) {
        for (uint32_t i = 0u; i < 2u; i++) {
            draw_screen_row(g);
            if (g->n) {
                g->db = bank;
                return;
            }
        }
        uint16_t row = g->a;
        task_yield(g);
        g->a = row;
    }
}

ROUTINE(draw_front_screen) {
    select_front_layer(g);
    draw_screen(g);
}

ROUTINE(draw_back_screen) {
    select_back_layer(g);
    draw_screen(g);
}

static void set_place(Game *g, uint16_t x, uint16_t y) {
    set_obj16(g, AT_X, x);
    set_obj16(g, AT_Y, y);
}

ROUTINE(draw_screen_row) {
    uint16_t row = g->a;
    set_place(g, ram16(g, WRAM_DRAW_X), (uint16_t)(row + ram16(g, WRAM_DRAW_Y)));
    draw_map_row(g);
    g->a = (uint16_t)(row - BLOCK_PIXELS);
    g->n = g->a >= 0x8000u;
}

static void draw_back_part(Game *g, void (*draw)(Game *g)) {
    uint16_t page = g->dp;
    uint8_t bank = g->db;
    g->dp = 0u;
    select_back_layer(g);
    draw(g);
    g->db = bank;
    g->dp = page;
}

ROUTINE(draw_back_row) {
    draw_back_part(g, draw_map_row);
}

ROUTINE(draw_back_column) {
    draw_back_part(g, draw_map_column);
}

static void draw_edges(Game *g) {
    check_layer_moved_x(g);
    if (!g->z) {
        draw_edge_column(g);
    }
    check_layer_moved_y(g);
    if (!g->z) {
        draw_edge_row(g);
    }
}

ROUTINE(draw_front_edges) {
    uint16_t page = g->dp;
    uint8_t bank = g->db;
    g->dp = 0u;
    select_front_layer(g);
    draw_edges(g);
    g->db = bank;
    g->dp = page;
}

ROUTINE(draw_back_edges) {
    uint16_t page = g->dp;
    uint8_t bank = g->db;
    g->dp = 0u;
    select_back_layer(g);
    draw_edges(g);
    g->db = bank;
    g->dp = page;
}

static void compare_tiles(Game *g, uint32_t now, uint32_t last) {
    uint16_t moved = (uint16_t)((ram16(g, last) & 0xFFF8u) - (ram16(g, now) & 0xFFF8u));
    g->z = moved == 0u;
    g->n = moved >= 0x8000u;
}

ROUTINE(check_layer_moved_x) {
    compare_tiles(g, WRAM_DRAW_X, WRAM_DRAW_LAST_X);
}

ROUTINE(check_layer_moved_y) {
    compare_tiles(g, WRAM_DRAW_Y, WRAM_DRAW_LAST_Y);
}

ROUTINE(draw_edge_column) {
    set_place(g, (uint16_t)(ram16(g, WRAM_DRAW_X) + (g->n ? VIEW_WIDTH : 0u)), ram16(g, WRAM_DRAW_Y));
    draw_map_column(g);
}

ROUTINE(draw_edge_row) {
    set_place(g, ram16(g, WRAM_DRAW_X), (uint16_t)(ram16(g, WRAM_DRAW_Y) + (g->n ? VIEW_HEIGHT : 0u)));
    draw_map_row(g);
}

ROUTINE(draw_map_column) {
    queue_map_column(g);
}

ROUTINE(draw_map_row) {
    queue_map_row(g);
}

static uint16_t map_block_at(const Game *g, uint16_t layout, uint16_t x, uint16_t y) {
    uint32_t screen = ram8(g, layout) * 0x200u;
    return (uint16_t)(screen + ram16(g, WRAM_DRAW_BLOCK_MAP) + ((x & 0xF0u) >> 3) + ((y & 0xF0u) << 1));
}

static uint32_t block_tiles(const Game *g, uint16_t block) {
    uint16_t at = (uint16_t)(ram16(g, block) * 8u + ram16(g, WRAM_DRAW_BLOCKS));
    return ((uint32_t)ram8(g, WRAM_DRAW_BLOCKS + 2u) << 16) | at;
}

static uint16_t block_tile(Game *g, uint32_t tiles, uint32_t number) {
    return mem16(g, (tiles & 0xFF0000u) | (uint16_t)(tiles + number * 2u));
}

static void queue_word(Game *g, uint32_t at, uint16_t value) {
    set_ram16(g, WRAM_VRAM_LONG_QUEUE + at, value);
}

static void start_run(Game *g, uint32_t at, uint8_t mode, uint16_t vram, uint8_t size) {
    set_ram8(g, WRAM_VRAM_LONG_QUEUE + at, mode);
    queue_word(g, at + 1u, vram);
    set_ram8(g, WRAM_VRAM_LONG_QUEUE + at + 3u, size);
}

ROUTINE(queue_map_column) {
    uint16_t x = obj16(g, AT_X);
    uint16_t y = obj16(g, AT_Y);
    uint16_t start = ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE);
    uint16_t vram;
    uint16_t layout;
    uint32_t row = (y & 0xF0u) >> 4;
    find_map_cell(g);
    vram = obj16(g, CELL_VRAM) & 0xFC1Fu;
    layout = obj16(g, CELL_LAYOUT);
    start_run(g, start, DOWN, vram, COLUMN_BYTES);
    start_run(g, start + COLUMN_RUN, DOWN, (uint16_t)(vram + 1u), COLUMN_BYTES);
    for (uint32_t left = SCREEN_BLOCKS; left != 0u; left--) {
        uint32_t tiles = block_tiles(g, map_block_at(g, layout, x, (uint16_t)(row * BLOCK_PIXELS)));
        uint32_t at = start + RUN_HEAD + row * 4u;
        queue_word(g, at, block_tile(g, tiles, 0u));
        queue_word(g, at + COLUMN_RUN, block_tile(g, tiles, 1u));
        queue_word(g, at + 2u, block_tile(g, tiles, 2u));
        queue_word(g, at + COLUMN_RUN + 2u, block_tile(g, tiles, 3u));
        if (++row == SCREEN_BLOCKS) {
            uint16_t top = ram16(g, WRAM_DRAW_LAYOUT);
            row = 0u;
            layout = (uint16_t)(((layout - top + LAYOUT_WIDTH) & (LAYOUT_BYTES - 1u)) + top);
        }
    }
    set_ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE, (uint16_t)(ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) + COLUMN_RUN * 2u));
    g->db = ram8(g, WRAM_DRAW_BLOCKS + 2u);
}

static void set_queue_pointer(Game *g, uint32_t at, uint32_t place) {
    set_obj16(g, at, (uint16_t)(WRAM_VRAM_LONG_QUEUE + place));
    set_obj16(g, at + 2u, 0x7Eu);
}

static uint32_t queue_row_part(Game *g, uint32_t start, uint16_t block, uint16_t vram, uint32_t count) {
    uint32_t run = RUN_HEAD + count * 4u;
    start_run(g, start, ACROSS, vram, (uint8_t)(count * 4u));
    start_run(g, start + run, ACROSS, (uint16_t)(vram + TILE_ROW), (uint8_t)(count * 4u));
    for (uint32_t i = 0u; i < count; i++) {
        uint32_t tiles = block_tiles(g, (uint16_t)(block + i * 2u));
        uint32_t at = start + RUN_HEAD + i * 4u;
        queue_word(g, at, block_tile(g, tiles, 0u));
        queue_word(g, at + 2u, block_tile(g, tiles, 1u));
        queue_word(g, at + run, block_tile(g, tiles, 2u));
        queue_word(g, at + run + 2u, block_tile(g, tiles, 3u));
    }
    set_queue_pointer(g, TOP_RUN, start);
    set_queue_pointer(g, BOTTOM_RUN, start + run);
    g->y = (uint16_t)run;
    return start + run * 2u;
}

ROUTINE(queue_map_row) {
    uint16_t x = obj16(g, AT_X);
    uint16_t y = obj16(g, AT_Y);
    uint32_t end = ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) & LONG_QUEUE_MASK;
    uint32_t count = SCREEN_BLOCKS - ((x & 0xF0u) >> 4);
    uint32_t left = ROW_BLOCKS;
    uint16_t vram;
    uint16_t layout;
    find_map_cell(g);
    vram = obj16(g, CELL_VRAM);
    layout = obj16(g, CELL_LAYOUT);
    for (;;) {
        end = queue_row_part(g, end, map_block_at(g, layout, x, y), vram, count);
        left -= count;
        if (left == 0u) {
            break;
        }
        count = left < SCREEN_BLOCKS ? left : SCREEN_BLOCKS;
        layout = (uint16_t)((layout & ~(LAYOUT_WIDTH - 1u)) | ((layout + 1u) & (LAYOUT_WIDTH - 1u)));
        x = 0u;
        vram = (vram ^ NEXT_TILEMAP) & 0xFFE0u;
    }
    set_ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE, (uint16_t)end);
    g->db = ram8(g, WRAM_DRAW_BLOCKS + 2u);
}

ROUTINE(redraw_front_block_long) {
    redraw_front_block(g);
}

static bool is_block_in_view(const Game *g) {
    uint16_t x = (uint16_t)(obj16(g, AT_X) - ram16(g, WRAM_DRAW_X) + BLOCK_PIXELS);
    uint16_t y = (uint16_t)(obj16(g, AT_Y) - ram16(g, WRAM_DRAW_Y) + BLOCK_PIXELS);
    return x < 0x120u && y < 0x100u;
}

static void queue_front_block(Game *g) {
    uint16_t start = ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE);
    uint32_t tiles;
    uint16_t vram;
    find_map_cell(g);
    vram = obj16(g, CELL_VRAM);
    tiles = block_tiles(g, map_block_at(g, obj16(g, CELL_LAYOUT), obj16(g, AT_X), obj16(g, AT_Y)));
    start_run(g, start, ACROSS, vram, 4u);
    start_run(g, start + 8u, ACROSS, (uint16_t)(vram + TILE_ROW), 4u);
    queue_word(g, start + 4u, block_tile(g, tiles, 0u));
    queue_word(g, start + 6u, block_tile(g, tiles, 1u));
    queue_word(g, start + 12u, block_tile(g, tiles, 2u));
    queue_word(g, start + 14u, block_tile(g, tiles, 3u));
    set_ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE, (uint16_t)(start + 16u));
}

ROUTINE(redraw_front_block) {
    uint16_t page = g->dp;
    g->dp = 0u;
    select_front_layer(g);
    if (is_block_in_view(g)) {
        queue_front_block(g);
    }
    g->dp = page;
}

ROUTINE(find_map_cell) {
    uint16_t x = obj16(g, AT_X);
    uint16_t y = obj16(g, AT_Y);
    set_obj16(g, CELL_VRAM, (uint16_t)(ram16(g, WRAM_DRAW_VRAM) + ((x & 0x100u) << 2) + ((x & 0xF0u) >> 3) + ((y & 0xF0u) << 2)));
    set_obj16(g, CELL_LAYOUT, (uint16_t)(ram16(g, WRAM_DRAW_LAYOUT) + ((x >> 8) & 0x1Fu) + ((y & 0x1F00u) >> 3)));
}

typedef struct {
    uint16_t vram;
    uint32_t x;
    uint32_t y;
    uint32_t last_x;
    uint32_t last_y;
    uint32_t layout;
    uint32_t block_map;
    uint32_t blocks;
} Layer;

static const Layer FRONT = {
    FRONT_VRAM, WRAM_CAMERA_X, WRAM_CAMERA_Y, WRAM_CAMERA_LAST_X, WRAM_CAMERA_LAST_Y,
    WRAM_MAP_FRONT, WRAM_BLOCK_MAP, WRAM_BLOCKS_FRONT
};

static const Layer BACK = {
    BACK_VRAM, WRAM_BACK_LAYER_X, WRAM_BACK_LAYER_Y, WRAM_BACK_LAYER_LAST_X, WRAM_BACK_LAYER_LAST_Y,
    WRAM_MAP_BACK, WRAM_BLOCK_MAP + 0x7E00u, WRAM_BLOCKS_BACK
};

static void select_layer(Game *g, const Layer *layer) {
    set_ram16(g, WRAM_DRAW_VRAM, layer->vram);
    set_ram16(g, WRAM_DRAW_X, ram16(g, layer->x));
    set_ram16(g, WRAM_DRAW_Y, ram16(g, layer->y));
    set_ram16(g, WRAM_DRAW_LAST_X, ram16(g, layer->last_x));
    set_ram16(g, WRAM_DRAW_LAST_Y, ram16(g, layer->last_y));
    set_ram16(g, WRAM_DRAW_LAYOUT, (uint16_t)layer->layout);
    set_ram16(g, WRAM_DRAW_BLOCK_MAP, (uint16_t)layer->block_map);
    set_ram16(g, WRAM_DRAW_BLOCKS, ram16(g, layer->blocks));
    set_ram8(g, WRAM_DRAW_BLOCKS + 2u, ram8(g, layer->blocks + 2u));
}

ROUTINE(select_front_layer) {
    select_layer(g, &FRONT);
}

ROUTINE(select_back_layer) {
    select_layer(g, &BACK);
}

static void load_pointer(Game *g, uint32_t at, uint32_t record) {
    set_obj16(g, at, rom16(g, record));
    set_obj16(g, at + 2u, rom16(g, record + 2u));
}

static uint32_t pointer(const Game *g, uint32_t at) {
    return obj16(g, at) | ((uint32_t)obj8(g, at + 2u) << 16);
}

static void keep_pointer(Game *g, uint32_t at, uint32_t value) {
    set_ram16(g, at, (uint16_t)value);
    set_ram8(g, at + 2u, (uint8_t)(value >> 16));
}

static uint8_t stage_record(const Game *g) {
    return (uint8_t)(ram8(g, WRAM_STAGE) * LAYER_RECORD);
}

static void unpack_map(Game *g, uint8_t record, uint32_t layouts, uint32_t screens, uint32_t big_blocks) {
    load_pointer(g, LAYOUT_FROM, layouts + record);
    load_pointer(g, SCREENS_FROM, screens + record);
    load_pointer(g, BIG_BLOCKS_FROM, big_blocks + record);
    unpack_layer_map(g);
}

ROUTINE(load_stage_maps) {
    clear_layer_layouts(g);
    set_obj16(g, LAYER, 0u);
    keep_pointer(g, WRAM_BLOCKS_FRONT, rom24(g, FRONT_BLOCKS + stage_record(g)));
    keep_pointer(g, WRAM_COLLISION_TABLE, rom24(g, COLLISION_TABLES + stage_record(g)));
    unpack_map(g, stage_record(g), FRONT_LAYOUTS, FRONT_SCREENS, FRONT_BIG_BLOCKS);
    stage_maps_nothing(g);
    set_obj16(g, LAYER, (uint16_t)(obj16(g, LAYER) + 2u));
    keep_pointer(g, WRAM_BLOCKS_BACK, rom24(g, BACK_BLOCKS + stage_record(g)));
    unpack_map(g, stage_record(g), BACK_LAYOUTS, BACK_SCREENS, BACK_BIG_BLOCKS);
}

static void unpack_big_block(Game *g, uint32_t to, uint16_t number) {
    uint32_t from = pointer(g, BIG_BLOCKS_FROM) + (uint16_t)(number * 8u);
    set_ram16(g, to, mem16(g, from));
    set_ram16(g, to + 2u, mem16(g, from + 2u));
    set_ram16(g, to + 0x20u, mem16(g, from + 4u));
    set_ram16(g, to + 0x22u, mem16(g, from + 6u));
}

static void unpack_screen(Game *g, uint32_t to, uint32_t from) {
    for (uint32_t row = 0u; row < 8u; row++) {
        for (uint32_t column = 0u; column < 8u; column++) {
            unpack_big_block(g, to + row * 0x40u + column * 4u, mem16(g, from + row * 0x10u + column * 2u));
        }
    }
}

static void unpack_screen_numbers(Game *g, uint32_t from, uint16_t to) {
    uint8_t width = mem8(g, from);
    uint8_t rows = mem8(g, from + 1u);
    from += 3u;
    do {
        uint8_t left = width;
        uint16_t at = to;
        do {
            set_ram8(g, WRAM_MAP_FRONT + at++, mem8(g, from++));
        } while (--left != 0u);
        to = (uint16_t)(to + LAYOUT_WIDTH);
    } while (--rows != 0u);
}

ROUTINE(unpack_layer_map) {
    uint8_t layer = obj8(g, LAYER);
    uint8_t screens;
    uint32_t to;
    uint32_t from = pointer(g, SCREENS_FROM);
    unpack_layout(g);
    unpack_screen_numbers(g, pointer(g, LAYOUT_FROM), rom16(g, UNPACK_LAYER_MAP_DATA + layer));
    screens = mem8(g, pointer(g, LAYOUT_FROM) + 2u);
    to = WRAM_BLOCK_MAP + rom16(g, UNPACK_LAYER_MAP_DATA_3 + layer);
    for (uint32_t i = 0u; i < screens; i++) {
        unpack_screen(g, to + i * 0x200u, from + i * 0x80u);
    }
}

ROUTINE(unpack_layout) {
    uint32_t from = pointer(g, LAYOUT_FROM);
    uint32_t to = WRAM_VRAM_LONG_QUEUE;
    uint8_t head;
    for (uint32_t i = 0u; i < 3u; i++) {
        set_ram8(g, to++, mem8(g, from++));
    }
    while ((head = mem8(g, from)) != END_OF_LAYOUT) {
        uint8_t value = mem8(g, from + 1u);
        uint8_t left = head & 0x7Fu;
        from += 2u;
        do {
            set_ram8(g, to++, value);
            value = (uint8_t)(value + ((head & SAME_VALUE) != 0u ? 0u : 1u));
        } while (--left != 0u);
    }
    set_obj16(g, LAYOUT_FROM, (uint16_t)WRAM_VRAM_LONG_QUEUE);
    set_obj8(g, LAYOUT_FROM + 2u, 0x7Eu);
}

ROUTINE(clear_layer_layouts) {
    for (uint32_t i = 0u; i < LAYOUT_BYTES; i += 2u) {
        set_ram16(g, WRAM_MAP_FRONT + i, 0u);
        set_ram16(g, WRAM_MAP_BACK + i, 0u);
    }
}

ROUTINE(stage_maps_nothing) {
    (void)g;
}
