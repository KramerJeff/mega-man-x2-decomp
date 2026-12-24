#include "pickup.h"

ROUTINE(update_sub_tank_item) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: sub_tank_start(g); break;
    case 2u: sub_tank_run(g); break;
    case 4u: sub_tank_remove(g); break;
    default: break;
    }
    sub_tank_set_pickup_box(g);
}

ROUTINE(sub_tank_start) {
    if ((ram8(g, WRAM_ARMOUR) & obj8(g, OBJ_PARAM)) != 0u) {
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, ITEM_HELD, 0u);
    set_obj8(g, ITEM_LIFE, 0xFFu);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 140u));
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | 0x04u));
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | (ram8(g, WRAM_SPRITE_SET_ATTR + 140u) & 0x01u));
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x96u);
    start_anim(g, 0u);
}

ROUTINE(sub_tank_run) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: sub_tank_pop_up(g); break;
    case 2u: sub_tank_fall(g); break;
    case 4u: sub_tank_rest(g); break;
    case 6u: sub_tank_collect(g); break;
    default: break;
    }
}

static void take_and_animate(Game *g) {
    check_player_takes_item(g);
    if (!g->z) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, WRAM_PAUSE_OFF, 6u);
    }
    step_anim(g);
}

ROUTINE(sub_tank_pop_up) {
    if (begin_pop_up(g, 0u)) {
        return;
    }
    if (is_still_rising(g)) {
        item_collide_terrain(g);
        take_and_animate(g);
    }
}

ROUTINE(sub_tank_fall) {
    if (has_touched_floor(g)) {
        start_life_timer(g);
    }
    fall_faster(g);
    draw_while_it_lasts(g);
    item_collide_terrain(g);
    take_and_animate(g);
}

ROUTINE(sub_tank_rest) {
    if (is_on_floor(g) && age_on_floor(g, obj8(g, OBJ_PARAM) != 0u)) {
        take_and_animate(g);
    }
}

ROUTINE(sub_tank_collect) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: sub_tank_collect_begin(g); break;
    case 2u: sub_tank_collect_wait(g); break;
    case 4u: sub_tank_collect_end(g); break;
    default: break;
    }
}

ROUTINE(sub_tank_collect_begin) {
    if (is_player_alive(g)) {
        for (uint32_t i = 0u; i < 4u; i++) {
            if ((ram8(g, WRAM_SUB_TANKS + i) & 0x80u) != 0u) {
                continue;
            }
            set_ram8(g, WRAM_SUB_TANKS + i, 0x80u);
            set_ram8(g, WRAM_ARMOUR, ram8(g, WRAM_ARMOUR) | obj8(g, OBJ_PARAM));
            set_obj8(g, OBJ_STEP, 2u);
            start_collecting(g);
            player_hold_for_scene(g);
            set_obj8(g, ITEM_AMOUNT, 0x50u);
            play_sound_centred(g, 0x19u);
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(sub_tank_collect_wait) {
    add_obj8(g, ITEM_AMOUNT, -1);
    if (obj8(g, ITEM_AMOUNT) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(sub_tank_collect_end) {
    freeze_world(g, 0u);
    stop_collecting(g);
}

ROUTINE(sub_tank_remove) {
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    remove_object(g);
}

ROUTINE(sub_tank_set_pickup_box) {
    set_obj16(g, OBJ_HITBOX, obj8(g, ITEM_HELD) != 0u ? (uint16_t)ITEM_SET_PICKUP_BOX_HITBOX_2 : (uint16_t)SUB_TANK_SET_PICKUP_BOX_HITBOX);
}
