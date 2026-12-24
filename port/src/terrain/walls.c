#include "terrain/common.h"

#define BOX_BANK 0x060000u

static uint8_t box8(Game *g, uint16_t object, uint32_t part) {
    return mem8(g, BOX_BANK + get16(g, object, OBJ_HITBOX) + part);
}

static uint8_t box_side(Game *g, uint16_t object) {
    uint8_t offset = box8(g, object, 5u);
    return get8(g, object, OBJ_ATTR) & FACING_LEFT ? (uint8_t)(0u - offset) : offset;
}

ROUTINE(restore_probe_scratch) {
    uint8_t walls_only = ram8(g, WALLS_ONLY);
    answer_in_a(g, walls_only);
    if (walls_only != 0u) {
        put16(g, g->x, OBJ_X, ram16(g, SAVED_X));
        g->y = ram16(g, SAVED_Y);
        put16(g, g->x, OBJ_Y, g->y);
        g->z = g->y == 0u;
    }
}

ROUTINE(wall_solid) {
    uint16_t object = ram16(g, OBJECT);
    uint8_t depth = ram8(g, TILE_X_DEPTH);
    bool left = (get8(g, object, OBJ_PROBE_X) & 0x80u) != 0u;
    set_ram8(g, PROBE_X + 1u, left ? 0u : 0xFFu);
    uint8_t push = left ? (uint8_t)(0x11u - depth) : (uint8_t)(0u - depth);
    uint32_t sum = (uint32_t)push + get8(g, object, OBJ_X);
    put8(g, object, OBJ_X, (uint8_t)sum);
    put8(g, object, OBJ_X + 1u, (uint8_t)(get8(g, object, OBJ_X + 1u) + ram8(g, PROBE_X + 1u) + (sum >> 8)));
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        put16(g, object, PLAYER_SLOPE_PUSH, 0u);
    }
    g->x = object;
    answer_in_a(g, 1u);
}

ROUTINE(wall_sticky) {
    uint16_t object = ram16(g, OBJECT);
    uint16_t last = get16(g, object, OBJ_LAST_X);
    uint16_t now = get16(g, object, OBJ_X);
    uint16_t toward_last = last >= now ? 1u : 0u;
    set_ram16(g, WORK_B, toward_last);
    uint16_t sum = (uint16_t)(last + get16(g, object, OBJ_X));
    uint16_t middle = sum >> 1;
    if (sum & 1u) {
        middle = (uint16_t)(middle + ram16(g, WORK_B));
    }
    put16(g, object, OBJ_X, middle);
    g->a = middle;
    g->x = ram16(g, WRAM_PLAYER_COLLISION_PASS);
    if (g->x != 0u) {
        set_ram8(g, WRAM_PLAYER_SHOT_FLAGS, ram8(g, WRAM_PLAYER_SHOT_FLAGS) | 8u);
    }
    set_a8(g, 0xFFu);
    g->z = false;
}

static void crush_against_wall(Game *g) {
    wall_solid(g);
    hurt_on_tile(g, g->x);
}

ROUTINE(wall_spikes) {
    mark_damage(g, SPIKE_DAMAGE);
    crush_against_wall(g);
}

ROUTINE(wall_deadly) {
    mark_damage(g, DEADLY_DAMAGE);
    crush_against_wall(g);
}

ROUTINE(collide_wall_point) {
    uint16_t object = g->x;
    probe_terrain_here(g);
    set_ram16(g, SAVED_X, get16(g, object, OBJ_X));
    set_ram16(g, SAVED_Y, get16(g, object, OBJ_Y));
    put8(g, object, OBJ_WALL_TILE, (uint8_t)g->a);
    set_ram16(g, OBJECT, object);
    uint8_t kind = (uint8_t)(g->a & KIND_MASK);
    g->x = (uint16_t)(kind * 2u);
    g->a = 0u;
    bool hit = kind >= 0x33u || kind == 0x11u;
    bool drop = false;
    if (kind == 0x11u) {
        wall_sticky(g);
        drop = true;
    } else if (kind == 0x3Eu) {
        wall_spikes(g);
    } else if (kind == 0x3Fu) {
        wall_deadly(g);
    } else if (kind >= 0x33u) {
        wall_solid(g);
    } else {
        tile_empty(g);
    }
    object = ram16(g, OBJECT);
    g->x = object;
    uint8_t side = get8(g, object, OBJ_PROBE_X) & 0x80u ? 2u : 1u;
    uint8_t touch = get8(g, object, OBJ_TERRAIN_TOUCH);
    bool set = hit && !drop;
    put8(g, object, OBJ_TERRAIN_TOUCH, set ? (uint8_t)(touch | side) : (uint8_t)(touch & ~side));
    restore_probe_scratch(g);
    answer_in_a(g, hit ? 1u : 0u);
}

static bool touches_wall(Game *g, uint16_t object, uint8_t height) {
    put8(g, object, OBJ_PROBE_Y, height);
    g->x = object;
    collide_wall_point(g);
    return !g->z;
}

