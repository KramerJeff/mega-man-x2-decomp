#include "common.h"

static void change_freezes(Game *g, bool freeze) {
    static const uint16_t freezes[] = {WRAM_FREEZE_SHOTS, WRAM_FREEZE_ENEMY_SHOTS, WRAM_FREEZE_ENEMIES,
                                       WRAM_FREEZE_ITEMS, WRAM_FREEZE_EFFECTS};
    for (uint32_t i = 0; i < 5u; i++) {
        set_ram8(g, freezes[i], freeze ? (uint8_t)(ram8(g, freezes[i]) + 1u) : 0u);
    }
}

ROUTINE(old_boss_gate_wait) {
    if (ram16(g, WRAM_PLAYER_X) >= 0x0F00u) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_ACTIVE, 0xFFu);
    }
}

ROUTINE(old_boss_gate_lock) {
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x0F00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0F00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0400u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0400u);
    set_ram8(g, 0x1E62u, 2u);
    set_obj8(g, OBJ_STATE, 4u);
    change_freezes(g, true);
}

ROUTINE(old_boss_gate_scroll) {
    if (ram16(g, WRAM_CAMERA_X) == 0x0F00u && ram16(g, WRAM_CAMERA_Y) == 0x0400u) {
        change_freezes(g, false);
        set_obj8(g, 1u, 6u);
    }
}

ROUTINE(old_boss_gate_nothing) {
    (void)g;
}

ROUTINE(update_old_boss_gate) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: old_boss_gate_wait(g); break;
    case 2u: old_boss_gate_lock(g); break;
    case 4u: old_boss_gate_scroll(g); break;
    case 6u:
    case 8u: old_boss_gate_nothing(g); break;
    default: break;
    }
}
