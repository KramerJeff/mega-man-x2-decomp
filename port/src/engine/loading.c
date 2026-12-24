#include "hardware.h"

#define TASK_SLOT_1 0x10u
#define TASK_SLOT_2 0x20u
#define TASK_SLOT_6 0x60u
#define UNPACK_FILL_TASK 0xAF22u
#define LOAD_GRAPHICS_SET_TASK 0xB058u

#define SHEET_VRAM 0x0048u
#define SHEET_VRAM_HIGH 0x0049u
#define SHEET_ATTR 0x004Au
#define TILES_LEFT 0x0058u
#define TILES_DONE 0x005Au
#define PACKED_NUMBER 0x0098u
#define SHEET_ADDRESS 0x00EEu
#define SHEET_OFFSET 0x00F0u
#define GRAPHICS_SET 0x00F2u
#define GRAPHICS_SET_LIST 0x00F3u
#define UNPACK_BUSY 0x00F5u
#define UNPACK_FROM 0x00F6u
#define UNPACK_BANK 0x00F8u
#define UNPACK_TO 0x00F9u
#define UNPACK_LEFT 0x00FBu
#define UNPACK_FLAGS 0x00FDu
#define UNPACK_FLAGS_LEFT 0x00FEu

#define SPRITE_LOAD_BANK 0x2Au
#define TABLE_BANK 0x06u
#define UNPACK_RAM 0x10000u
#define UNPACK_RAM_BANK 0x7Fu
#define UNPACK_RAM_END 0x8000u
#define BANK_START 0x8000u
#define QUEUE_ENTRY 8u
#define QUEUE_ACROSS 0x80u
#define QUEUE_FULL 0x40u
#define NO_SHEET 0x8000u
#define LIST_END 0xFFu
#define PAUSE_MARK 0xFFu
#define LAST_PIECE 0x80u
#define LAST_PIECE_WORD 0x8000u
#define TILE_PIECE 0x0400u
#define SECTION_SPRITE_RECORD 6u
#define SECTION_TILE_RECORD 9u
#define SECTION_PALETTE_RECORD 3u
#define PALETTE_LIST_END 0xFFFFu
#define PALETTE_BANK 0x050000u
#define LINE_COLOURS 16u
#define SHEET_DONE 0x02u
#define PIECE_VRAM 0x04u
#define SHEET_FROM 0x06u
#define PIECE_SIZE 0x08u
#define SET_POINTER 0x10u
#define CHANGED_OFFSET 0x0Au
#define PALETTE_OFFSET 0x02u
#define STAGE_4_CHANGED 0x1FC9u
#define STAGE_6_CHANGED 0x1FC3u
#define WEAPON_OWNED 0x40u

static void start_task(Game *g, uint8_t slot, uint16_t task) {
    uint16_t page = g->dp;
    uint16_t x = g->x;
    g->dp = 0u;
    g->x = slot;
    g->a = task;
    task_start(g);
    g->x = x;
    g->dp = page;
}

ROUTINE(start_load_section_sprites_long) {
    start_load_section_sprites(g);
}

ROUTINE(start_load_section_sprites) {
    start_task(g, TASK_SLOT_1, (uint16_t)TASK_LOAD_SECTION_SPRITES);
}

static uint16_t section_list(const Game *g, uint32_t lists, uint32_t part, uint16_t offset) {
    uint16_t stage = rom16(g, lists + ram8(g, WRAM_STAGE) * 2u);
    uint16_t section = (uint16_t)(ram8(g, WRAM_SECTION_DATA + part) * 2u + offset);
    return rom16(g, lists + (uint16_t)(stage + section));
}

static void unpack_section_sheet(Game *g, uint8_t number) {
    set_ram8(g, PACKED_NUMBER, number);
    start_unpack_graphics(g);
    do {
        yield_to_other_tasks(g);
    } while (ram8(g, UNPACK_BUSY) != 0u);
}

static void load_sheet_palette(Game *g, uint32_t record) {
    uint8_t place = rom8(g, TASK_LOAD_SECTION_SPRITES_DATA_5 + record);
    set_ram8(g, SHEET_ATTR, ram8(g, SHEET_ATTR) | (place >> 3));
    g->y = rom16(g, TASK_LOAD_SECTION_SPRITES_DATA_3 + record);
    g->x = place;
    g->db = TABLE_BANK;
    load_palette_set_at(g);
    g->db = SPRITE_LOAD_BANK;
    set_ram8(g, WRAM_SPRITE_SET_ATTR + ram8(g, PACKED_NUMBER), ram8(g, SHEET_ATTR) | 0x20u);
}

