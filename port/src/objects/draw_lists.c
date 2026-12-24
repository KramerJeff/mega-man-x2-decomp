#include "helpers.h"

#define CX4 0x060000u
#define CX4_RAM 0x6000u
#define CX4_OBJECT_COUNT (CX4 | 0x6620u)
#define CX4_CAMERA_X (CX4 | 0x6621u)
#define CX4_CAMERA_Y (CX4 | 0x6623u)
#define CX4_BAR_X_HIGH (CX4 | 0x6625u)
#define CX4_BAR_X (CX4 | 0x6626u)
#define CX4_BAR_OFFSET (CX4 | 0x6627u)
#define CX4_BAR_SPRITES (CX4 | 0x6629u)
#define CX4_OBJECTS 0x6220u
#define CX4_COPY_SIZE 0x220u
#define CX4_COPY_TARGET 0x1C040u
#define CX4_COPY_WANTED 0x1F6Au
#define LAST_BAR_X 0xE2u
#define BAR_X_HIGH 0xE7u
#define DRAW_INDEX 0x0Eu
#define SPECIAL_OBJECT 0x0AE8u
#define SPECIAL_SIZE 0x20u
#define FRAME_INDEX 0x14u
#define FRAME_POINTER 0x18u
#define FRAME_TABLE 0x1Cu

static void add_list(Game *g, uint32_t number, uint32_t list) {
    set_obj8(g, DRAW_INDEX, 0u);
    while (obj8(g, DRAW_INDEX) < obj8(g, WRAM_DRAW_COUNTS + number)) {
        g->x = ram16(g, list + (uint8_t)(obj8(g, DRAW_INDEX) * 2u));
        cx4_add_object(g);
        add_obj8(g, DRAW_INDEX, 1);
    }
}

ROUTINE(draw_front_lists) {
    add_list(g, 0u, WRAM_DRAW_LIST_0);
    add_list(g, 1u, WRAM_DRAW_LIST_1);
    add_list(g, 2u, WRAM_DRAW_LIST_2);
}

ROUTINE(draw_back_lists) {
    add_list(g, 3u, WRAM_DRAW_LIST_3);
    add_list(g, 4u, WRAM_DRAW_LIST_4);
    add_list(g, 5u, WRAM_DRAW_LIST_5);
}

static void add_if_shown(Game *g, uint16_t slot) {
    if (ram8(g, slot) != 0u && ram8(g, (uint16_t)(slot + OBJ_VISIBLE)) != 0u) {
        g->x = slot;
        cx4_add_object(g);
    }
}

ROUTINE(draw_special_objects) {
    add_if_shown(g, SPECIAL_OBJECT + SPECIAL_SIZE);
    add_if_shown(g, SPECIAL_OBJECT + 2u * SPECIAL_SIZE);
    add_if_shown(g, SPECIAL_OBJECT);
}

static uint8_t slot_byte(Game *g, uint16_t slot, uint32_t field) {
    return mem8(g, (uint16_t)(g->dp + slot + field));
}

static uint16_t slot_word(Game *g, uint16_t slot, uint32_t field) {
    return mem16(g, (uint16_t)(g->dp + slot + field));
}

ROUTINE(cx4_add_object) {
    uint16_t slot = g->x;
    uint16_t entry = (uint16_t)(reg_read8(g, CX4_OBJECT_COUNT) * 16u);
    reg_write8(g, CX4_OBJECT_COUNT, (uint8_t)(reg_read8(g, CX4_OBJECT_COUNT) + 1u));
    uint32_t record = CX4 | (uint16_t)(CX4_OBJECTS + entry);
    reg_write8(g, record + 6u, slot_byte(g, slot, OBJ_ATTR) & 0xC0u);
    reg_write8(g, record + 4u, slot_byte(g, slot, OBJ_ATTR) & 0x3Fu);
    reg_write8(g, record + 5u, slot_byte(g, slot, OBJ_TILE_BASE));
    reg_write16(g, record, slot_word(g, slot, OBJ_X));
    reg_write16(g, record + 2u, slot_word(g, slot, OBJ_Y));
    set_obj16(g, FRAME_INDEX, slot_byte(g, slot, OBJ_SPRITE_SET));
    uint32_t set = obj8(g, FRAME_INDEX) * 3u;
    set_obj16(g, FRAME_TABLE, rom16(g, SPRITE_FRAMES + set));
    set_obj16(g, FRAME_TABLE + 2u, rom16(g, SPRITE_FRAMES + set + 2u));
    set_obj16(g, FRAME_INDEX, slot_byte(g, slot, OBJ_FRAME) & 0x7Fu);
    uint32_t table = ram24(g, (uint16_t)(g->dp + FRAME_TABLE));
    uint32_t frame = obj16(g, FRAME_INDEX) * 3u;
    set_obj16(g, FRAME_POINTER, mem16(g, table + frame));
    set_obj16(g, FRAME_POINTER + 1u, mem16(g, table + frame + 1u));
    reg_write8(g, record + 7u, obj8(g, FRAME_POINTER));
    reg_write8(g, record + 8u, obj8(g, FRAME_POINTER + 1u));
    reg_write8(g, record + 8u, obj8(g, FRAME_POINTER + 1u));
    reg_write8(g, record + 9u, obj8(g, FRAME_POINTER + 2u));
}

