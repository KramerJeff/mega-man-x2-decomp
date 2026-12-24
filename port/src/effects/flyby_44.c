#include "common.h"

#define FLYBY_LEADER OBJ_SPAWN_FLAG

ROUTINE(flyby_44_wait_for_player) {
    if ((uint16_t)(ram16(g, WRAM_PLAYER_X) + 0x100u) >= obj16(g, OBJ_X)) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    start_anim(g, 6u);
    clear_obj_bits(g, OBJ_ATTR, 0x40u);
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
        set_slot8(g, slot, OBJ_TYPE, 0x44u);
        set_slot8(g, slot, OBJ_PARAM, 1u);
        set_slot16(g, slot, FLYBY_LEADER, g->dp);
        copy_position(g);
    }
    set_obj16(g, OBJ_X_SPEED, 0xFC00u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(flyby_44_fly) {
    move_object_x(g);
    if (obj8(g, OBJ_X + 1u) & 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(flyby_44_follow) {
    uint16_t leader = obj16(g, FLYBY_LEADER);
    g->x = leader & 0xFFu;
    g->y &= 0xFFu;
    set_obj16(g, OBJ_X, slot16(g, leader, 5u));
    set_obj16(g, OBJ_Y, slot16(g, leader, 8u));
}

ROUTINE(flyby_44_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: flyby_44_wait_for_player(g); break;
    case 2u: flyby_44_fly(g); break;
    case 4u: flyby_44_follow(g); break;
    default: break;
    }
    step_and_draw(g);
}

ROUTINE(flyby_44_start) {
    uint8_t armour = ram8(g, WRAM_ARMOUR);
    if ((armour & 0x0Fu) && (armour & 0xF0u) && ram8(g, WRAM_HEART_TANKS) != 0u) {
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 57u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 57u));
    set_obj8(g, OBJ_SPRITE_SET, 0x3Au);
    start_anim(g, 7u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj_bits(g, OBJ_ATTR, 0x40u);
        start_anim(g, 0u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    flyby_44_run(g);
}

ROUTINE(update_flyby_44) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: flyby_44_start(g); break;
    case 2u: flyby_44_run(g); break;
    case 4u: scene_actor_remove(g); break;
    default: break;
    }
}

ROUTINE(start_scene_text) {
    set_ram8(g, 0x0008u, (uint8_t)g->a);
    set_ram8(g, 0x0000u, 0x7Fu);
    set_ram8(g, 0x0002u, 0xC4u);
    set_ram8(g, 0x0004u, 0x80u);
    set_ram8(g, 0x0006u, 0x1Cu);
    open_message_window_at(g);
}

ROUTINE(check_all_hunters_beaten) {
    uint8_t beaten = ram8(g, WRAM_HUNTER_STATE) & ram8(g, WRAM_HUNTER_STATE + 1u) & ram8(g, WRAM_HUNTER_STATE + 2u);
    set_a8(g, beaten);
    g->n = (beaten & 0x80u) != 0u;
    g->z = beaten == 0u;
}

ROUTINE(opening_portrait_spawn_streak) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
        set_slot8(g, slot, OBJ_TYPE, 0x43u);
        g->y = (uint8_t)(obj8(g, OBJ_GROUP) - 0x78u) & 0x80u ? 3u : 2u;
        set_slot8(g, slot, OBJ_PARAM, (uint8_t)g->y);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(opening_portrait_spawn_glint) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
        set_slot8(g, slot, OBJ_TYPE, 0x43u);
        set_slot8(g, slot, OBJ_PARAM, 1u);
        set_slot8(g, slot, OBJ_LAYER, 0u);
        set_slot16(g, slot, OBJ_SPAWN_FLAG, g->dp);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