ROUTINE(task_load_section_sprites) {
    uint16_t record;
    uint8_t number;
    g->dp = 0u;
    g->db = SPRITE_LOAD_BANK;
    set_ram16(g, UNPACK_TO, 0u);
    set_ram16(g, SHEET_VRAM, 0u);
    set_ram8(g, SHEET_ATTR, 0u);
    record = section_list(g, SECTION_SPRITE_LISTS, 0u, 0u);
    while ((number = rom8(g, SECTION_SPRITE_LISTS + record)) != LIST_END) {
        unpack_section_sheet(g, number);
        set_ram8(g, SHEET_VRAM, rom8(g, TASK_LOAD_SECTION_SPRITES_DATA + record));
        set_ram8(g, SHEET_VRAM_HIGH, rom8(g, TASK_LOAD_SECTION_SPRITES_DATA_2 + record));
        upload_sprite_tiles(g);
        load_sheet_palette(g, record);
        record = (uint16_t)(record + SECTION_SPRITE_RECORD);
        yield_to_other_tasks(g);
    }
    set_ram8(g, WRAM_SPRITE_SET_ATTR + 10u, 4u);
    set_ram8(g, WRAM_TASKS + TASK_SLOT_1, 0u);
    g->db = TABLE_BANK;
    task_end(g);
}

ROUTINE(yield_to_other_tasks) {
    uint8_t bank = g->db;
    g->db = TABLE_BANK;
    task_yield(g);
    g->db = bank;
}

static void clear_table(Game *g, uint32_t table, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        set_ram8(g, table + i, 0u);
    }
}

ROUTINE(clear_tile_tables) {
    clear_table(g, WRAM_SLOT_TILE_ADDRESS, 0x400u);
}

ROUTINE(clear_sprite_set_tiles) {
    clear_table(g, WRAM_SPRITE_SET_TILE, 0x100u);
}

ROUTINE(clear_sprite_set_attrs) {
    clear_table(g, WRAM_SPRITE_SET_ATTR, 0x100u);
}

ROUTINE(clear_slot_tile_addresses) {
    clear_table(g, WRAM_SLOT_TILE_ADDRESS, 0x200u);
}

ROUTINE(upload_sprite_tiles_long) {
    upload_sprite_tiles(g);
}

static bool is_queue_full(const Game *g) {
    return ram8(g, WRAM_VRAM_QUEUE_LOAD) >= QUEUE_FULL;
}

static void queue_sheet_piece(Game *g, uint32_t entry, uint8_t tiles, uint8_t place) {
    uint16_t size = (uint16_t)(tiles * 16u);
    set_ram8(g, entry, QUEUE_ACROSS);
    add_ram8(g, WRAM_VRAM_QUEUE_LOAD, tiles >> 1);
    set_ram16(g, entry + 3u, size);
    set_ram16(g, entry + 5u, (uint16_t)(ram16(g, SHEET_ADDRESS) + ram16(g, SHEET_OFFSET)));
    add_ram16(g, SHEET_OFFSET, size);
    set_ram8(g, entry + 7u, UNPACK_RAM_BANK);
    set_ram8(g, entry + 1u, ram8(g, SHEET_VRAM));
    set_ram8(g, entry + 2u, (uint8_t)((place & 0x7Fu) + ram8(g, SHEET_VRAM_HIGH)));
}

static void upload_sheet_pieces(Game *g, uint32_t piece) {
    uint16_t at = ram8(g, WRAM_VRAM_QUEUE_SIZE);
    uint8_t place;
    set_ram16(g, SHEET_OFFSET, 0u);
    if (mem8(g, piece) == 0u) {
        return;
    }
    do {
        while (is_queue_full(g)) {
            yield_to_other_tasks(g);
            at = ram8(g, WRAM_VRAM_QUEUE_SIZE);
        }
        if (mem8(g, piece) == PAUSE_MARK) {
            do {
                yield_to_other_tasks(g);
            } while (is_queue_full(g));
            at = ram8(g, WRAM_VRAM_QUEUE_SIZE);
            piece++;
        }
        place = mem8(g, piece + 1u);
        queue_sheet_piece(g, WRAM_VRAM_QUEUE + at, mem8(g, piece), place);
        piece += 2u;
        at = (uint16_t)(at + QUEUE_ENTRY);
        set_ram8(g, WRAM_VRAM_QUEUE_SIZE, (uint8_t)at);
    } while ((place & LAST_PIECE) == 0u);
}

