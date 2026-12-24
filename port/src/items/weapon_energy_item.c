#include "pickup.h"

#define ENERGY_FULL 0x1C00u
#define WEAPON_ENERGY (WRAM_SUB_TANKS + 2u)

ROUTINE(update_weapon_energy_item) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: weapon_energy_start(g); break;
    case 2u: weapon_energy_run(g); break;
    case 4u: weapon_energy_remove(g); break;
    default: break;
    }
    item_set_pickup_box(g);
}

ROUTINE(weapon_energy_start) {
    start_dropped_item(g, 4u);
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x07u);
    start_anim(g, (uint8_t)((obj8(g, OBJ_PARAM) & 0x7Fu) + 1u));
}

ROUTINE(weapon_energy_run) {
    if (is_dropped_item_gone(g)) {
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: weapon_energy_pop_up(g); break;
    case 2u: weapon_energy_fall(g); break;
    case 4u: weapon_energy_rest(g); break;
    case 6u: weapon_energy_collect(g); break;
    default: break;
    }
}

static void collect_or_animate(Game *g) {
    check_player_takes_item(g);
    if (g->z) {
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    weapon_energy_collect(g);
}

ROUTINE(weapon_energy_pop_up) {
    if (begin_pop_up(g, dropped_pop_speed(g))) {
        return;
    }
    if (is_still_rising(g)) {
        item_collide_terrain(g);
        collect_or_animate(g);
    }
}

ROUTINE(weapon_energy_fall) {
    if (has_touched_floor(g)) {
        start_life_timer(g);
    }
    fall_faster(g);
    draw_while_it_lasts(g);
    item_collide_terrain(g);
    collect_or_animate(g);
}

ROUTINE(weapon_energy_rest) {
    if (is_on_floor(g) && age_on_floor(g, (obj8(g, OBJ_PARAM) & 0x80u) != 0u)) {
        collect_or_animate(g);
    }
}

ROUTINE(weapon_energy_collect) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: weapon_energy_collect_begin(g); break;
    case 2u: weapon_energy_refill(g); break;
    case 4u: weapon_energy_collect_end(g); break;
    default: break;
    }
}

ROUTINE(weapon_energy_collect_begin) {
    if (!is_player_alive(g)) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj8(g, ITEM_AMOUNT, (obj8(g, OBJ_PARAM) & 0x7Fu) != 0u ? 2u : 8u);
    uint8_t weapon = ram8(g, WRAM_PLAYER_WEAPON);
    g->y = weapon;
    if (weapon == 0u || weapon >= 0x12u || (ram8(g, WRAM_SUB_TANKS + 3u + weapon) & 0x3Fu) == 0x1Cu) {
        share_spare_weapon_energy(g);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj8(g, OBJ_STEP, 2u);
    start_collecting(g);
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    set_obj8(g, ITEM_LIFE, 4u);
    player_hold_for_scene(g);
}

ROUTINE(weapon_energy_refill) {
    if (!is_player_alive(g)) {
        set_obj8(g, OBJ_STEP, 4u);
        return;
    }
    add_obj8(g, ITEM_LIFE, -1);
    if (obj8(g, ITEM_LIFE) != 0u) {
        return;
    }
    set_obj8(g, ITEM_LIFE, 4u);
    g->y = ram8(g, WRAM_PLAYER_WEAPON);
    uint16_t energy = (uint16_t)((ram16(g, WEAPON_ENERGY + g->y) & 0x3FFFu) + 0x0100u);
    if (energy >= ENERGY_FULL) {
        uint16_t rest = (uint16_t)(obj8(g, ITEM_AMOUNT) - 1u);
        if (rest != 0u) {
            set_obj16(g, ITEM_AMOUNT, rest);
            share_spare_weapon_energy(g);
        }
        set_obj8(g, OBJ_STEP, 4u);
        energy = ENERGY_FULL;
    }
    set_ram16(g, WEAPON_ENERGY + g->y, energy | 0xC000u);
    play_sound_centred(g, 0x15u);
    add_obj8(g, ITEM_AMOUNT, -1);
    if (obj8(g, ITEM_AMOUNT) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(weapon_energy_collect_end) {
    freeze_world(g, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    stop_collecting(g);
}

ROUTINE(weapon_energy_remove) {
    remove_object(g);
}

ROUTINE(item_collide_terrain) {
    if (obj8(g, ITEM_HELD) == 0u) {
        uint8_t invulnerable = obj8(g, OBJ_INVULNERABLE);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        collide_terrain(g);
        set_obj8(g, OBJ_INVULNERABLE, invulnerable);
    }
}

ROUTINE_RETURNS(share_spare_weapon_energy, OUT_Y) {
    set_ram16(g, 2u, 0u);
    set_ram16(g, 0u, (uint16_t)(obj8(g, ITEM_AMOUNT) << 8));
    for (uint32_t weapon = 2u; weapon != 0x12u; weapon += 2u) {
        uint16_t energy = ram16(g, WEAPON_ENERGY + weapon);
        if ((energy & 0x4000u) == 0u || (energy & 0x3FFFu) >= ENERGY_FULL) {
            continue;
        }
        energy = (uint16_t)((energy & 0x3FFFu) + ram16(g, 0u));
        if (energy >= ENERGY_FULL) {
            energy = (uint16_t)(energy - ENERGY_FULL);
            set_ram16(g, 0u, energy);
            if (energy != 0u) {
                add_ram16(g, 2u, 1);
            }
            energy = ENERGY_FULL;
        } else {
            set_ram16(g, 2u, 0u);
        }
        set_ram16(g, WEAPON_ENERGY + weapon, energy | 0xC000u);
        g->a = 0x0016u;
        sound_queue_centred_long(g);
        if (ram16(g, 2u) == 0u) {
            break;
        }
    }
}

ROUTINE(item_set_pickup_box) {
    uint16_t box = (uint16_t)ITEM_SET_PICKUP_BOX_DATA;
    if (obj8(g, ITEM_HELD) != 0u) {
        box = (uint16_t)ITEM_SET_PICKUP_BOX_HITBOX_2;
    } else if ((obj8(g, OBJ_PARAM) & 0x7Fu) != 0u) {
        box = (uint16_t)ITEM_SET_PICKUP_BOX_HITBOX;
    }
    set_obj16(g, OBJ_HITBOX, box);
}

ROUTINE_RETURNS(check_player_takes_item, OUT_ZERO) {
    bool taken = false;
    if (is_player_alive(g) && ram8(g, WRAM_BOSS_BEATEN) == 0u) {
        g->x = ITEM_PLAYER;
        check_overlap(g);
        taken = g->c;
    }
    set_a8(g, taken ? 1u : 0u);
    g->z = !taken;
}
