#include "terrain/common.h"

#define PUSH_STEP 0x40u
#define PUSH_LIMIT 0x400u

static uint16_t object_of(Game *g) {
    g->x = ram16(g, OBJECT);
    return g->x;
}

ROUTINE(tile_empty) {
    answer_in_a(g, 0u);
}

ROUTINE(floor_out_of_water) {
    leave_water(g);
}

ROUTINE(floor_water) {
    enter_water(g);
}

static void stand_at(Game *g, uint16_t object) {
    uint16_t above = (uint16_t)((ram16(g, BLOCK_VALUE) & 0x7Fu) + get16(g, object, OBJ_Y));
    g->a = (uint16_t)(above - ram16(g, PROBE_X));
    put16(g, object, OBJ_Y, g->a);
    put8(g, object, OBJ_FLOOR_SNAP_OFF, 0u);
    answer_in_a(g, 1u);
}

ROUTINE(floor_snap_up) {
    uint16_t object = object_of(g);
    set_ram16(g, PROBE_X, ram8(g, TILE_Y_DEPTH));
    stand_at(g, object);
}

ROUTINE(floor_solid) {
    uint16_t object = object_of(g);
    set_ram16(g, PROBE_X, ram8(g, TILE_Y_DEPTH));
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        put16(g, object, PLAYER_SLOPE_PUSH, 0u);
    }
    stand_at(g, object);
}

static void push_along_slope(Game *g, uint16_t object, int direction) {
    g->a = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    if (g->a == 0u) {
        return;
    }
    if (!(ram8(g, FLOOR_KIND) & 0x80u)) {
        put16(g, object, PLAYER_SLOPE_PUSH, 0u);
        return;
    }
    uint16_t limit = (uint16_t)(direction > 0 ? PUSH_LIMIT : 0u - PUSH_LIMIT);
    g->a = (uint16_t)(get16(g, object, PLAYER_SLOPE_PUSH) + limit);
    bool below = ((uint16_t)(g->a - limit) & 0x8000u) != 0u;
    if (below != (direction > 0)) {
        g->a = limit;
    }
    put16(g, object, PLAYER_SLOPE_PUSH, g->a);
}

static void slide(Game *g, uint16_t object, uint16_t amount, uint8_t high) {
    uint32_t sum = (uint32_t)amount + get16(g, object, OBJ_X_SUB);
    g->a = (uint16_t)sum;
    put16(g, object, OBJ_X_SUB, g->a);
    set_a8(g, (uint8_t)(get8(g, object, OBJ_X + 1u) + high + (sum >> 16)));
    put8(g, object, OBJ_X + 1u, (uint8_t)g->a);
    collide_walls(g);
}

static void finish_slope(Game *g, uint16_t object, uint16_t height, int direction, uint16_t amount, uint8_t high) {
    put16(g, object, OBJ_Y, height);
    push_along_slope(g, object, direction);
    if (ram8(g, FLOOR_KIND) & 0x40u) {
        slide(g, object, amount, high);
    }
    answer_in_a(g, 1u);
}

static void stand_on_steep_down(Game *g, uint8_t depth) {
    set_ram8(g, PROBE_X, depth);
    set_a8(g, (uint8_t)(0x10u - depth));
    if ((uint8_t)g->a >= ram8(g, TILE_Y_DEPTH)) {
        tile_empty(g);
        return;
    }
    uint16_t object = object_of(g);
    uint16_t height = (uint16_t)(ram16(g, SNAP_BASE) + 0x0Fu - ram16(g, PROBE_X) - ram16(g, PROBE_Y));
    finish_slope(g, object, height, -1, 0xFEE0u, 0xFFu);
}

ROUTINE(floor_steep_down_low) {
    if (!(ram8(g, BLOCK_VALUE) & 0x80u)) {
        tile_empty(g);
        return;
    }
    stand_on_steep_down(g, ram8(g, TILE_X_DEPTH) >> 1);
}

ROUTINE(floor_steep_down_high) {
    if (!(ram8(g, BLOCK_VALUE) & 0x80u)) {
        tile_empty(g);
        return;
    }
    stand_on_steep_down(g, (uint8_t)((ram8(g, TILE_X_DEPTH) >> 1) + 8u));
}

static void stand_on_rise(Game *g, uint8_t depth, uint16_t amount) {
    set_ram8(g, PROBE_X, depth);
    set_a8(g, depth);
    if (depth >= ram8(g, TILE_Y_DEPTH)) {
        tile_empty(g);
        return;
    }
    uint16_t object = object_of(g);
    uint32_t sum = (uint32_t)ram16(g, SNAP_BASE) + ram16(g, PROBE_X);
    uint16_t height = (uint16_t)((uint16_t)sum - ram16(g, PROBE_Y) - (1u - (sum >> 16)));
    finish_slope(g, object, height, 1, amount, 0u);
}

ROUTINE(floor_steep_up_high) {
    if (!(ram8(g, BLOCK_VALUE) & 0x80u)) {
        tile_empty(g);
        return;
    }
    stand_on_rise(g, (uint8_t)((ram8(g, TILE_X_DEPTH) >> 1) + 8u), 0x0120u);
}

