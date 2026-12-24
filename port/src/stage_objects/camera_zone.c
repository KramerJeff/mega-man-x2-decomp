#include "common.h"

#define ZONE OBJ_X_SUB
#define NEAR_EDGE OBJ_Y
#define FAR_EDGE (OBJ_X + 1u)

static uint16_t zone_word(Game *g, uint16_t at) {
    return mem16(g, 0x020000u | at);
}

ROUTINE(camera_zone_run) {
    uint16_t zone = obj16(g, ZONE);
    g->x = zone;
    uint16_t x = ram16(g, WRAM_PLAYER_X);
    uint16_t y = ram16(g, WRAM_PLAYER_Y);
    if (x < zone_word(g, zone) && x >= zone_word(g, (uint16_t)(zone + 2u))
        && y < zone_word(g, (uint16_t)(zone + 4u)) && y >= zone_word(g, (uint16_t)(zone + 6u))) {
        set_ram16(g, 0x1E62u, 2u);
        uint8_t change;
        while ((change = (uint8_t)zone_word(g, (uint16_t)(g->x + 8u))) != 0u) {
            g->y = (uint16_t)((change - 1u) * 4u);
            uint16_t target = mem16(g, 0x020000u | ((CAMERA_ZONE_RUN_DATA + g->y) & 0xFFFFu));
            set_ram16(g, target, mem16(g, 0x020000u | ((CAMERA_ZONE_RUN_DATA_2 + g->y) & 0xFFFFu)));
            g->x = (uint16_t)(g->x + 1u);
        }
    }
    narrow_index(g);
}

ROUTINE(camera_zone_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_ram16(g, 0x0000u, (uint16_t)(obj8(g, OBJ_PARAM) * 2u));
    uint16_t stage = (uint16_t)(ram8(g, WRAM_STAGE) * 2u);
    uint16_t entry = zone_word(g, (uint16_t)((CAMERA_ZONE_LISTS & 0xFFFFu) + stage));
    g->x = (uint16_t)(entry + ram16(g, 0x0000u));
    set_obj16(g, ZONE, zone_word(g, g->x));
    camera_zone_run(g);
}

static bool outside(Game *g, uint16_t camera, uint16_t zone) {
    set_obj16(g, NEAR_EDGE, (uint16_t)(camera - 0x40u));
    set_obj16(g, FAR_EDGE, (uint16_t)(obj16(g, NEAR_EDGE) + 0x0180u));
    uint16_t high = zone_word(g, zone);
    if (negative16((uint32_t)high - obj16(g, NEAR_EDGE))) {
        return true;
    }
    return !negative16((uint32_t)high - obj16(g, FAR_EDGE))
           && !negative16((uint32_t)zone_word(g, (uint16_t)(zone + 2u)) - obj16(g, FAR_EDGE));
}

ROUTINE(camera_zone_check_far) {
    uint16_t zone = obj16(g, ZONE);
    g->x = zone;
    bool gone = outside(g, ram16(g, WRAM_CAMERA_X), zone)
                || outside(g, ram16(g, WRAM_CAMERA_Y), (uint16_t)(zone + 4u));
    narrow_index(g);
    if (gone) {
        remove_and_respawn(g);
    }
}

ROUTINE(update_camera_zone) {
    uint8_t bank = g->db;
    g->db = 2u;
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: camera_zone_start(g); break;
    case 2u: camera_zone_run(g); break;
    default: break;
    }
    camera_zone_check_far(g);
    g->db = bank;
}
