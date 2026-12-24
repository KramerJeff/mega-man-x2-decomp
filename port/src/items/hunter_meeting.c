#include "common.h"

static void spawn_speaker(Game *g, uint16_t slot, uint16_t number) {
    set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
    set_slot8(g, slot, OBJ_TYPE, 0x10u);
    set_slot8(g, slot, OBJ_SUB_STATE, 2u);
    set_slot8(g, slot, OBJ_ATTR, number != 0u ? 0x30u : 0x70u);
    set_slot8(g, slot, OBJ_PARAM, (uint8_t)(number + 0x3Au));
    set_slot16(g, slot, OBJ_X, rom16(g, UPDATE_HUNTER_MEETING_X + number * 4u));
    set_slot16(g, slot, OBJ_Y, rom16(g, UPDATE_HUNTER_MEETING_Y + number * 4u));
}

ROUTINE(update_hunter_meeting) {
    if (obj8(g, OBJ_STATE) != 0u) {
        if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
            set_ram8(g, WRAM_STAGE_END, 0x80u);
            set_ram8(g, WRAM_PLAYER_VISIBLE, 0u);
        }
        return;
    }
    add_obj8(g, OBJ_STATE, 1);
    for (uint32_t i = 0u; i <= 0x5Eu; i += 2u) {
        set_ram16(g, WRAM_PALETTE + 384u + i, 0x1CE7u);
    }
    add_ram16(g, WRAM_PALETTE_DIRTY, 1);
    count_weapons_long(g);
    set_a8(g, ram8(g, 1u) == 2u ? 0x12u : 0x11u);
    start_scene_text(g);
    for (uint16_t number = 2u; number != 0xFFFFu; number--) {
        find_effect_slot(g);
        if (!g->z) {
            return;
        }
        spawn_speaker(g, g->x, number);
    }
}