ROUTINE(floor_steep_up_low) {
    if (!(ram8(g, BLOCK_VALUE) & 0x80u)) {
        tile_empty(g);
        return;
    }
    stand_on_rise(g, ram8(g, TILE_X_DEPTH) >> 1, 0x0120u);
}

static void gentle_up(Game *g, uint8_t base) {
    set_ram16(g, WORK_B, base);
    if (!(ram8(g, BLOCK_VALUE) & 0x80u)) {
        tile_empty(g);
        return;
    }
    stand_on_rise(g, (uint8_t)((ram8(g, TILE_X_DEPTH) >> 2) + base), 0x0100u);
}

static void gentle_down(Game *g, uint8_t base) {
    set_ram16(g, WORK_B, base);
    if (!(ram8(g, BLOCK_VALUE) & 0x80u)) {
        tile_empty(g);
        return;
    }
    uint8_t depth = ram8(g, TILE_X_DEPTH) >> 2;
    set_ram8(g, PROBE_X, depth);
    set_a8(g, (uint8_t)(base - depth));
    if ((uint8_t)g->a >= ram8(g, TILE_Y_DEPTH)) {
        tile_empty(g);
        return;
    }
    uint16_t object = object_of(g);
    uint32_t sum = (uint32_t)ram16(g, SNAP_BASE) + ram16(g, WORK_B);
    uint16_t height = (uint16_t)((uint16_t)sum - ram16(g, PROBE_X) - (1u - (sum >> 16)) - ram16(g, PROBE_Y));
    finish_slope(g, object, height, -1, 0xFF00u, 0xFFu);
}

ROUTINE(floor_gentle_down_1) {
    gentle_down(g, 0x10u);
}

ROUTINE(floor_gentle_down_2) {
    gentle_down(g, 0x0Cu);
}

ROUTINE(floor_gentle_down_3) {
    gentle_down(g, 0x08u);
}

ROUTINE(floor_gentle_down_4) {
    gentle_down(g, 0x04u);
}

ROUTINE(floor_gentle_up_4) {
    gentle_up(g, 0x0Cu);
}

ROUTINE(floor_gentle_up_3) {
    gentle_up(g, 0x08u);
}

ROUTINE(floor_gentle_up_2) {
    gentle_up(g, 0x04u);
}

ROUTINE(floor_gentle_up_1) {
    gentle_up(g, 0x00u);
}

static void hurt_on_floor(Game *g) {
    set_ram8(g, PROBE_X, ram8(g, BLOCK_VALUE) & 0x7Fu);
    set_a8(g, (uint8_t)(ram8(g, TILE_Y_DEPTH) - ram8(g, PROBE_X)));
    if ((uint8_t)(g->a - 2u) & 0x80u) {
        tile_empty(g);
        return;
    }
    add_ram8(g, TILE_Y_DEPTH, -2);
    floor_solid(g);
    hurt_on_tile(g, g->x);
}

ROUTINE(floor_spikes) {
    mark_damage(g, SPIKE_DAMAGE);
    hurt_on_floor(g);
}

ROUTINE(floor_deadly) {
    mark_damage(g, DEADLY_DAMAGE);
    hurt_on_floor(g);
}

static void convey(Game *g, uint16_t amount, uint16_t high) {
    set_ram16(g, FLOOR_KIND, high);
    slide(g, object_of(g), amount, (uint8_t)high);
    answer_in_a(g, 1u);
}

ROUTINE(floor_conveyor_right) {
    floor_solid(g);
    convey(g, 0x0080u, 0u);
}

ROUTINE(floor_conveyor_left) {
    floor_solid(g);
    convey(g, 0xFF80u, 0xFFFFu);
}

ROUTINE(floor_quicksand) {
    uint16_t object = object_of(g);
    uint32_t sum = (uint32_t)get16(g, object, OBJ_Y_SUB) + 0x20u;
    g->a = (uint16_t)sum;
    put16(g, object, OBJ_Y_SUB, g->a);
    put8(g, object, OBJ_Y + 1u, (uint8_t)(get8(g, object, OBJ_Y + 1u) + (sum >> 16)));
    put8(g, object, OBJ_FLOOR_SNAP_OFF, 8u);
    set_ram8(g, UNUSED_ACCEL, 0x63u);
    answer_in_a(g, 1u);
}

static void push_on_base(Game *g, uint16_t object) {
    bool forward = (ram8(g, OLD_FLOOR_KIND) & KIND_MASK) == 0x3Au;
    uint16_t limit = (uint16_t)(forward ? PUSH_LIMIT : 0u - PUSH_LIMIT);
    g->a = (uint16_t)(get16(g, object, PLAYER_SLOPE_PUSH) + (forward ? PUSH_STEP : 0u - PUSH_STEP));
    bool below = ((uint16_t)(g->a - limit) & 0x8000u) != 0u;
    if (below != forward) {
        g->a = limit;
    }
    put16(g, object, PLAYER_SLOPE_PUSH, g->a);
}

