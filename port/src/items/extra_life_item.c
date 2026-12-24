#include "pickup.h"

ROUTINE(update_extra_life_item) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: extra_life_start(g); break;
    case 2u: extra_life_run(g); break;
    case 4u: extra_life_remove(g); break;
    default: break;
    }
    extra_life_set_pickup_box(g);
}

ROUTINE(extra_life_start) {
    start_dropped_item(g, 2u);
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x11u);
    start_anim(g, 0u);
}

ROUTINE(extra_life_run) {
    if (is_dropped_item_gone(g)) {
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: extra_life_pop_up(g); break;
    case 2u: extra_life_fall(g); break;
    case 4u: extra_life_rest(g); break;
    default: break;
    }
}

static void gain_life(Game *g) {
    uint8_t lives = ram8(g, WRAM_LIVES);
    if (lives > 9u) {
        set_ram8(g, WRAM_LIVES, 9u);
    } else if (lives != 9u) {
        play_sound_centred(g, 0x1Au);
        add_ram8(g, WRAM_LIVES, 1);
    }
    set_obj8(g, OBJ_STATE, 4u);
}

static void take_or_animate(Game *g) {
    if (is_player_alive(g)) {
        g->x = ITEM_PLAYER;
        check_overlap(g);
        if (g->c) {
            gain_life(g);
            return;
        }
    }
    step_anim(g);
}

ROUTINE(extra_life_pop_up) {
    if (begin_pop_up(g, dropped_pop_speed(g))) {
        return;
    }
    if (is_still_rising(g)) {
        item_collide_terrain(g);
        take_or_animate(g);
    }
}

ROUTINE(extra_life_fall) {
    if (has_touched_floor(g)) {
        start_life_timer(g);
    }
    fall_faster(g);
    draw_while_it_lasts(g);
    item_collide_terrain(g);
    take_or_animate(g);
}

ROUTINE(extra_life_rest) {
    if (is_on_floor(g) && age_on_floor(g, (obj8(g, OBJ_PARAM) & 0x80u) != 0u)) {
        take_or_animate(g);
    }
}

ROUTINE(extra_life_remove) {
    remove_object(g);
}

ROUTINE(extra_life_set_pickup_box) {
    set_obj16(g, OBJ_HITBOX, obj8(g, ITEM_HELD) != 0u ? (uint16_t)ITEM_SET_PICKUP_BOX_HITBOX_2 : (uint16_t)EXTRA_LIFE_SET_PICKUP_BOX_HITBOX);
}
