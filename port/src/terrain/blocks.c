#include "terrain/common.h"

#define MAP_BANK 0x7Eu
#define FRONT_SCREEN_MAP 0xE800u
#define BACK_SCREEN_MAP 0xEC00u

static void find_address(Game *g, uint16_t screens) {
    set_ram16(g, SAVED_X, screens);
    set_ram16(g, SAVED_Y, MAP_BANK);
    uint16_t x = ram16(g, PROBE_X);
    uint16_t y = ram16(g, PROBE_Y);
    uint16_t row = (uint16_t)((y & 0xF0u) << 1);
    uint16_t offset = (uint16_t)((((x & 0xFFu) >> 3) & 0xFFFEu) + row);
    set_ram16(g, WORK_B, offset);
    uint16_t column = (uint16_t)((x >> 8) & 0x1Fu);
    set_ram16(g, WORK_A, column);
    uint16_t screen = (uint16_t)(((y & 0x1F00u) >> 3) + column);
    uint8_t number = mem8(g, ram24(g, SAVED_X) + screen);
    uint16_t base = (uint16_t)(number << 9);
    uint16_t address = (uint16_t)(base + offset);
    g->v = ((~(base ^ offset) & (base ^ address)) & 0x8000u) != 0u;
    g->y = number;
    g->x = address;
    g->a = address;
}

ROUTINE(block_address_front) {
    find_address(g, FRONT_SCREEN_MAP);
}

ROUTINE(block_address_back) {
    find_address(g, BACK_SCREEN_MAP);
}

ROUTINE(block_address_front_long) {
    block_address_front(g);
}

ROUTINE(block_address_back_long) {
    block_address_back(g);
}

static void look_up_tile(Game *g, uint16_t object) {
    set_ram8(g, PROBE_X + 1u, get8(g, object, OBJ_PROBE_X) & 0x80u ? 0xFFu : 0u);
    uint32_t sum = get8(g, object, OBJ_PROBE_X) + get8(g, object, OBJ_X);
    set_ram8(g, PROBE_X, (uint8_t)sum);
    set_ram8(g, PROBE_X + 1u, (uint8_t)(get8(g, object, OBJ_X + 1u) + ram8(g, PROBE_X + 1u) + (sum >> 8)));
    set_ram8(g, PROBE_Y + 1u, get8(g, object, OBJ_PROBE_Y) & 0x80u ? 0xFFu : 0u);
    sum = get8(g, object, OBJ_PROBE_Y) + get8(g, object, OBJ_Y);
    set_ram8(g, PROBE_Y, (uint8_t)sum);
    set_ram8(g, SNAP_BASE, (uint8_t)(sum & 0xF0u));
    uint8_t high = (uint8_t)(get8(g, object, OBJ_Y + 1u) + ram8(g, PROBE_Y + 1u) + (sum >> 8));
    set_ram8(g, PROBE_Y + 1u, high);
    set_ram8(g, SNAP_BASE + 1u, high);
    set_ram8(g, TILE_X_DEPTH, (uint8_t)((ram8(g, PROBE_X) & 0x0Fu) + 1u));
    set_ram8(g, TILE_Y_DEPTH, (uint8_t)((ram8(g, PROBE_Y) & 0x0Fu) + 1u));
    bool overflow = g->v;
    block_address_front(g);
    g->y = ram16(g, WRAM_BLOCK_MAP + g->x);
    set_ram16(g, SAVED_X, ram16(g, WRAM_COLLISION_TABLE));
    set_ram16(g, SAVED_Y, ram16(g, WRAM_COLLISION_TABLE + 2u));
    g->a = mem8(g, ram24(g, SAVED_X) + g->y);
    g->v = overflow;
}

ROUTINE(probe_terrain) {
    uint16_t x = g->x;
    look_up_tile(g, g->dp);
    g->x = x;
}

ROUTINE(probe_terrain_long) {
    probe_terrain(g);
    g->y &= 0xFFu;
}

ROUTINE(probe_terrain_here) {
    uint16_t x = g->x;
    look_up_tile(g, x);
    g->x = x;
}

