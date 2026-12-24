#include "helpers.h"

#define SPAWN_BANK 0x290000u
#define SPAWN_ENTRY 5u
#define SPAWN_KEPT_OFF 0x87u
#define LAST_RECORD 0x80u
#define TILE_STEP 0x20u
#define TILE_MASK 0xFFE0u

#define COLUMN 0x00u
#define ROW_TOP 0x02u
#define ROW_HEIGHT 0x04u
#define COLUMNS_LEFT 0x06u
#define LIST_END 0x10u
#define LISTED 0x14u
#define ENTRY 0x18u
#define SCRIPT_AT 0x10u
#define COLUMN_AT 0x14u
#define FLAG_AT 0x18u

static uint8_t spawn8(Game *g, uint16_t at, uint32_t offset) {
    return mem8(g, SPAWN_BANK + at + offset);
}

ROUTINE(clear_spawn_flags) {
    for (uint32_t i = 0; i < 0x400u; i += 2u) {
        set_ram16(g, WRAM_SPAWN_FLAGS + i, 0u);
    }
    g->x = 0xFEu;
}

ROUTINE(build_spawn_columns) {
    uint16_t at = rom16(g, SPAWN_LISTS + (uint8_t)(ram8(g, WRAM_STAGE) * 2u));
    uint16_t columns = WRAM_SPAWN_COLUMNS;
    uint16_t flags = WRAM_SPAWN_FLAGS;
    uint16_t column = 0xFFFFu;
    for (;;) {
        uint16_t wanted = spawn8(g, at, 0u);
        at = (uint16_t)(at + 1u);
        set_ram16(g, 2u, wanted);
        if (wanted == column) {
            break;
        }
        do {
            set_ram16(g, columns, flags);
            columns = (uint16_t)(columns + 2u);
            column++;
        } while (column != wanted);
        uint8_t last;
        do {
            uint16_t entry = at;
            uint16_t row = mem16(g, SPAWN_BANK + (uint16_t)(at + 1u));
            set_ram16(g, 4u, spawn8(g, at, 0u));
            set_ram16(g, 6u, row);
            at = (uint16_t)(at + 3u);
            if (ram8(g, flags) != SPAWN_KEPT_OFF) {
                set_ram16(g, flags, 0u);
            }
            set_ram16(g, (uint16_t)(flags + 1u), row);
            set_ram16(g, (uint16_t)(flags + 3u), entry);
            flags = (uint16_t)(flags + SPAWN_ENTRY);
            at = (uint16_t)(at + 3u);
            last = spawn8(g, at, 0u);
            at = (uint16_t)(at + 1u);
        } while (!(last & LAST_RECORD));
    }
    do {
        set_ram16(g, columns, flags);
        columns = (uint16_t)(columns + 2u);
        column++;
    } while (column != 0x100u);
    set_ram16(g, COLUMN, column);
    set_ram16(g, SCRIPT_AT, at);
    set_ram16(g, COLUMN_AT, columns);
    set_ram16(g, FLAG_AT, flags);
}

static void try_spawn(Game *g, uint16_t listed) {
    uint16_t data = ram16(g, (uint16_t)(listed + 3u));
    set_ram16(g, ENTRY, data);
    g->y = 3u;
    g->x = (uint16_t)((spawn8(g, data, 0u) & 0x0Fu) * 2u);
    find_slot_by_kind(g);
    if (!g->z) {
        return;
    }
    uint16_t slot = g->x;
    set_ram8(g, listed, 1u);
    set_ram8(g, (uint16_t)(slot + OBJ_Y), spawn8(g, data, 1u));
    set_ram8(g, (uint16_t)(slot + OBJ_Y + 1u), spawn8(g, data, 2u));
    set_ram8(g, (uint16_t)(slot + OBJ_TYPE), spawn8(g, data, 3u));
    set_ram8(g, (uint16_t)(slot + OBJ_PARAM), spawn8(g, data, 4u));
    set_ram8(g, (uint16_t)(slot + OBJ_X), spawn8(g, data, 5u));
    set_ram8(g, (uint16_t)(slot + OBJ_X + 1u), spawn8(g, data, 6u) & 0x1Fu);
    add_ram8(g, (uint16_t)(slot + OBJ_ACTIVE), 1);
    set_ram16(g, (uint16_t)(slot + OBJ_SPAWN_FLAG), listed);
    g->y = 6u;
}

