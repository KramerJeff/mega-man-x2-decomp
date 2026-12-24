#include "pickup.h"

#define CX4_SPRITE_FLAGS 0x6003u

ROUTINE(update_heart_tank_item) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: heart_tank_start(g); break;
    case 2u: heart_tank_run(g); break;
    case 4u: heart_tank_remove(g); break;
    default: break;
    }
}

ROUTINE(heart_tank_start) {
    if ((obj8(g, OBJ_PARAM) & ram8(g, WRAM_HEART_TANKS)) != 0u) {
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, ITEM_HELD, 0u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 54u));
    uint8_t look = rom8(g, HEART_TANK_START_LOOK + ram8(g, WRAM_STAGE));
    uint8_t attr = (uint8_t)(ram8(g, WRAM_SPRITE_SET_ATTR + 54u) | look);
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, attr);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HEART_TANK_START_HITBOX);
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x38u);
    start_anim(g, 0u);
}

ROUTINE(heart_tank_run) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    heart_tank_set_pickup_box(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: heart_tank_pop_up(g); break;
    case 2u: heart_tank_fall(g); break;
    case 4u: heart_tank_rest(g); break;
    case 6u: heart_tank_collect(g); break;
    default: break;
    }
}

static bool collect_if_touched(Game *g) {
    check_player_takes_item(g);
    if (g->z) {
        return false;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 6u);
    heart_tank_collect(g);
    return true;
}

ROUTINE(heart_tank_pop_up) {
    if (begin_pop_up(g, 0u)) {
        return;
    }
    if (is_still_rising(g)) {
        item_collide_terrain(g);
        collect_if_touched(g);
    }
}

ROUTINE(heart_tank_fall) {
    has_touched_floor(g);
    fall_faster(g);
    draw_on_screen(g);
    item_collide_terrain(g);
    if (!collect_if_touched(g)) {
        step_anim(g);
    }
}

ROUTINE(heart_tank_rest) {
    if (!is_on_floor(g)) {
        return;
    }
    draw_on_screen(g);
    if (!collect_if_touched(g)) {
        step_anim(g);
    }
}

ROUTINE(heart_tank_collect) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: heart_tank_collect_begin(g); break;
    case 2u: heart_tank_collect_wait(g); break;
    case 4u: heart_tank_grow_health(g); break;
    case 6u: heart_tank_collect_end(g); break;
    default: break;
    }
}

ROUTINE(heart_tank_collect_begin) {
    if (is_player_alive(g)) {
        set_ram8(g, WRAM_HEART_TANKS, ram8(g, WRAM_HEART_TANKS) | obj8(g, OBJ_PARAM));
        if (ram8(g, WRAM_MAX_HEALTH) < 0x20u) {
            set_obj8(g, OBJ_STEP, 2u);
            start_collecting(g);
            set_obj8(g, ITEM_LIFE, 4u);
            player_hold_for_scene(g);
            set_obj8(g, ITEM_AMOUNT, 0x50u);
            play_sound_centred(g, 0x19u);
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(heart_tank_collect_wait) {
    add_obj8(g, ITEM_AMOUNT, -1);
    if (obj8(g, ITEM_AMOUNT) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, ITEM_AMOUNT, 2u);
    }
}

static void grow_one_step(Game *g) {
    if (!is_player_alive(g)) {
        set_obj8(g, OBJ_STEP, 6u);
        return;
    }
    add_obj8(g, ITEM_LIFE, -1);
    if (obj8(g, ITEM_LIFE) != 0u) {
        return;
    }
    set_obj8(g, ITEM_LIFE, 4u);
    uint8_t most = (uint8_t)(ram8(g, WRAM_MAX_HEALTH) + 1u);
    if (most >= 0x20u) {
        set_obj8(g, OBJ_STEP, 6u);
        most = 0x20u;
    }
    set_ram8(g, WRAM_MAX_HEALTH, most);
    add_ram8(g, WRAM_PLAYER_HEALTH, 1);
    set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_HEALTH) | 0x80u);
    play_sound_centred(g, 0x15u);
    add_obj8(g, ITEM_AMOUNT, -1);
    if (obj8(g, ITEM_AMOUNT) == 0u) {
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(heart_tank_grow_health) {
    grow_one_step(g);
    for (int i = 0x18; i >= 0; i -= 4) {
        uint32_t at = CX4_SPRITE_FLAGS + (uint32_t)i;
        reg_write8(g, at, reg_read8(g, at) ^ 0x04u);
    }
}

ROUTINE(heart_tank_collect_end) {
    freeze_world(g, 0u);
    stop_collecting(g);
    for (int i = 0x18; i >= 0; i -= 4) {
        reg_write8(g, CX4_SPRITE_FLAGS + (uint32_t)i, 0x34u);
    }
}

ROUTINE(heart_tank_remove) {
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    remove_object(g);
}

ROUTINE(heart_tank_set_pickup_box) {
    set_obj16(g, OBJ_HITBOX, obj8(g, ITEM_HELD) != 0u ? (uint16_t)ITEM_SET_PICKUP_BOX_HITBOX_2 : (uint16_t)HEART_TANK_START_HITBOX);
}
