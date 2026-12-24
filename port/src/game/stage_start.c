#include "common.h"

#define CAMERA_DATA_WORD 0x1EA2u
#define CAMERA_DATA_WORD_2 0x1EA4u

static void copy_word(Game *g, uint32_t table, uint32_t first, uint32_t second, uint32_t third) {
    g->a = rom16(g, table + g->x);
    set_ram16(g, first, g->a);
    set_ram16(g, second, g->a);
    set_ram16(g, third, g->a);
}

ROUTINE(start_camera) {
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
    find_checkpoint(g);
    copy_word(g, START_CAMERA_CAMERA_X, WRAM_CAMERA_X, WRAM_CAMERA_LAST_X, WRAM_BG1_X);
    copy_word(g, START_CAMERA_CAMERA_Y, WRAM_CAMERA_Y, WRAM_CAMERA_LAST_Y, WRAM_BG1_Y);
    set_ram16(g, WRAM_CAMERA_MIN_Y, g->a);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, g->a);
    copy_word(g, START_CAMERA_BACK_LAYER_X, WRAM_BACK_LAYER_X, WRAM_BACK_LAYER_LAST_X, WRAM_BG2_X);
    copy_word(g, START_CAMERA_BACK_LAYER_Y, WRAM_BACK_LAYER_Y, WRAM_BACK_LAYER_LAST_Y, WRAM_BG2_Y);
    copy_word(g, START_CAMERA_CAMERA_MIN_X, WRAM_CAMERA_MIN_X, WRAM_CAMERA_TARGET_MIN_X, WRAM_CAMERA_MIN_X);
    copy_word(g, START_CAMERA_CAMERA_MAX_X, WRAM_CAMERA_MAX_X, WRAM_CAMERA_TARGET_MAX_X, WRAM_CAMERA_MAX_X);
    copy_word(g, START_CAMERA_CAMERA_MAX_Y, WRAM_CAMERA_MAX_Y, WRAM_CAMERA_TARGET_MAX_Y, WRAM_CAMERA_MAX_Y);
    set_ram16(g, CAMERA_DATA_WORD, rom16(g, START_CAMERA_DATA + g->x));
    set_ram16(g, CAMERA_DATA_WORD_2, rom16(g, START_CAMERA_DATA_2 + g->x));
    g->a = rom16(g, START_CAMERA_DATA_3 + g->x) & 0xFFu;
    g->y = g->a;
    write_ram_list_long(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(place_player_at_checkpoint) {
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    find_checkpoint(g);
    set_obj8(g, PLAYER_TERRAIN_OFF, rom8(g, PLACE_PLAYER_AT_CHECKPOINT_TERRAIN_OFF + g->x));
    set_obj8(g, PLAYER_FACING, rom8(g, PLACE_PLAYER_AT_CHECKPOINT_FACING + g->x));
    set_obj16(g, PLAYER_X, rom16(g, PLACE_PLAYER_AT_CHECKPOINT_X + g->x));
    g->a = rom16(g, PLACE_PLAYER_AT_CHECKPOINT_Y + g->x);
    set_obj16(g, PLAYER_Y, g->a);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(reset_camera_bottom) {
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    find_checkpoint(g);
    g->a = rom16(g, RESET_CAMERA_BOTTOM_CAMERA_MIN_Y + g->x);
    set_ram16(g, WRAM_CAMERA_MIN_Y, g->a);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, g->a);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(find_checkpoint) {
    uint16_t at;
    set_ram16(g, 0x0000u, (uint16_t)((ram16(g, WRAM_CHECKPOINT) & 0xFFu) << 1));
    at = (uint16_t)((ram16(g, WRAM_STAGE) & 0xFFu) << 1);
    at = (uint16_t)(rom16(g, STAGE_SECTIONS + at) + ram16(g, 0x0000u));
    g->x = rom16(g, STAGE_SECTIONS + at);
    g->a = g->x;
}
