#include "common.h"

ROUTINE(snail_stage_table_check) {
    list_same_small_objects(g);
    if ((uint8_t)g->y != 0u) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(snail_stage_table_load) {
    narrow_index(g);
    for (uint32_t i = 0; i <= 0x11u; i++) {
        set_ram8(g, WRAM_BOSS_VARS + 64u + i, 0u);
    }
    for (uint16_t at = 0u; at <= 0x22u; at += 2u) {
        set_ram16(g, WRAM_BOSS_VARS + 96u + 0x22u - at,
                  table16(g, SNAIL_STAGE_TABLE_LOAD_BOSS_VARS, (uint16_t)(0x22u - at)));
    }
    g->x = 0xFEu;
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(snail_stage_table_done) {
    (void)g;
}

ROUTINE(update_snail_stage_table) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: snail_stage_table_check(g); break;
    case 2u: snail_stage_table_load(g); break;
    case 4u: snail_stage_table_done(g); break;
    default: break;
    }
}
