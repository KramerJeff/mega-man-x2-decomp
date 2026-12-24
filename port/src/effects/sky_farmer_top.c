#include "common.h"

#define TOP_BODY 0x34u
#define TOP_SEED 0x36u
#define TOP_HOLDS_SEED 0x3Au
#define TOP_PLAYER_FACING 0x3Bu

ROUTINE(sky_farmer_top_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    start_anim(g, 2u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(sky_farmer_top_run) {
    step_and_draw(g);
}

ROUTINE(sky_farmer_top_remove) {
    remove_object(g);
}

ROUTINE(update_sky_farmer_top) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sky_farmer_top_start(g); break;
    case 2u: sky_farmer_top_run(g); break;
    case 4u: sky_farmer_top_remove(g); break;
    default: break;
    }
}

ROUTINE(sky_farmer_set_up_part) {
    uint16_t slot = g->x;
    set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
    set_slot8(g, slot, OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_slot8(g, slot, OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_slot8(g, slot, OBJ_ATTR, obj8(g, OBJ_ATTR));
}

ROUTINE(sky_farmer_check_drop) {
    g->x = obj8(g, OBJ_PARAM);
    if (g->x == 0u) {
        uint16_t apart = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
        if (apart & 0x8000u) {
            apart = (uint16_t)(0u - apart);
        }
        if (apart >= 9u) {
            return;
        }
    } else {
        set_obj8(g, TOP_PLAYER_FACING, ram8(g, WRAM_PLAYER_ATTR) & 0x40u);
        uint16_t x = obj16(g, OBJ_X);
        uint16_t player = ram16(g, WRAM_PLAYER_X);
        if (x != player) {
            g->x = obj8(g, TOP_PLAYER_FACING);
            if ((x < player) != (g->x == 0u)) {
                return;
            }
            uint16_t apart = (uint16_t)(x - player);
            if (x < player) {
                apart = (uint16_t)(0u - apart);
            }
            if (apart >= 0x49u) {
                return;
            }
        }
    }
    start_anim(g, 1u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(sky_farmer_release_seed) {
    if (obj8(g, TOP_HOLDS_SEED) == 0u) {
        return;
    }
    uint16_t seed = obj16(g, TOP_SEED);
    set_slot8(g, seed, 2u, 2u);
    set_slot8(g, seed, 3u, 0u);
    g->x = seed & 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, TOP_HOLDS_SEED, 0u);
}

ROUTINE(sky_farmer_check_seed) {
    if (obj8(g, TOP_HOLDS_SEED) == 0u) {
        return;
    }
    uint16_t seed = obj16(g, TOP_SEED);
    if (slot8(g, seed, 0u) == 0u || slot8(g, seed, 0x0Au) != 0x24u) {
        set_obj8(g, TOP_HOLDS_SEED, 0u);
    }
    g->x = seed & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sky_farmer_top_take_hits) {
    set_obj8(g, OBJ_HITBOX, 0x1Du);
    set_obj8(g, OBJ_HITBOX + 1u, 0xC9u);
    set_obj8(g, OBJ_HEALTH, 1u);
    take_shot_hits(g);
    if (g->z) {
        return;
    }
    spawn_explosion(g);
    set_a8(g, 0x58u);
    spawn_fragment_2b(g);
    uint16_t body = obj16(g, TOP_BODY);
    set_slot8(g, body, 1u, 4u);
    set_slot8(g, body, 2u, 0u);
    g->x = body & 0xFFu;
    g->y &= 0xFFu;
    sky_farmer_release_seed(g);
    set_obj8(g, OBJ_STATE, 6u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(sky_farmer_check_garden_edge) {
    uint16_t x = obj16(g, OBJ_X);
    g->c = x < 0x0B88u || x >= 0x12F0u;
}
