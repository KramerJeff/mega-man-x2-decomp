#include "pickup.h"

#define SUB_TANK_FULL 0x8Eu

ROUTINE(update_health_item) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: health_item_start(g); break;
    case 2u: health_item_run(g); break;
    case 4u: health_item_remove(g); break;
    default: break;
    }
    item_set_pickup_box(g);
}

ROUTINE(health_item_start) {
    start_dropped_item(g, 4u);
    set_obj16(g, OBJ_HITBOX, (obj8(g, OBJ_PARAM) & 0x7Fu) != 0u ? (uint16_t)ITEM_SET_PICKUP_BOX_HITBOX : (uint16_t)ITEM_SET_PICKUP_BOX_DATA);
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x12u);
    start_anim(g, (uint8_t)((obj8(g, OBJ_PARAM) & 0x7Fu) + 1u));
}

ROUTINE(health_item_run) {
    if (is_dropped_item_gone(g)) {
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: health_item_pop_up(g); break;
    case 2u: health_item_fall(g); break;
    case 4u: health_item_rest(g); break;
    case 6u: health_item_collect(g); break;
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
    health_item_collect(g);
    return true;
}

ROUTINE(health_item_pop_up) {
    if (begin_pop_up(g, dropped_pop_speed(g))) {
        return;
    }
    if (is_still_rising(g)) {
        item_collide_terrain(g);
        collect_if_touched(g);
    }
}

ROUTINE(health_item_fall) {
    if (has_touched_floor(g)) {
        set_obj8(g, OBJ_STEP, 0u);
        start_life_timer(g);
    }
    fall_faster(g);
    draw_while_it_lasts(g);
    item_collide_terrain(g);
    collect_if_touched(g);
}

ROUTINE(health_item_rest) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        start_anim(g, (uint8_t)((obj8(g, OBJ_PARAM) & 0x7Fu) + 2u));
    }
    if (is_on_floor(g) && age_on_floor(g, (obj8(g, OBJ_PARAM) & 0x80u) != 0u) && !collect_if_touched(g)) {
        step_anim(g);
    }
}

ROUTINE(health_item_collect) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: health_item_collect_begin(g); break;
    case 2u: health_item_refill(g); break;
    case 4u: health_item_collect_end(g); break;
    case 6u: health_item_second_sound(g); break;
    default: break;
    }
}

static void fill_sub_tanks(Game *g) {
    bool large = (obj8(g, OBJ_PARAM) & 0x7Fu) == 0u;
    for (uint32_t i = 0u; i < 4u; i++) {
        uint8_t tank = ram8(g, WRAM_SUB_TANKS + i);
        if ((tank & 0x80u) == 0u || tank >= SUB_TANK_FULL) {
            continue;
        }
        play_sound_centred(g, 0x16u);
        tank++;
        set_ram8(g, WRAM_SUB_TANKS + i, tank);
        if (tank != SUB_TANK_FULL) {
            if (!large) {
                break;
            }
            tank++;
            set_ram8(g, WRAM_SUB_TANKS + i, tank);
            if (tank != SUB_TANK_FULL) {
                set_obj8(g, OBJ_STEP, 6u);
                set_obj8(g, ITEM_LIFE, 4u);
                return;
            }
        }
        play_sound_centred(g, 0x17u);
        break;
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(health_item_collect_begin) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == ram8(g, WRAM_MAX_HEALTH)) {
        fill_sub_tanks(g);
        return;
    }
    set_obj8(g, OBJ_STEP, 2u);
    start_collecting(g);
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    set_obj8(g, ITEM_LIFE, 4u);
    set_obj8(g, ITEM_AMOUNT, (obj8(g, OBJ_PARAM) & 0x7Fu) != 0u ? 2u : 8u);
    player_hold_for_scene(g);
}

ROUTINE(health_item_refill) {
    if (!is_player_alive(g)) {
        set_obj8(g, OBJ_STEP, 4u);
        return;
    }
    add_obj8(g, ITEM_LIFE, -1);
    if (obj8(g, ITEM_LIFE) != 0u) {
        return;
    }
    set_obj8(g, ITEM_LIFE, 4u);
    uint8_t health = (uint8_t)((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) + 1u);
    if (health >= ram8(g, WRAM_MAX_HEALTH)) {
        set_obj8(g, OBJ_STEP, 4u);
        health = ram8(g, WRAM_MAX_HEALTH);
    }
    set_ram8(g, WRAM_PLAYER_HEALTH, health | 0x80u);
    play_sound_centred(g, 0x15u);
    add_obj8(g, ITEM_AMOUNT, -1);
    if (obj8(g, ITEM_AMOUNT) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(health_item_collect_end) {
    freeze_world(g, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    stop_collecting(g);
}

ROUTINE(health_item_second_sound) {
    add_obj8(g, ITEM_LIFE, -1);
    if (obj8(g, ITEM_LIFE) == 0u) {
        play_sound_centred(g, 0x16u);
        health_item_remove(g);
    }
}

ROUTINE(health_item_remove) {
    remove_object(g);
}