static void find_block_address(Game *g) {
    bool carry = g->c;
    bool zero = g->z;
    bool negative = g->n;
    bool overflow = g->v;
    block_address_front(g);
    g->c = carry;
    g->z = zero;
    g->n = negative;
    g->v = overflow;
}

static void trim_index(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(set_block) {
    find_block_address(g);
    g->a = ram16(g, BLOCK_VALUE);
    set_ram16(g, WRAM_BLOCK_MAP + g->x, g->a);
    trim_index(g);
}

ROUTINE(set_block_long) {
    set_block(g);
}

ROUTINE(next_block) {
    find_block_address(g);
    g->a = (uint16_t)(ram16(g, WRAM_BLOCK_MAP + g->x) + 1u);
    set_ram16(g, WRAM_BLOCK_MAP + g->x, g->a);
    trim_index(g);
}

ROUTINE(next_block_long) {
    next_block(g);
}

ROUTINE(get_block) {
    find_block_address(g);
    g->a = ram16(g, WRAM_BLOCK_MAP + g->x);
    trim_index(g);
}

ROUTINE(get_block_long) {
    get_block(g);
}

ROUTINE(find_block) {
    find_block_address(g);
    trim_index(g);
}

ROUTINE(find_block_long) {
    find_block(g);
}

static void push_out(Game *g) {
    if (ram8(g, WRAM_VEHICLE_ACTIVE + 0x10u) & 0x40u || ram8(g, WRAM_PLAYER_TERRAIN_OFF) != 0u || (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    g->x = WRAM_PLAYER_ACTIVE;
    check_overlap(g);
    if (!g->c) {
        return;
    }
    set_ram16(g, BLOCK_VALUE, (uint16_t)(ram16(g, WRAM_PLAYER_X) - ram16(g, WRAM_PLAYER_LAST_X)));
    uint16_t push;
    uint16_t contact;
    if (ram16(g, WORK_B) >= 8u) {
        contact = 2u;
        push = ram16(g, WORK_A);
        push = (uint16_t)((push < 8u ? push : 7u) - 1u);
        if (ram16(g, PROBE_X) & 0x8000u) {
            contact = 1u;
            push = (uint16_t)(0u - push);
        }
        g->a = (uint16_t)(push + ram16(g, WRAM_PLAYER_X));
        set_ram16(g, WRAM_PLAYER_X, g->a);
    } else {
        if (ram16(g, PROBE_Y) & 0x8000u) {
            set_obj16(g, OBJ_CONTACT, obj16(g, OBJ_CONTACT) | 1u);
            contact = 4u;
            push = ram16(g, WORK_B);
            push = (uint16_t)(0u - (uint16_t)((push < 4u ? push : 3u) - 1u));
        } else {
            contact = 8u;
            if (!(obj8(g, OBJ_CONTACT) & 0x80u) && (ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u)) {
                set_ram8(g, WRAM_PLAYER_DAMAGE, DEADLY_DAMAGE);
                g->x = contact;
                damage_player_knockback(g);
            }
            push = ram16(g, WORK_B);
            push = push < 4u ? push : 3u;
        }
        g->a = (uint16_t)(push + ram16(g, WRAM_PLAYER_Y));
        set_ram16(g, WRAM_PLAYER_Y, g->a);
    }
    g->a = contact;
    set_ram16(g, WRAM_PLAYER_CONTACT, ram16(g, WRAM_PLAYER_CONTACT) | contact);
    g->x = contact;
}

ROUTINE(push_player_out) {
    bool carry = g->c;
    bool zero = g->z;
    bool negative = g->n;
    bool overflow = g->v;
    push_out(g);
    g->c = carry;
    g->z = zero;
    g->n = negative;
    g->v = overflow;
    trim_index(g);
}

ROUTINE(carry_player) {
    set_ram16(g, WRAM_PLAYER_X, (uint16_t)(obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X) + ram16(g, WRAM_PLAYER_X)));
    g->a = (uint16_t)(obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y) + ram16(g, WRAM_PLAYER_Y));
    set_ram16(g, WRAM_PLAYER_Y, g->a);
}