static void read_floor_kind(Game *g) {
    probe_terrain_here(g);
    put8(g, g->x, OBJ_FLOOR_TILE, (uint8_t)g->a);
    set_ram8(g, FLOOR_KIND, (uint8_t)g->a);
    set_ram16(g, TILE_INDEX, (uint16_t)((g->a & KIND_MASK) * 2u));
    g->y = ram16(g, TILE_INDEX);
    g->a = g->y;
    g->a &= 0x00FFu;
}

ROUTINE(floor_slope_base) {
    set_ram16(g, PROBE_X, ram8(g, BLOCK_VALUE) & 0x7Fu);
    uint16_t object = object_of(g);
    put16(g, object, OBJ_Y, (uint16_t)(get16(g, object, OBJ_Y) + ram16(g, PROBE_X) - 0x10u));
    set_ram8(g, OLD_FLOOR_KIND, ram8(g, FLOOR_KIND));
    read_floor_kind(g);
    if (!(ram8(g, BLOCK_VALUE) & 0x80u)) {
        set_ram16(g, PROBE_X, ram8(g, BLOCK_VALUE) & 0x7Fu);
        object = object_of(g);
        g->a = (uint16_t)(get16(g, object, OBJ_Y) + 0x10u - ram16(g, PROBE_X));
        put16(g, object, OBJ_Y, g->a);
        if ((ram8(g, FLOOR_KIND) & 0x80u) && ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
            push_on_base(g, object);
        }
        if (!(ram8(g, OLD_FLOOR_KIND) & 0x40u)) {
            floor_snap_up(g);
        } else if ((ram8(g, OLD_FLOOR_KIND) & KIND_MASK) != 0x3Au) {
            floor_conveyor_left(g);
        } else {
            floor_conveyor_right(g);
        }
        return;
    }
    set_ram8(g, TILE_Y_DEPTH, 0x80u);
    collide_floor_tile(g);
    answer_in_a(g, 1u);
}

static void run_floor_handler(Game *g, uint16_t index) {
    switch (index / 2u) {
    case 0x00u: case 0x0Fu: case 0x10u: floor_out_of_water(g); break;
    case 0x01u: floor_steep_down_low(g); break;
    case 0x02u: floor_steep_down_high(g); break;
    case 0x03u: floor_steep_up_high(g); break;
    case 0x04u: floor_steep_up_low(g); break;
    case 0x05u: floor_gentle_down_1(g); break;
    case 0x06u: floor_gentle_down_2(g); break;
    case 0x07u: floor_gentle_down_3(g); break;
    case 0x08u: floor_gentle_down_4(g); break;
    case 0x09u: floor_gentle_up_4(g); break;
    case 0x0Au: floor_gentle_up_3(g); break;
    case 0x0Bu: floor_gentle_up_2(g); break;
    case 0x0Cu: floor_gentle_up_1(g); break;
    case 0x0Du: case 0x0Eu: floor_water(g); break;
    case 0x11u: floor_quicksand(g); break;
    case 0x13u: case 0x33u: case 0x34u: case 0x35u: case 0x36u: case 0x3Bu: case 0x3Cu: case 0x3Du: floor_solid(g); break;
    case 0x37u: floor_conveyor_left(g); break;
    case 0x38u: floor_conveyor_right(g); break;
    case 0x39u: case 0x3Au: floor_slope_base(g); break;
    case 0x3Eu: floor_spikes(g); break;
    case 0x3Fu: floor_deadly(g); break;
    default: tile_empty(g); break;
    }
}

ROUTINE(collide_floor_tile) {
    uint16_t object = object_of(g);
    put8(g, object, OBJ_TERRAIN_TOUCH, get8(g, object, OBJ_TERRAIN_TOUCH) & 0xFBu);
    set_ram8(g, PROBE_X + 1u, 0u);
    uint8_t offset = get8(g, object, OBJ_PROBE_Y);
    set_ram16(g, PROBE_Y, (uint16_t)(offset | (offset & 0x80u ? 0xFF00u : 0u)));
    set_ram16(g, SAVED_X, get16(g, object, OBJ_X));
    set_ram16(g, SAVED_Y, get16(g, object, OBJ_Y));
    g->x = ram16(g, TILE_INDEX);
    run_floor_handler(g, g->x);
    bool hit = !g->z;
    object = object_of(g);
    if (hit) {
        put8(g, object, OBJ_TERRAIN_TOUCH, get8(g, object, OBJ_TERRAIN_TOUCH) | 4u);
        clear_player_landing(g);
        restore_probe_scratch(g);
        answer_in_a(g, 1u);
    } else {
        restore_probe_scratch(g);
    }
}

ROUTINE(collide_floor_point) {
    uint16_t object = g->x;
    uint8_t offset = get8(g, object, OBJ_PROBE_Y);
    put8(g, object, OBJ_PROBE_Y, (uint8_t)((ram8(g, BLOCK_VALUE) & 0x7Fu) + offset));
    read_floor_kind(g);
    set_ram16(g, OBJECT, object);
    put8(g, object, OBJ_PROBE_Y, offset);
    set_a8(g, offset);
    collide_floor_tile(g);
}
