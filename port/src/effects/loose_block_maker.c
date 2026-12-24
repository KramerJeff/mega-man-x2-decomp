#include "common.h"

#define BLOCKS_LEFT OBJ_ATTR
#define PAUSE_TIME OBJ_LAYER

ROUTINE(loose_block_maker_wait) {
    if ((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) < 0x30u) {
        g->x = 2u;
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(loose_block_maker_spawn) {
    find_enemy_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        count_slot(g, slot, 0x54u);
        set_slot8(g, slot, OBJ_PARAM, 0x80u);
        set_slot16(g, slot, OBJ_X, obj16(g, OBJ_X));
        set_obj16(g, OBJ_X, (uint16_t)(obj16(g, OBJ_X) + 0x10u));
        set_slot16(g, slot, OBJ_Y, obj16(g, OBJ_Y));
    }
    narrow_index(g);
    set_obj8(g, PAUSE_TIME, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    add_obj8(g, BLOCKS_LEFT, -1);
    if (obj8(g, BLOCKS_LEFT) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(loose_block_maker_pause) {
    add_obj8(g, PAUSE_TIME, -1);
    if (obj8(g, PAUSE_TIME) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(loose_block_maker_start) {
    g->x = obj8(g, OBJ_PARAM);
    set_obj8(g, BLOCKS_LEFT, table8(g, LOOSE_BLOCK_MAKER_START_ATTR, g->x));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(loose_block_maker_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: loose_block_maker_wait(g); break;
    case 2u: loose_block_maker_spawn(g); break;
    case 4u: loose_block_maker_pause(g); break;
    default: break;
    }
}

ROUTINE(loose_block_maker_remove) {
    remove_object(g);
}

ROUTINE(update_loose_block_maker) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: loose_block_maker_start(g); break;
    case 2u: loose_block_maker_run(g); break;
    case 4u: loose_block_maker_remove(g); break;
    default: break;
    }
}
