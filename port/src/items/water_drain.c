#include "common.h"

#define DRAIN_OLD_CAMERA_MAX OBJ_PROBE_X
#define DRAIN_END_LEVEL OBJ_HEALTH

ROUTINE(update_water_drain) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: water_drain_start(g); break;
    case 2u: water_drain_run(g); break;
    case 4u: water_drain_remove(g); break;
    default: break;
    }
}

ROUTINE(water_drain_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj16(g, DRAIN_OLD_CAMERA_MAX, ram16(g, WRAM_CAMERA_TARGET_MAX_X));
    if (ram16(g, WRAM_PLAYER_X) < obj16(g, OBJ_X)) {
        water_drain_run(g);
    } else {
        remove_object(g);
    }
}

ROUTINE(water_drain_run) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: water_drain_wait_for_player(g); break;
    case 2u: water_drain_lower(g); break;
    default: break;
    }
}

ROUTINE(water_drain_wait_for_player) {
    if (ram16(g, WRAM_PLAYER_X) < 0x0C21u) {
        return;
    }
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0BA0u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x0BA0u);
    uint16_t level = ram16(g, WRAM_CAMERA_Y);
    set_ram16(g, WRAM_WATER_LEVEL, level);
    set_obj16(g, DRAIN_END_LEVEL, (uint16_t)(level + 0x00E0u));
    set_obj8(g, OBJ_SUB_STATE, 2u);
    g->x = 2u;
    g->y = 2u;
    set_a8(g, 0xF0u);
    start_shake_y_with(g);
    player_enter_door(g);
}

ROUTINE(water_drain_lower) {
    uint16_t level = (uint16_t)(ram16(g, WRAM_WATER_LEVEL) + 1u);
    set_ram16(g, WRAM_WATER_LEVEL, level);
    if (level < obj16(g, DRAIN_END_LEVEL)) {
        return;
    }
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, obj16(g, DRAIN_OLD_CAMERA_MAX));
    set_obj8(g, OBJ_STATE, 4u);
    player_leave_door(g);
}

ROUTINE(water_drain_remove) {
    remove_object(g);
}