static bool in_rows(Game *g, uint16_t listed) {
    return (uint16_t)(ram16(g, (uint16_t)(listed + 1u)) - ram16(g, ROW_TOP)) < ram16(g, ROW_HEIGHT);
}

ROUTINE(spawn_column) {
    uint16_t x = ram16(g, COLUMN) & TILE_MASK;
    if (x & 0xE000u) {
        return;
    }
    uint16_t pointer = (uint16_t)((x >> 4) + WRAM_SPAWN_COLUMNS);
    uint16_t listed = ram16(g, pointer);
    uint16_t end = ram16(g, (uint16_t)(pointer + 2u));
    set_ram16(g, LISTED, listed);
    set_ram16(g, LIST_END, end);
    g->y = 1u;
    for (;;) {
        if (listed == end) {
            return;
        }
        if (in_rows(g, listed)) {
            break;
        }
        listed = (uint16_t)(listed + SPAWN_ENTRY);
        set_ram16(g, LISTED, listed);
    }
    do {
        if (ram8(g, listed) == 0u) {
            try_spawn(g, listed);
        }
        listed = (uint16_t)(listed + SPAWN_ENTRY);
        set_ram16(g, LISTED, listed);
        if (listed == end) {
            return;
        }
        g->y = 1u;
    } while (in_rows(g, listed));
}

static bool new_tile_column(Game *g, uint16_t last) {
    set_ram16(g, COLUMN, last & TILE_MASK);
    return (ram16(g, WRAM_CAMERA_X) & TILE_MASK) != ram16(g, COLUMN);
}

static void spawn_side(Game *g) {
    set_ram16(g, ROW_TOP, (uint16_t)(ram16(g, WRAM_CAMERA_Y) - TILE_STEP));
    set_ram16(g, ROW_HEIGHT, 0x120u);
    spawn_column(g);
}

ROUTINE(spawn_on_scroll) {
    uint16_t last_x = ram16(g, WRAM_CAMERA_LAST_X);
    bool right = ((uint16_t)(last_x - ram16(g, WRAM_CAMERA_X)) & 0x8000u) != 0u;
    if (new_tile_column(g, last_x)) {
        set_ram16(g, COLUMN, (uint16_t)(ram16(g, WRAM_CAMERA_X) + (right ? 0x100u : 0u)));
        spawn_side(g);
    }
    uint16_t y = ram16(g, WRAM_CAMERA_Y);
    uint16_t last_y = ram16(g, WRAM_CAMERA_LAST_Y);
    if (y != last_y) {
        bool down = ((uint16_t)(y - last_y) & 0x8000u) == 0u;
        set_ram16(g, ROW_TOP, (uint16_t)(y + (down ? 0xF0u : 0u - TILE_STEP)));
        set_ram16(g, ROW_HEIGHT, TILE_STEP);
        set_ram16(g, COLUMN, (uint16_t)(ram16(g, WRAM_CAMERA_X) - TILE_STEP));
        set_ram16(g, COLUMNS_LEFT, 10u);
        do {
            spawn_column(g);
            add_ram16(g, COLUMN, TILE_STEP);
            add_ram16(g, COLUMNS_LEFT, -1);
        } while (ram16(g, COLUMNS_LEFT) != 0u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(check_on_screen) {
    bool on = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X) + 0x20u) < 0x140u &&
              (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y)) < 0xF2u;
    set_a8(g, on ? 1u : 0u);
}
