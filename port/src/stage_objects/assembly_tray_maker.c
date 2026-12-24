#include "common.h"

#define TRAY_COUNT OBJ_PARAM
#define TRAY_BATCH OBJ_STEP
#define TRAY_DELAY OBJ_VISIBLE

ROUTINE(assembly_tray_maker_spawn) {
    for (;;) {
        find_item_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t slot = g->x;
        set_slot16(g, slot, OBJ_X, 0x15B0u);
        set_slot16(g, slot, OBJ_Y, 0x03CCu);
        set_slot8(g, slot, OBJ_ACTIVE, 1u);
        set_slot8(g, slot, OBJ_TYPE, 0x09u);
        set_slot8(g, slot, OBJ_STATE, 0u);
        set_slot8(g, slot, OBJ_SUB_STATE, 0u);
        set_slot8(g, slot, OBJ_STEP, 0u);
        set_slot8(g, slot, OBJ_CONTACT, obj8(g, TRAY_BATCH));
        set_ram8(g, WRAM_BOSS_VARS + 32u + obj8(g, TRAY_BATCH), 0u);
        uint8_t count = obj8(g, TRAY_COUNT);
        set_slot8(g, slot, OBJ_PARAM, count);
        set_ram16(g, count * 2u, slot);
        set_obj8(g, TRAY_COUNT, (uint8_t)(count + 1u));
        if (obj8(g, TRAY_COUNT) == 5u) {
            set_obj8(g, TRAY_DELAY, 0x2Cu);
            set_obj8(g, OBJ_FRAME_FLAGS, 1u);
            set_obj8(g, OBJ_SUB_STATE, 2u);
            return;
        }
    }
    uint8_t made = obj8(g, TRAY_COUNT);
    if (made != 0u) {
        for (g->x = (uint16_t)((made - 1u) * 2u); !(g->x & 0x8000u); g->x = (uint16_t)(g->x - 2u)) {
            g->y = ram16(g, g->x);
            set_ram16(g, g->y, 0u);
        }
        g->a = 0u;
    }
    narrow_index(g);
    set_obj8(g, TRAY_COUNT, 0u);
}

ROUTINE(assembly_tray_maker_wait) {
    set_obj16(g, TRAY_DELAY, (uint16_t)(obj16(g, TRAY_DELAY) - 1u));
    if (obj16(g, TRAY_DELAY) != 0u) {
        return;
    }
    set_obj8(g, TRAY_BATCH, (uint8_t)((obj8(g, TRAY_BATCH) + 1u) & 0x0Fu));
    set_obj8(g, TRAY_COUNT, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(assembly_tray_maker_check_player) {
    uint16_t x = ram16(g, WRAM_PLAYER_X);
    g->c = x >= 0x1900u || x < 0x1500u;
}

ROUTINE(update_assembly_tray_maker) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        set_obj8(g, TRAY_COUNT, 0u);
        set_obj8(g, TRAY_BATCH, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 14u, 0u);
        set_ram8(g, WRAM_BOSS_VARS + 26u, 0u);
        set_ram8(g, WRAM_BOSS_VARS + 27u, 0u);
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: assembly_tray_maker_spawn(g); break;
    case 2u: assembly_tray_maker_wait(g); break;
    default: break;
    }
    assembly_tray_maker_check_player(g);
    if (g->c) {
        remove_object(g);
    }
}
