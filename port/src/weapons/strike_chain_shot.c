#include "chain.h"

#define OBJ_MUZZLE_WORD 0x39u
#define ITEM_LIST 0x1518u
#define ITEM_SIZE 0x30u
#define ITEM_LIST_END 0x1818u
#define NO_CHAIN 0xFFFFu

static uint32_t link_x(uint32_t number) {
    return WRAM_SHOT_BUFFERS + 2u + number * 2u;
}

static uint16_t halfway(uint16_t first, uint16_t second) {
    return (uint16_t)((uint16_t)(first + second) >> 1);
}

static uint16_t muzzle_offset_y(const Game *g, uint32_t index) {
    return (uint16_t)(int16_t)(int8_t)rom8(g, MUZZLE_Y + index);
}

ROUTINE(strike_chain_muzzle_x) {
    g->x = ram8(g, WRAM_PLAYER_MUZZLE);
    uint16_t offset = rom8(g, MUZZLE_X + g->x);
    set_ram16(g, SCRATCH_AMOUNT, offset);
    if ((obj8(g, OBJ_START_FACING) & FACING_RIGHT) == 0u) {
        offset = (uint16_t)(0u - offset);
    }
    g->a = (uint16_t)(offset + ram16(g, WRAM_PLAYER_X));
}

ROUTINE(strike_chain_place_links) {
    strike_chain_muzzle_x(g);
    uint16_t muzzle = g->a;
    uint16_t hook = obj16(g, OBJ_X);
    set_obj16(g, OBJ_MUZZLE_WORD, muzzle);
    uint16_t middle = halfway(muzzle, hook);
    uint16_t outer = halfway(middle, hook);
    uint16_t near_muzzle = halfway(middle, muzzle);
    set_ram16(g, link_x(0u), muzzle);
    set_ram16(g, link_x(4u), middle);
    set_ram16(g, link_x(6u), outer);
    set_ram16(g, link_x(7u), halfway(outer, hook));
    set_ram16(g, link_x(5u), halfway(middle, outer));
    set_ram16(g, link_x(2u), near_muzzle);
    set_ram16(g, link_x(1u), halfway(near_muzzle, muzzle));
    set_ram16(g, link_x(3u), halfway(middle, near_muzzle));
    set_ram16(g, link_x(8u), hook);
    if (ram16(g, WRAM_SHOT_BUFFERS) != NO_CHAIN) {
        set_ram16(g, WRAM_SHOT_BUFFERS, obj16(g, OBJ_Y));
    }
}

ROUTINE(strike_chain_clear_links) {
    set_ram16(g, WRAM_SHOT_BUFFERS, NO_CHAIN);
}

ROUTINE(strike_chain_player_arrived) {
    strike_chain_muzzle_x(g);
    set_ram16(g, SCRATCH_AMOUNT, g->a);
    bool behind = (uint16_t)(g->a - obj16(g, OBJ_X)) >= 0x8000u;
    bool arrived = obj16(g, OBJ_X_SPEED) >= 0x8000u ? behind : !behind;
    if (arrived) {
        strike_chain_clear_links(g);
    }
    g->z = !arrived;
}

ROUTINE(strike_chain_hook_returned) {
    strike_chain_muzzle_x(g);
    set_ram16(g, SCRATCH_AMOUNT, g->a);
    bool behind = (uint16_t)(g->a - obj16(g, OBJ_X)) >= 0x8000u;
    bool returned = obj16(g, OBJ_X_SPEED) >= 0x8000u ? !behind : behind;
    if (returned) {
        strike_chain_clear_links(g);
    }
    g->z = !returned;
}

ROUTINE(strike_chain_pull_blocked) {
    uint16_t limit = obj8(g, OBJ_TYPE) == 0x0Cu ? 0x0040u : 0x0080u;
    set_ram16(g, SCRATCH_AMOUNT, limit);
    uint16_t distance = (uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    if (distance >= 0x8000u) {
        distance = (uint16_t)(0u - distance);
    }
    if ((uint16_t)(distance - 0x000Cu) >= 0x8000u || (uint16_t)(distance - limit) < 0x8000u) {
        g->z = false;
        return;
    }
    uint8_t side = obj8(g, OBJ_X_SPEED + 1u) >= 0x80u ? 2u : 1u;
    g->z = (ram8(g, WRAM_PLAYER_SOLID_SIDES) & side) == 0u;
}

ROUTINE(strike_chain_must_stop) {
    switch (ram8(g, WRAM_PLAYER_SUB_STATE)) {
    case 0x0Cu:
    case 0x0Eu:
    case 0x16u:
    case 0x1Au:
    case 0x1Cu:
    case 0x24u:
    case 0x2Cu:
    case 0x30u:
        g->z = false;
        break;
    default:
        g->z = (ram8(g, WRAM_PLAYER_ATTR) & FACING_RIGHT) == obj8(g, OBJ_START_FACING);
        break;
    }
}

ROUTINE(strike_chain_move_with_player) {
    uint16_t moved = (uint16_t)(ram16(g, WRAM_PLAYER_X) - ram16(g, WRAM_PLAYER_LAST_X) + obj16(g, OBJ_X));
    set_obj16(g, OBJ_X, moved);
    uint16_t distance = (uint16_t)(moved - obj16(g, OBJ_LAST_X));
    bool backwards = distance >= 0x8000u;
    if (backwards) {
        distance = (uint16_t)(0u - distance);
    }
    if (distance >= 0x000Cu) {
        uint16_t limited = backwards ? (uint16_t)-12 : 12u;
        set_obj16(g, OBJ_X, (uint16_t)(limited + obj16(g, OBJ_LAST_X)));
    }
}

ROUTINE(strike_chain_set_height) {
    g->x = ram8(g, WRAM_PLAYER_MUZZLE);
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) + muzzle_offset_y(g, g->x)));
}

