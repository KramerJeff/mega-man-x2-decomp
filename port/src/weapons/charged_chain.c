#include "chain.h"

#define OBJ_KEPT_SUB_STATE 0x3Fu

ROUTINE(charged_chain_spawn_links) {
    spawn_links(g, 0x80u);
}

ROUTINE(charged_chain_start) {
    if (obj8(g, OBJ_PARAM) != 0u) {
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
        add_ram16(g, CHAIN_ENERGY, rom16(g, STRIKE_CHAIN_START_DATA));
        remove_enemy(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_KEPT_SUB_STATE, 0u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_TILE_BASE, 2u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    uint8_t attr = (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u);
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, OBJ_START_FACING, attr & FACING_RIGHT);
    move_shot_to_muzzle_long(g);
    set_obj16(g, OBJ_HELD_ITEM, 0u);
    set_speed_by_facing(g, 0x0600u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_hitbox(g, CHARGED_CHAIN_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)STRIKE_CHAIN_START_TILE_SET);
    set_ram16(g, WRAM_SHOT_BUFFERS, obj16(g, OBJ_Y));
    set_obj8(g, OBJ_SPRITE_SET, 0x47u);
    start_anim(g, 0x06u);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(charged_chain_open) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
            stop_in_wall(g);
            return;
        }
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_REACH_TIMER, 0x12u);
        move_shot_to_player_muzzle(g);
        charged_chain_spawn_links(g);
        strike_chain_place_links(g);
        start_anim(g, 0x07u);
    }
    step_anim(g);
    move_shot_to_muzzle_long(g);
}

ROUTINE(charged_chain_extend) {
    if (hits_grabbable_wall(g)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        start_anim(g, 0x09u);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) != 0u) {
        turn_back(g);
        return;
    }
    add_obj8(g, OBJ_REACH_TIMER, -1);
    if (obj8(g, OBJ_REACH_TIMER) == 0u) {
        turn_back(g);
        return;
    }
    move_object_x(g);
    step_anim(g);
    collide_terrain(g);
}

ROUTINE(charged_chain_retract) {
    strike_chain_find_item(g);
    if (!g->z) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        return;
    }
    reel_in(g);
}

ROUTINE(charged_chain_pull_player) {
    pull_player_along(g);
}

ROUTINE(charged_chain_bring_item) {
    bring_item_along(g);
}

ROUTINE(charged_chain_run) {
    strike_chain_must_stop(g);
    if (!g->z) {
        stop_chain_if_needed(g);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: charged_chain_open(g); break;
    case 2u: charged_chain_extend(g); break;
    case 4u: charged_chain_retract(g); break;
    case 6u: charged_chain_pull_player(g); break;
    case 8u: charged_chain_bring_item(g); break;
    default: break;
    }
    set_obj8(g, OBJ_KEPT_SUB_STATE, obj8(g, OBJ_SUB_STATE));
    if (obj8(g, OBJ_SUB_STATE) != 6u) {
        strike_chain_move_with_player(g);
        strike_chain_set_height(g);
    }
    strike_chain_place_links(g);
    draw_on_screen(g);
}

ROUTINE(charged_chain_use_energy) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_KEPT_SUB_STATE));
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    drain_chain_energy(g, 0x0010u);
    charged_chain_run(g);
}

ROUTINE(charged_chain_hit) {
    set_a8(g, 0x07u);
    drop_random_item(g);
    charged_chain_use_energy(g);
}

ROUTINE(charged_chain_remove) {
    strike_chain_clear_links(g);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0u);
    release_held_item(g);
    remove_enemy(g);
}

ROUTINE(update_charged_chain) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: charged_chain_start(g); break;
    case 0x02u: charged_chain_run(g); break;
    case 0x04u:
    case 0x08u: charged_chain_use_energy(g); break;
    case 0x06u: charged_chain_hit(g); break;
    case 0x0Au: charged_chain_remove(g); break;
    default: break;
    }
}
