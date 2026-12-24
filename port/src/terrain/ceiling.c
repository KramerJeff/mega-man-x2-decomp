#include "terrain/common.h"

ROUTINE(ceiling_out_of_water) {
    leave_water(g);
}

ROUTINE(ceiling_water) {
    enter_water(g);
}

ROUTINE(ceiling_quicksand) {
    set_ram8(g, UNUSED_ACCEL, 0x63u);
    answer_in_a(g, 0u);
}

ROUTINE(ceiling_solid) {
    uint16_t object = ram16(g, OBJECT);
    uint32_t sum = (uint8_t)(0x11u - ram8(g, TILE_Y_DEPTH)) + get8(g, object, OBJ_Y);
    put8(g, object, OBJ_Y, (uint8_t)sum);
    put8(g, object, OBJ_Y + 1u, (uint8_t)(get8(g, object, OBJ_Y + 1u) + (sum >> 8)));
    g->x = object;
    answer_in_a(g, 1u);
}

static void deadly_ceiling(Game *g) {
    ceiling_solid(g);
    hurt_on_tile(g, g->x);
}

ROUTINE(ceiling_spikes) {
    mark_damage(g, SPIKE_DAMAGE);
    deadly_ceiling(g);
}

ROUTINE(ceiling_deadly) {
    mark_damage(g, DEADLY_DAMAGE);
    deadly_ceiling(g);
}

ROUTINE(collide_ceiling_point) {
    uint16_t object = g->x;
    put8(g, object, OBJ_TERRAIN_TOUCH, get8(g, object, OBJ_TERRAIN_TOUCH) & 0xF7u);
    probe_terrain_here(g);
    set_ram16(g, SAVED_X, get16(g, object, OBJ_X));
    set_ram16(g, SAVED_Y, get16(g, object, OBJ_Y));
    put8(g, object, OBJ_FLOOR_TILE, (uint8_t)g->a);
    set_ram16(g, OBJECT, object);
    uint8_t kind = (uint8_t)(g->a & KIND_MASK);
    g->x = (uint16_t)(kind * 2u);
    g->a = 0u;
    bool hit = false;
    if (kind == 0x00u || kind == 0x0Fu || kind == 0x10u) {
        ceiling_out_of_water(g);
    } else if (kind == 0x0Du || kind == 0x0Eu) {
        ceiling_water(g);
    } else if (kind == 0x11u) {
        ceiling_quicksand(g);
    } else if (kind >= 0x33u) {
        hit = true;
        if (kind == 0x3Eu) {
            ceiling_spikes(g);
        } else if (kind == 0x3Fu) {
            ceiling_deadly(g);
        } else {
            ceiling_solid(g);
        }
    } else {
        tile_empty(g);
    }
    object = ram16(g, OBJECT);
    g->x = object;
    if (hit) {
        put8(g, object, OBJ_TERRAIN_TOUCH, get8(g, object, OBJ_TERRAIN_TOUCH) | 8u);
        restore_probe_scratch(g);
        answer_in_a(g, 1u);
    } else {
        restore_probe_scratch(g);
    }
}