ROUTINE(draw_player) {
    g->x = WRAM_PLAYER_ACTIVE;
    if (slot_byte(g, g->x, OBJ_VISIBLE) != 0u) {
        cx4_add_object(g);
    }
}

static void run_cx4(Game *g, uint8_t command) {
    set_a8(g, command);
    g->x = 1u;
    g->y = 0u;
    cx4_load_and_run(g);
}

static void draw_all(Game *g) {
    update_health_bar(g);
    update_weapon_bar(g);
    update_boss_bar(g);
    reg_write16(g, CX4_CAMERA_X, ram16(g, WRAM_CAMERA_X));
    reg_write16(g, CX4_CAMERA_Y, ram16(g, WRAM_CAMERA_Y));
    reg_write8(g, CX4_BAR_X, obj8(g, WRAM_BAR_X));
    reg_write8(g, CX4_BAR_X_HIGH, obj8(g, BAR_X_HIGH));
    reg_write16(g, CX4_BAR_OFFSET, (uint16_t)(obj16(g, WRAM_BAR_X) * 4u));
    reg_write8(g, CX4_BAR_SPRITES, obj8(g, WRAM_BAR_SPRITE_COUNT));
    reg_write8(g, CX4_OBJECT_COUNT, 0u);
    draw_front_lists(g);
    draw_special_objects(g);
    draw_player(g);
    draw_back_lists(g);
    run_cx4(g, 0u);
    cx4_draw_big_sprites(g);
    if (ram8(g, CX4_COPY_WANTED) != 0u) {
        for (uint32_t i = 0; i < CX4_COPY_SIZE; i++) {
            set_ram8(g, CX4_COPY_TARGET + i, reg_read8(g, CX4_RAM + i));
        }
        g->y = (uint16_t)(CX4_COPY_TARGET + CX4_COPY_SIZE) & 0xFFu;
    }
    if (ram8(g, WRAM_POOL_SURFACE_DRAW) != 0u) {
        set_ram8(g, WRAM_POOL_SURFACE_DRAW, 0u);
        reg_write8(g, CX4 | 0x7F80u, ram8(g, WRAM_POOL_SURFACE_SHAPE));
        reg_write8(g, CX4 | 0x7F81u, 0u);
        reg_write8(g, CX4 | 0x7F82u, 0u);
        reg_write8(g, CX4 | 0x7F83u, ram8(g, WRAM_POOL_SURFACE_SHAPE + 1u));
        reg_write8(g, CX4 | 0x7F84u, 0u);
        reg_write8(g, CX4 | 0x7F85u, 0u);
        run_cx4(g, 0x0Cu);
        g->y = 0xA0u;
        queue_uploads_long(g);
    }
    g->a = obj16(g, WRAM_BAR_X);
    set_obj16(g, LAST_BAR_X, g->a);
    set_obj16(g, WRAM_BAR_X, 0u);
    set_obj16(g, BAR_X_HIGH, 0u);
    set_obj16(g, WRAM_DRAW_COUNTS + 1u, 0u);
    set_obj16(g, WRAM_DRAW_COUNTS + 3u, 0u);
    set_obj16(g, WRAM_DRAW_COUNTS + 4u, 0u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(draw_sprites) {
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    draw_all(g);
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(draw_sprites_long) {
    draw_sprites(g);
}

ROUTINE(cx4_dma_test) {
    static const uint16_t setup[][2] = {
        {0x4200u, 0x01u}, {0x7F4Du, 0x00u}, {0x7F4Eu, 0x00u}, {0x7F40u, 0x00u}, {0x7F41u, 0xFDu}, {0x7F42u, 0x06u},
        {0x7F43u, 0x00u}, {0x7F44u, 0x02u}, {0x7F45u, 0x00u}, {0x7F46u, 0x60u}, {0x7F48u, 0x00u}, {0x4300u, 0x01u},
        {0x4301u, 0xE0u}, {0x4302u, 0x00u}, {0x4303u, 0xFDu}, {0x4304u, 0x06u}, {0x4305u, 0x00u}, {0x4306u, 0x02u},
        {0x420Bu, 0x01u},
    };
    for (uint32_t i = 0; i < sizeof setup / sizeof setup[0]; i++) {
        reg_write8(g, setup[i][0], (uint8_t)setup[i][1]);
    }
    set_a8(g, 0u);
    cx4_run_last_page(g);
    set_a8(g, 0x81u);
    reg_write8(g, 0x4200u, 0x81u);
}