ROUTINE(upload_sprite_tiles) {
    uint16_t page = g->dp;
    uint8_t number = ram8(g, PACKED_NUMBER);
    uint32_t bank = (uint32_t)g->db << 16;
    uint16_t place;
    g->dp = 0u;
    set_ram16(g, SHEET_ADDRESS, ram16(g, WRAM_SLOT_TILE_ADDRESS + number * 2u));
    if (ram16(g, SHEET_VRAM) != NO_SHEET) {
        upload_sheet_pieces(g, bank | (uint16_t)(SPRITE_TILE_LISTS + mem16(g, bank | (uint16_t)(SPRITE_TILE_LISTS + number * 2u))));
    }
    place = ram16(g, SHEET_VRAM) >> 4;
    set_ram8(g, WRAM_SPRITE_SET_TILE + ram8(g, PACKED_NUMBER), (uint8_t)place);
    set_ram8(g, SHEET_ATTR, high_byte(place));
    g->dp = page;
}

ROUTINE(start_unpack_fill_long) {
    start_unpack_fill(g);
}

ROUTINE(start_unpack_fill) {
    start_task(g, TASK_SLOT_6, UNPACK_FILL_TASK);
    set_ram8(g, UNPACK_BUSY, 1u);
}

static uint8_t next_packed_byte(Game *g, uint16_t *from) {
    uint8_t value = mem8(g, ((uint32_t)ram8(g, UNPACK_BANK) << 16) | *from);
    (*from)++;
    if (*from == 0u) {
        *from = BANK_START;
        add_ram8(g, UNPACK_BANK, 1);
    }
    return value;
}

static void write_unpacked(Game *g, uint16_t *to, uint8_t value) {
    set_ram8(g, UNPACK_RAM + *to, value);
    (*to)++;
}

static void finish_unpacking(Game *g, uint16_t to, uint32_t limit) {
    while (to >= limit) {
        wait_a_little(g);
    }
    set_ram16(g, UNPACK_TO, to);
    set_ram8(g, UNPACK_BUSY, 0u);
    task_end(g);
}

ROUTINE(task_unpack_fill) {
    uint8_t number = ram8(g, PACKED_NUMBER);
    uint32_t record = number * 5u;
    uint16_t from = rom16(g, PACKED_GRAPHICS + 2u + record);
    uint16_t to = ram16(g, UNPACK_TO);
    g->dp = 0u;
    set_ram16(g, WRAM_SLOT_TILE_ADDRESS + number * 2u, to);
    set_ram16(g, UNPACK_LEFT, (uint16_t)(rom16(g, PACKED_GRAPHICS + record) + 7u) >> 3);
    set_ram16(g, UNPACK_FROM, 0u);
    set_ram8(g, UNPACK_BANK, rom8(g, PACKED_GRAPHICS_FILL + record));
    do {
        uint8_t flags = next_packed_byte(g, &from);
        uint8_t fill = next_packed_byte(g, &from);
        for (uint32_t i = 0u; i < 8u; i++) {
            write_unpacked(g, &to, (flags << i & 0x80u) != 0u ? next_packed_byte(g, &from) : fill);
        }
        if ((ram8(g, UNPACK_LEFT) & 0x1Fu) == 0u) {
            task_yield_if_late(g);
        }
        add_ram16(g, UNPACK_LEFT, -1);
    } while (ram16(g, UNPACK_LEFT) != 0u);
    finish_unpacking(g, to, UNPACK_RAM_END);
}

ROUTINE(load_graphics_set_long) {
    load_graphics_set(g);
}

static uint16_t unpack_set_sheet(Game *g, uint8_t number) {
    set_obj8(g, PACKED_NUMBER, number);
    start_unpack_graphics(g);
    do {
        task_yield(g);
    } while (obj16(g, UNPACK_BUSY) != 0u);
    return ram16(g, WRAM_SLOT_TILE_ADDRESS + obj8(g, PACKED_NUMBER) * 2u);
}

static void queue_set_piece(Game *g, uint8_t at, uint16_t size, uint16_t vram, uint16_t from) {
    uint32_t entry = WRAM_VRAM_QUEUE + at;
    set_ram16(g, entry + 3u, size);
    set_ram16(g, entry + 1u, vram & 0x7FFFu);
    set_ram16(g, entry + 5u, from);
    set_ram8(g, entry + 7u, UNPACK_RAM_BANK);
    set_ram8(g, entry, QUEUE_ACROSS);
}

