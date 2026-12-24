#include "common.h"

#define GUNS_OWNER OBJ_SPAWN_FLAG
#define GUNS_SHOWN_FRAME OBJ_X_ACCEL
#define GUNS_FACING_RIGHT OBJ_GROUP
#define OWNER_TYPE 0x47u

ROUTINE(road_rider_guns_check_owner) {
    g->z = slot8(g, g->x, 0u) != 0u && slot8(g, g->x, 0x0Au) == OWNER_TYPE;
}

ROUTINE(road_rider_guns_match_frame) {
    uint8_t frame = slot8(g, g->x, 0x17u) & 0x7Fu;
    set_a8(g, frame);
    if (frame == obj8(g, GUNS_SHOWN_FRAME)) {
        return;
    }
    set_obj8(g, GUNS_SHOWN_FRAME, frame);
    g->y = frame;
    uint8_t group = table8(g, ROAD_RIDER_GUNS_MATCH_FRAME_GROUP, frame);
    set_obj8(g, GUNS_FACING_RIGHT, group);
    start_anim(g, group);
}

ROUTINE(road_rider_guns_choose_side) {
    if (ram8(g, WRAM_FRAME_COUNTER) & 0x3Fu) {
        return;
    }
    uint8_t side = ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X) ? 0x40u : 0u;
    g->y = (side ^ obj8(g, OBJ_ATTR)) & 0x40u ? 4u : 2u;
    g->x = ram16(g, WRAM_PLAYER_X) & 0xFFu;
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->y);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(spawn_road_rider_gun_shot) {
    set_ram8(g, 0x0000u, (uint8_t)g->a);
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        count_slot(g, slot, 0x1Eu);
        set_slot8(g, slot, OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_slot8(g, slot, OBJ_PARAM, ram8(g, 0x0000u));
        copy_position(g);
    }
    narrow_index(g);
}

static void finish_volley(Game *g) {
    g->x = obj8(g, OBJ_FRAME_FLAGS);
    if (g->x & 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    step_anim(g);
}

ROUTINE(road_rider_guns_fire_first) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        g->x = obj8(g, GUNS_FACING_RIGHT);
        start_anim(g, g->x != 0u ? 0x0Au : 0x06u);
        set_a8(g, 0u);
        spawn_road_rider_gun_shot(g);
    }
    finish_volley(g);
}

ROUTINE(road_rider_guns_fire_second) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        finish_volley(g);
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    g->x = obj8(g, GUNS_FACING_RIGHT);
    start_anim(g, g->x != 0u ? 0x0Cu : 0x08u);
    set_a8(g, 1u);
    spawn_road_rider_gun_shot(g);
}

ROUTINE(road_rider_guns_idle) {
    (void)g;
}

ROUTINE(road_rider_guns_run) {
    uint16_t owner = obj16(g, GUNS_OWNER);
    g->x = owner;
    set_obj16(g, OBJ_X, slot16(g, owner, 5u));
    set_obj16(g, OBJ_Y, (uint16_t)(slot16(g, owner, 8u) - 12u));
    set_ram8(g, 0x0000u, slot8(g, owner, 0x11u) & 0x40u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | ram8(g, 0x0000u)));
    road_rider_guns_check_owner(g);
    if (!g->z) {
        remove_object(g);
        return;
    }
    if (!(slot8(g, owner, 0x27u) & 0x7Fu)) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    road_rider_guns_match_frame(g);
    narrow_index(g);
    road_rider_guns_choose_side(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: road_rider_guns_idle(g); break;
    case 2u: road_rider_guns_fire_first(g); break;
    case 4u: road_rider_guns_fire_second(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(road_rider_guns_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, GUNS_SHOWN_FRAME, 0xFFu);
    set_obj8(g, OBJ_SPRITE_SET, 0x78u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 122u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 122u));
    road_rider_guns_run(g);
}

ROUTINE(road_rider_guns_remove) {
    remove_object(g);
}

ROUTINE(update_road_rider_guns) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: road_rider_guns_start(g); break;
    case 2u: road_rider_guns_run(g); break;
    case 4u: road_rider_guns_remove(g); break;
    default: break;
    }
}