ROUTINE(move_shot_to_player_muzzle) {
    g->x = ram8(g, WRAM_PLAYER_MUZZLE);
    uint16_t across = rom8(g, MUZZLE_X + g->x);
    if (!faces_right(g)) {
        across = (uint16_t)(0u - across);
    }
    set_obj16(g, OBJ_X, (uint16_t)(across + ram16(g, WRAM_PLAYER_X)));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) + muzzle_offset_y(g, g->x)));
}

ROUTINE(strike_chain_spawn_links) {
    spawn_links(g, 0u);
}

ROUTINE(check_item_can_be_pulled) {
    uint8_t type = ram8(g, g->x + OBJ_TYPE);
    set_a8(g, type);
    g->z = type == 1u || type == 2u || type == 4u;
}

ROUTINE(strike_chain_find_item) {
    for (g->x = ITEM_LIST; g->x < ITEM_LIST_END; g->x = (uint16_t)(g->x + ITEM_SIZE)) {
        if (ram8(g, g->x) == 0u) {
            continue;
        }
        check_item_can_be_pulled(g);
        if (!g->z) {
            continue;
        }
        check_overlap(g);
        if (g->c) {
            set_obj16(g, OBJ_HELD_ITEM, g->x);
            set_ram8(g, g->x + OBJ_WEAKNESS, 1u);
            g->x &= 0xFFu;
            g->z = false;
            return;
        }
    }
    g->x &= 0xFFu;
    g->z = true;
}

ROUTINE(strike_chain_start) {
    if (obj8(g, OBJ_PARAM) != 0u) {
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
        set_ram16(g, SCRATCH_AMOUNT, rom16(g, STRIKE_CHAIN_START_DATA));
        armour_halve_damage(g);
        set_ram16(g, CHAIN_ENERGY, (uint16_t)((ram16(g, CHAIN_ENERGY) + ram16(g, SCRATCH_AMOUNT)) | ENERGY_CHANGED));
        remove_enemy(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    play_sound_centred(g, 0x46u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_TILE_BASE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    uint8_t attr = (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u);
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, OBJ_START_FACING, attr & FACING_RIGHT);
    move_shot_to_muzzle_long(g);
    set_obj16(g, OBJ_HELD_ITEM, 0u);
    set_speed_by_facing(g, 0x0400u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_hitbox(g, STRIKE_CHAIN_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)STRIKE_CHAIN_START_TILE_SET);
    set_ram16(g, WRAM_SHOT_BUFFERS, obj16(g, OBJ_Y));
    set_obj8(g, OBJ_SPRITE_SET, 0x47u);
    start_anim(g, 0x00u);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(strike_chain_open) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
            stop_in_wall(g);
            return;
        }
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_REACH_TIMER, 0x10u);
        move_shot_to_player_muzzle(g);
        strike_chain_spawn_links(g);
        strike_chain_place_links(g);
        start_anim(g, 0x03u);
    }
    step_anim(g);
}

ROUTINE(strike_chain_extend) {
    strike_chain_find_item(g);
    if (!g->z) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        negate_obj16(g, OBJ_X_SPEED);
        return;
    }
    if (hits_grabbable_wall(g)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        start_anim(g, 0x02u);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) != 0u) {
        turn_back(g);
        return;
    }
    add_obj8(g, OBJ_REACH_TIMER, -1);
    if (obj8(g, OBJ_REACH_TIMER) == 0u || (ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x40u) == 0u) {
        turn_back(g);
        return;
    }
    move_object_x(g);
    step_anim(g);
    collide_terrain(g);
}

ROUTINE(strike_chain_retract) {
    strike_chain_find_item(g);
    if (!g->z) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        return;
    }
    reel_in(g);
}

ROUTINE(strike_chain_pull_player) {
    pull_player_along(g);
}

ROUTINE(strike_chain_bring_item) {
    bring_item_along(g);
}

ROUTINE(strike_chain_run) {
    strike_chain_must_stop(g);
    if (!g->z) {
        stop_chain_if_needed(g);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: strike_chain_open(g); break;
    case 2u: strike_chain_extend(g); break;
    case 4u: strike_chain_retract(g); break;
    case 6u: strike_chain_pull_player(g); break;
    case 8u: strike_chain_bring_item(g); break;
    default: break;
    }
    if (obj8(g, OBJ_SUB_STATE) != 6u) {
        strike_chain_move_with_player(g);
        strike_chain_set_height(g);
    }
    strike_chain_place_links(g);
    draw_on_screen(g);
}

static void pay_for_hit(Game *g) {
    drain_chain_energy(g, 0x0080u);
    strike_chain_must_stop(g);
    if (!g->z) {
        stop_chain_if_needed(g);
    }
}

ROUTINE(strike_chain_pierce) {
    set_obj8(g, OBJ_STATE, 2u);
    pay_for_hit(g);
}

ROUTINE(strike_chain_hit) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    pay_for_hit(g);
}

ROUTINE(strike_chain_remove) {
    strike_chain_clear_links(g);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0u);
    release_held_item(g);
    remove_enemy(g);
}

ROUTINE(update_strike_chain_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: strike_chain_start(g); break;
    case 0x02u: strike_chain_run(g); break;
    case 0x04u:
    case 0x08u: strike_chain_hit(g); break;
    case 0x06u: strike_chain_pierce(g); break;
    case 0x0Au: strike_chain_remove(g); break;
    default: break;
    }
}