static uint8_t queue_sheet_pieces(Game *g, uint32_t list, uint8_t place, uint8_t *at, bool is_task) {
    uint16_t done = 0u;
    uint16_t vram;
    do {
        uint16_t size = mem16(g, list + place);
        vram = mem16(g, list + (uint8_t)(place + 2u));
        place = (uint8_t)(place + 4u);
        set_obj16(g, PIECE_SIZE, size);
        set_obj16(g, PIECE_VRAM, vram);
        queue_set_piece(g, *at, size, vram, (uint16_t)(obj16(g, SHEET_FROM) + done));
        set_obj16(g, SHEET_DONE, (uint16_t)(done + size));
        done = is_task ? (uint16_t)(done + size) : 0u;
        *at = (uint8_t)(*at + QUEUE_ENTRY);
    } while ((vram & LAST_PIECE_WORD) == 0u);
    return place;
}

static uint32_t sheet_list(Game *g, bool is_task) {
    return 0x060000u | obj16(g, is_task ? GRAPHICS_SET_LIST : SET_POINTER);
}

static uint8_t load_sheets(Game *g, bool is_task) {
    uint8_t at = obj8(g, WRAM_VRAM_QUEUE_SIZE);
    uint8_t place = 0u;
    uint8_t number;
    while ((number = mem8(g, sheet_list(g, is_task) + place++)) != LIST_END) {
        uint16_t from = unpack_set_sheet(g, number);
        set_obj16(g, SHEET_FROM, from);
        if (!is_task) {
            set_obj16(g, UNPACK_TO, from);
        }
        place = queue_sheet_pieces(g, sheet_list(g, is_task), place, &at, is_task);
    }
    set_obj8(g, WRAM_VRAM_QUEUE_SIZE, at);
    return place;
}

ROUTINE(load_graphics_set) {
    set_obj16(g, UNPACK_TO, 0u);
    set_obj16(g, SET_POINTER, rom16(g, GRAPHICS_SETS + (uint8_t)g->y));
    g->y = load_sheets(g, false);
    g->a = LIST_END;
}

ROUTINE(start_load_graphics_set_long) {
    start_load_graphics_set(g);
}

ROUTINE(start_load_graphics_set) {
    start_task(g, TASK_SLOT_1, LOAD_GRAPHICS_SET_TASK);
}

ROUTINE(task_load_graphics_set) {
    set_obj16(g, UNPACK_TO, 0u);
    set_obj16(g, GRAPHICS_SET_LIST, rom16(g, GRAPHICS_SETS + obj8(g, GRAPHICS_SET)));
    load_sheets(g, true);
    task_end(g);
}

ROUTINE(start_load_section_tiles_long) {
    start_load_section_tiles(g);
}

ROUTINE(start_load_section_tiles) {
    start_task(g, TASK_SLOT_2, (uint16_t)TASK_LOAD_SECTION_TILES);
}

static void queue_section_tiles(Game *g, uint32_t record) {
    uint16_t at = ram16(g, WRAM_VRAM_QUEUE_SIZE);
    uint32_t entry = WRAM_VRAM_QUEUE + at;
    uint16_t left = ram16(g, TILES_LEFT);
    uint16_t done = ram16(g, TILES_DONE);
    set_ram8(g, entry, QUEUE_ACROSS);
    set_ram16(g, entry + 3u, left < TILE_PIECE ? left : TILE_PIECE);
    set_ram16(g, TILES_LEFT, (uint16_t)(left - TILE_PIECE));
    set_ram16(g, entry + 1u, (uint16_t)((done >> 1) + rom16(g, TASK_LOAD_SECTION_TILES_DATA + record)));
    set_ram16(g, entry + 5u, (uint16_t)(rom16(g, TASK_LOAD_SECTION_TILES_DATA_2 + record) + done));
    set_ram16(g, TILES_DONE, (uint16_t)(done + TILE_PIECE));
    set_ram8(g, entry + 7u, rom8(g, TASK_LOAD_SECTION_TILES_VRAM_QUEUE + record));
    set_ram8(g, WRAM_VRAM_QUEUE_SIZE, (uint8_t)(at + QUEUE_ENTRY));
}

ROUTINE(task_load_section_tiles) {
    uint16_t record;
    uint16_t size;
    g->dp = 0u;
    record = section_list(g, SECTION_TILE_LISTS, 1u, 0u);
    while ((size = rom16(g, SECTION_TILE_LISTS + record)) != 0u) {
        set_ram16(g, TILES_LEFT, size);
        set_ram16(g, TILES_DONE, 0u);
        do {
            while (is_queue_full(g)) {
                task_yield(g);
            }
            queue_section_tiles(g, record);
            task_yield(g);
        } while ((int16_t)ram16(g, TILES_LEFT) > 0);
        g->y = rom16(g, TASK_LOAD_SECTION_TILES_DATA_3 + record);
        load_palette_set(g);
        record = (uint16_t)(record + SECTION_TILE_RECORD);
    }
    task_end(g);
}

