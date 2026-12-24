#include "helpers.h"

#define VEHICLE_OBJECT 0x0CC8u
#define PIECES_LEFT_EDGE 0x0580u

ROUTINE(update_vehicle_wall) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj16(g, OBJ_HITBOX, (uint16_t)UPDATE_VEHICLE_WALL_HITBOX);
    }
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    g->x = VEHICLE_OBJECT;
    check_overlap(g);
    g->x &= 0xFFu;
    if (g->c) {
        play_sound_here(g, 0x2Cu);
        set_a8(g, 3u);
        change_blocks(g);
        spawn_vehicle_wall_debris(g);
        remove_object(g);
    }
}

ROUTINE(spawn_vehicle_wall_debris) {
    for (int i = 12; i >= 0; i--) {
        uint16_t piece;
        g->y = (uint16_t)i;
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        piece = g->x;
        add_ram8(g, piece + OBJ_ACTIVE, 1);
        set_ram8(g, piece + OBJ_TYPE, 0x37u);
        set_ram8(g, piece + OBJ_PARAM, (uint8_t)(((random8(g) & 3u) + 5u) | 0x80u));
        set_ram8(g, piece + OBJ_ATTR, 0x30u);
        set_ram16(g, piece + OBJ_X, (uint16_t)(i * 8 + (int)PIECES_LEFT_EDGE));
        set_ram16(g, piece + OBJ_Y, obj16(g, OBJ_Y));
        g->y = (uint16_t)(i - 1);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
