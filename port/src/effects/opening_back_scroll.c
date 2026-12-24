#include "common.h"

#define SCROLL_DONE OBJ_ATTR
#define SCROLL_SPLIT OBJ_ANIM_TIMER
#define SCROLL_TIME OBJ_LAYER
#define SCROLL_TABLE 0x0972u
#define PASSED_FIRST 0x01u
#define PASSED_SECOND 0x02u

static void put_scroll(Game *g, uint16_t count, uint16_t scroll) {
    set_ram16(g, SCROLL_TABLE + g->x, count);
    set_ram16(g, SCROLL_TABLE + 1u + g->x, scroll);
    g->x = (uint16_t)(g->x + 3u);
}

ROUTINE(build_opening_scroll_lines) {
    g->x = 0u;
    uint16_t lines = (uint16_t)(obj16(g, SCROLL_SPLIT) - ram16(g, WRAM_CAMERA_Y));
    if (lines >= 0x80u) {
        set_ram16(g, SCROLL_TABLE, (uint16_t)(lines - 0x80u));
        set_ram16(g, SCROLL_TABLE + 1u, (uint16_t)(ram16(g, WRAM_CAMERA_X) >> 1));
        g->x = 3u;
        lines = 0x7Fu;
    }
    put_scroll(g, lines, (uint16_t)(ram16(g, WRAM_CAMERA_X) >> 1));
    lines = (uint16_t)(0xE0u - obj16(g, SCROLL_SPLIT) + ram16(g, WRAM_CAMERA_Y));
    if (lines >= 0x80u) {
        set_ram16(g, SCROLL_TABLE + g->x, (uint16_t)(lines - 0x80u));
        set_ram16(g, SCROLL_TABLE + 1u, (uint16_t)(ram16(g, WRAM_CAMERA_X) >> 1));
        g->x = (uint16_t)(g->x + 3u);
        lines = 0x7Fu;
    }
    put_scroll(g, lines, (uint16_t)(ram16(g, WRAM_CAMERA_X) << 1));
    set_ram16(g, SCROLL_TABLE + g->x, 0u);
    narrow_index(g);
}

static void start(Game *g) {
    add_obj8(g, OBJ_STATE, 1);
    set_obj8(g, SCROLL_DONE, ram8(g, WRAM_CHECKPOINT) == 3u ? 3u : 0u);
    set_obj16(g, SCROLL_SPLIT, ram8(g, WRAM_CHECKPOINT) == 3u ? 0x0698u : 0x0298u);
    for (uint32_t i = 0; i < 7u; i++) {
        set_ram8(g, 0x08DFu + i, table8(g, UPDATE_OPENING_BACK_SCROLL_DATA, (uint16_t)i));
    }
    g->y = 0xE6u;
}

static void mark_passed(Game *g) {
    if (!(obj8(g, SCROLL_DONE) & PASSED_FIRST) && ram16(g, WRAM_CAMERA_X) >= 0x0E80u) {
        set_obj_bits(g, SCROLL_DONE, PASSED_FIRST);
        set_ram8(g, WRAM_TILEMAP_DIRTY, (uint8_t)(ram8(g, WRAM_TILEMAP_DIRTY) | 0x10u));
    }
    if (!(obj8(g, SCROLL_DONE) & PASSED_SECOND) && ram16(g, WRAM_CAMERA_X) >= 0x0F00u) {
        set_obj_bits(g, SCROLL_DONE, PASSED_SECOND);
        set_ram8(g, WRAM_TILEMAP_DIRTY, (uint8_t)(ram8(g, WRAM_TILEMAP_DIRTY) | 0x20u));
    }
}

ROUTINE(update_opening_back_scroll) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        start(g);
    }
    build_opening_scroll_lines(g);
    if (ram16(g, WRAM_PLAYER_X) >= 0x10C0u && ram8(g, WRAM_CHECKPOINT) != 3u) {
        g->x = obj8(g, OBJ_SUB_STATE);
        if (g->x == 0u) {
            add_obj8(g, OBJ_SUB_STATE, 1);
            set_obj8(g, SCROLL_TIME, 0x3Cu);
            set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) & ~2u));
            set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x1040u);
            set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
            set_ram8(g, WRAM_HDMA_CHANNELS + 14u, 0u);
            return;
        }
        add_obj8(g, SCROLL_TIME, -1);
        if (obj8(g, SCROLL_TIME) != 0u) {
            return;
        }
        set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) | 2u));
        remove_object(g);
    }
    mark_passed(g);
}