ROUTINE(load_section_palettes_long) {
    uint16_t page = g->dp;
    g->dp = 0u;
    load_section_palettes(g);
    g->dp = page;
}

static void load_palette_list(Game *g, uint16_t offset) {
    uint16_t record = section_list(g, SECTION_PALETTE_LISTS, 2u, offset);
    uint16_t from;
    while ((from = rom16(g, SECTION_PALETTE_LISTS + record)) != PALETTE_LIST_END) {
        uint32_t to = WRAM_PALETTE + rom8(g, SECTION_PALETTES + record) * 2u;
        for (uint32_t i = 0u; i < LINE_COLOURS; i++) {
            set_ram16(g, to + i * 2u, mem16(g, (PALETTE_BANK | from) + i * 2u));
        }
        record = (uint16_t)(record + SECTION_PALETTE_RECORD);
    }
    add_ram16(g, WRAM_PALETTE_DIRTY, 1);
}

ROUTINE(load_section_palettes) {
    load_palette_list(g, 0u);
}

ROUTINE(load_section_palettes_changed) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    bool is_changed = (stage == 4u && (ram8(g, STAGE_4_CHANGED) & WEAPON_OWNED) != 0u) || (stage == 6u && (ram8(g, STAGE_6_CHANGED) & WEAPON_OWNED) != 0u);
    load_palette_list(g, is_changed ? CHANGED_OFFSET : obj16(g, PALETTE_OFFSET));
}

ROUTINE(start_unpack_graphics_long) {
    start_unpack_graphics(g);
}

ROUTINE(start_unpack_graphics) {
    start_task(g, TASK_SLOT_6, (uint16_t)TASK_UNPACK_GRAPHICS);
    set_ram8(g, UNPACK_BUSY, 1u);
}

static void copy_unpacked(Game *g, uint16_t *from, uint16_t *to) {
    uint8_t head = next_packed_byte(g, from);
    uint8_t length = head >> 2;
    uint16_t distance = (uint16_t)((head & 3u) << 8);
    uint8_t left = length;
    uint16_t source;
    distance |= next_packed_byte(g, from);
    source = (uint16_t)(*to - distance);
    do {
        write_unpacked(g, to, ram8(g, UNPACK_RAM + source));
        source++;
    } while (--left != 0u);
    add_ram16(g, UNPACK_LEFT, -(int)length);
}

static void unpack_graphics(Game *g, uint16_t from, uint16_t *to) {
    g->db = TABLE_BANK;
    for (;;) {
        task_yield_if_late(g);
        set_ram8(g, UNPACK_FLAGS_LEFT, 8u);
        set_ram8(g, UNPACK_FLAGS, next_packed_byte(g, &from));
        do {
            bool is_copy = (ram8(g, UNPACK_FLAGS) & 0x80u) != 0u;
            set_ram8(g, UNPACK_FLAGS, (uint8_t)(ram8(g, UNPACK_FLAGS) << 1));
            if (is_copy) {
                copy_unpacked(g, &from, to);
            } else {
                write_unpacked(g, to, next_packed_byte(g, &from));
                add_ram16(g, UNPACK_LEFT, -1);
            }
            if (ram16(g, UNPACK_LEFT) == 0u) {
                return;
            }
            if (is_copy) {
                task_yield_if_late(g);
            }
            add_ram8(g, UNPACK_FLAGS_LEFT, -1);
        } while (ram8(g, UNPACK_FLAGS_LEFT) != 0u);
    }
}

ROUTINE(task_unpack_graphics) {
    uint8_t number = ram8(g, PACKED_NUMBER);
    uint16_t record = (uint16_t)(number * 4u + ram16(g, PACKED_NUMBER));
    uint8_t bank = g->db;
    uint16_t to = ram16(g, UNPACK_TO);
    g->dp = 0u;
    set_ram16(g, WRAM_SLOT_TILE_ADDRESS + number * 2u, to);
    set_ram8(g, UNPACK_BANK, rom8(g, PACKED_GRAPHICS + 2u + record));
    set_ram16(g, UNPACK_FROM, 0u);
    set_ram16(g, UNPACK_LEFT, rom16(g, TASK_UNPACK_GRAPHICS_DATA + record));
    unpack_graphics(g, rom16(g, PACKED_GRAPHICS + record), &to);
    g->db = bank;
    finish_unpacking(g, to, UNPACK_RAM_END + 1u);
}
