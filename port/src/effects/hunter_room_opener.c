#include "common.h"

#define ROOM_SIGNAL (WRAM_SCENE_VARS + 8u)

ROUTINE(hunter_room_wait_for_player) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    if (ram8(g, ROOM_SIGNAL) == 0u) {
        return;
    }
    find_hunter_in_stage(g);
    if (g->n) {
        remove_and_respawn(g);
        return;
    }
    g->x = g->a & 0xFFu;
    if (ram8(g, WRAM_HUNTER_STATE + g->x) & 0x80u) {
        remove_and_respawn(g);
        return;
    }
    uint16_t height = ram16(g, WRAM_PLAYER_Y);
    if (height >= 0x02B0u || (ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x10u)) {
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    player_hold_for_scene(g);
    g->a = (uint16_t)((height & 0xFF00u) | 0x0Bu);
    change_blocks(g);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0C00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x0C00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0200u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0200u);
    set_ram16(g, WRAM_WATER_LEVEL, 0x02B0u);
}

ROUTINE(hunter_room_drain_water) {
    uint8_t waiting = 3u;
    uint16_t level = (uint16_t)(ram16(g, WRAM_WATER_LEVEL) + 1u);
    set_ram16(g, WRAM_WATER_LEVEL, level);
    if (level >= 0x02E0u) {
        waiting--;
    }
    if (ram16(g, WRAM_CAMERA_TARGET_MAX_X) == ram16(g, WRAM_CAMERA_MAX_X)) {
        waiting--;
    }
    if (ram16(g, WRAM_CAMERA_TARGET_MAX_Y) == ram16(g, WRAM_CAMERA_MAX_Y)) {
        waiting--;
    }
    g->x = waiting;
    if (waiting != 0u) {
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    player_resume(g);
    force_scene_walk_unless_busy(g);
    set_ram8(g, WRAM_WATER_LEVEL + 1u, 0x10u);
}

ROUTINE(hunter_room_spawn_door) {
    if (ram8(g, WRAM_PLAYER_STEP) != 8u) {
        return;
    }
    player_leave_door(g);
    find_enemy_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
        set_slot8(g, slot, OBJ_TYPE, 0x36u);
        set_slot8(g, slot, OBJ_PARAM, 0u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    remove_object(g);
}

ROUTINE(update_hunter_room_opener) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: hunter_room_wait_for_player(g); break;
    case 2u: hunter_room_drain_water(g); break;
    case 4u: hunter_room_spawn_door(g); break;
    default: break;
    }
}