ROUTINE(collide_walls) {
    uint16_t object = g->x;
    g->a = (uint16_t)(get16(g, object, OBJ_X) - get16(g, object, OBJ_LAST_X));
    set_ram16(g, PROBE_X, g->a);
    if (g->a == 0u) {
        return;
    }
    uint8_t side = box_side(g, object);
    uint8_t half = box8(g, object, 7u);
    set_a8(g, (uint8_t)(ram8(g, PROBE_X) & 0x80u ? side - half : side + half));
    put8(g, object, OBJ_PROBE_X, (uint8_t)g->a);
    if (touches_wall(g, object, box8(g, object, 6u))) {
        return;
    }
    if (touches_wall(g, object, (uint8_t)(box8(g, object, 6u) - box8(g, object, 8u) + box8(g, object, 9u)))) {
        return;
    }
    touches_wall(g, object, (uint8_t)(box8(g, object, 6u) + box8(g, object, 8u) - box8(g, object, 9u)));
}

static bool touches_ceiling(Game *g, uint16_t object, uint8_t side) {
    set_a8(g, side);
    put8(g, object, OBJ_PROBE_X, side);
    g->x = object;
    collide_ceiling_point(g);
    return !g->z;
}

static void touch_ceiling(Game *g, uint16_t object) {
    put8(g, object, OBJ_PROBE_Y, (uint8_t)(box8(g, object, 6u) - box8(g, object, 8u)));
    if (touches_ceiling(g, object, box_side(g, object))) {
        return;
    }
    if (touches_ceiling(g, object, (uint8_t)(box_side(g, object) - box8(g, object, 7u)))) {
        return;
    }
    touches_ceiling(g, object, (uint8_t)(box_side(g, object) + box8(g, object, 7u)));
}

static bool touches_floor(Game *g, uint16_t object, uint8_t side) {
    set_a8(g, side);
    put8(g, object, OBJ_PROBE_X, side);
    g->x = object;
    collide_floor_point(g);
    return !g->z;
}

static void touch_floor(Game *g, uint16_t object) {
    uint8_t reach = ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u ? 6u : 4u;
    if (get8(g, object, OBJ_FLOOR_SNAP_OFF) != 0u) {
        reach = 0u;
    }
    set_ram8(g, BLOCK_VALUE, (uint8_t)(reach | 0x80u));
    put8(g, object, OBJ_PROBE_Y, (uint8_t)(box8(g, object, 6u) + box8(g, object, 8u)));
    if (touches_floor(g, object, box_side(g, object))) {
        return;
    }
    set_ram8(g, BLOCK_VALUE, ram8(g, BLOCK_VALUE) & 0x7Fu);
    if (touches_floor(g, object, (uint8_t)(box_side(g, object) - box8(g, object, 7u)))) {
        return;
    }
    touches_floor(g, object, (uint8_t)(box_side(g, object) + box8(g, object, 7u)));
}

ROUTINE(collide_floor_or_ceiling) {
    uint16_t object = g->x;
    g->a = get16(g, object, OBJ_Y);
    uint16_t moved = (uint16_t)(g->a - get16(g, object, OBJ_LAST_Y));
    bool floor = !(moved & 0x8000u);
    if (moved == 0u) {
        g->a = get16(g, object, OBJ_Y_SPEED);
        if (g->a == 0u) {
            g->a = ram16(g, WALLS_ONLY);
            if (g->a != 0u) {
                g->x &= 0xFFu;
                g->y &= 0xFFu;
                return;
            }
            floor = true;
        } else {
            floor = (g->a & 0x8000u) != 0u;
        }
    }
    if (floor) {
        touch_floor(g, object);
    } else {
        touch_ceiling(g, object);
    }
}

static void collide(Game *g, uint16_t walls_only) {
    uint16_t object = g->dp;
    uint16_t page = g->dp;
    g->dp = 0u;
    g->x = object;
    g->a = 1u;
    set_ram16(g, WALLS_ONLY, walls_only);
    put16(g, object, OBJ_TERRAIN_TOUCH, get16(g, object, OBJ_TERRAIN_TOUCH) & 0xFF00u);
    collide_walls(g);
    collide_floor_or_ceiling(g);
    g->dp = page;
}

static void keeping_flags(Game *g, uint16_t walls_only, bool only_with_box) {
    bool carry = g->c;
    bool zero = g->z;
    bool negative = g->n;
    bool overflow = g->v;
    if (only_with_box && obj16(g, OBJ_HITBOX) == 0u) {
        g->a = 0u;
    } else {
        collide(g, walls_only);
    }
    g->c = carry;
    g->z = zero;
    g->n = negative;
    g->v = overflow;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(collide_terrain) {
    keeping_flags(g, 0u, true);
}

ROUTINE(collide_terrain_walls) {
    keeping_flags(g, 1u, false);
}
