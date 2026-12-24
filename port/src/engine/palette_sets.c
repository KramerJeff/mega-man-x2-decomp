#include "hardware.h"

#define PALETTE_BANK 0x050000u
#define PALETTE_ZONE 0x33u
#define BOSS_INTRO_CORNER 0x69u
#define SMOKE 0x10u
#define SMOKE_KIND 0x37u
#define CORNER_LEFT 0x35u
#define CORNER_SLOTS 0x36u
#define SMOKE_SLOT 0x1Cu
#define GREY_LEVEL 0x34u
#define SPRITE_PALETTE (WRAM_PALETTE + 0x80u)
#define SPRITE_PALETTE_BYTES 0x80u
#define FLASH_SOUND 0x2Bu

static void load_set(Game *g, uint16_t place) {
    uint32_t record = 0x060000u | rom16(g, PALETTE_SETS + g->y);
    uint8_t colours;
    while ((colours = mem8(g, record)) != 0u) {
        uint32_t from = PALETTE_BANK | mem16(g, record + 1u);
        uint16_t to = (uint16_t)(mem8(g, record + 3u) * 2u + place);
        for (uint32_t i = 0u; i < colours; i++) {
            set_ram16(g, WRAM_PALETTE + to + i * 2u, mem16(g, from + i * 2u));
        }
        record = 0x060000u | (uint16_t)(record + 4u);
    }
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    g->y = 0u;
}

ROUTINE(load_palette_set_at) {
    load_set(g, (uint8_t)(g->x * 2u));
}

ROUTINE(load_palette_set) {
    load_set(g, 0u);
}

static void clear_object_head(Game *g, uint16_t slot) {
    set_ram16(g, slot + OBJ_ACTIVE, 0u);
    set_ram16(g, slot + OBJ_SUB_STATE, 0u);
}

ROUTINE(spawn_palette_zone) {
    uint8_t zone = (uint8_t)g->a;
    find_effect_slot(g);
    add_ram8(g, g->x + OBJ_ACTIVE, 1);
    set_ram8(g, g->x + OBJ_TYPE, PALETTE_ZONE);
    set_ram8(g, g->x + OBJ_PARAM, zone);
    set_ram8(g, g->x + OBJ_STATE, 0u);
    set_ram16(g, g->x + OBJ_SUB_STATE, 0u);
    set_ram16(g, g->x + OBJ_X, 0u);
    set_ram16(g, g->x + OBJ_Y, 0u);
}

ROUTINE(spawn_boss_intro_corners) {
    for (uint32_t left = 4u; left > 0u; left--) {
        uint8_t corner = (uint8_t)(left - 1u);
        set_obj8(g, CORNER_LEFT, corner);
        find_enemy_slot(g);
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, BOSS_INTRO_CORNER);
        set_ram8(g, g->x + OBJ_PARAM, corner);
        set_ram8(g, g->x + OBJ_STATE, 0u);
        set_ram8(g, g->x + OBJ_SUB_STATE, 0u);
        set_ram8(g, g->x + OBJ_STEP, 0u);
        set_obj16(g, CORNER_SLOTS + corner * 2u, g->x);
    }
    set_obj8(g, CORNER_LEFT, 0xFFu);
}

ROUTINE(spawn_boss_intro_smoke) {
    find_effect_slot(g);
    add_ram8(g, g->x + OBJ_ACTIVE, 1);
    set_ram8(g, g->x + OBJ_TYPE, SMOKE);
    set_ram8(g, g->x + OBJ_PARAM, SMOKE_KIND);
    set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    set_ram8(g, g->x + OBJ_STATE, 0u);
    set_ram8(g, g->x + OBJ_SUB_STATE, 4u);
    set_ram8(g, g->x + OBJ_STEP, 0u);
    set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_obj16(g, SMOKE_SLOT, g->x);
}

ROUTINE(remove_boss_intro_smoke) {
    clear_object_head(g, obj16(g, SMOKE_SLOT));
}

ROUTINE(clear_sprite_palettes) {
    for (uint32_t i = 0u; i < SPRITE_PALETTE_BYTES; i++) {
        set_ram8(g, SPRITE_PALETTE + i, 0u);
    }
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    g->x = 0xFFu;
}

ROUTINE(load_boss_intro_sprite_palettes) {
    for (uint32_t i = 0u; i < SPRITE_PALETTE_BYTES; i++) {
        set_ram8(g, SPRITE_PALETTE + i, rom8(g, LOAD_BOSS_INTRO_SPRITE_PALETTES_DATA + i));
    }
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
}

ROUTINE(set_fixed_colour_grey) {
    uint8_t level = obj8(g, GREY_LEVEL);
    set_ram8(g, WRAM_FIXED_RED, level);
    set_ram8(g, WRAM_FIXED_GREEN, level);
    set_ram8(g, WRAM_FIXED_BLUE, level);
}

ROUTINE(clear_boss_intro_corners) {
    for (uint32_t left = 4u; left > 0u; left--) {
        clear_object_head(g, obj16(g, CORNER_SLOTS + (left - 1u) * 2u));
    }
}

ROUTINE(play_boss_intro_flash_sound) {
    set_obj16(g, OBJ_X, (g->a & 0xFFu) != 0u ? 0xFFu : 0u);
    set_ram16(g, WRAM_PLAYER_X, 0x80u);
    play_sound_here(g, FLASH_SOUND);
}
