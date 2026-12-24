#include "common.h"

#define LINK_OWNER OBJ_SUB_STATE
#define VINE_ANGLE OBJ_Y_ACCEL
#define VINE_DEPTH OBJ_SPAWN_FLAG
#define CHAIN_WAITED_FOR (WRAM_BOSS_VARS + 64u)
#define CHAIN_CANCELLED (WRAM_BOSS_VARS + 65u)
#define VINE_COUNT (WRAM_BOSS_VARS + 66u)
#define PROPS_GONE (WRAM_BOSS_VARS + 67u)
#define RAGE_PHASE (WRAM_BOSS_VARS + 68u)

static void remove_when_asked(Game *g) {
    if (ram8(g, PROPS_GONE) != 0u) {
        remove_object(g);
    }
}

static uint16_t owner(Game *g) {
    return obj16(g, LINK_OWNER);
}

static uint16_t owner_y(Game *g, uint16_t below) {
    return (uint16_t)(slot16(g, owner(g), 8u) - below);
}

static void follow_owner_height(Game *g) {
    g->x = owner(g);
    set_obj16(g, OBJ_Y, owner_y(g, 7u));
    narrow_index(g);
}

static bool close_to_owner(Game *g) {
    uint16_t distance = (uint16_t)(slot16(g, owner(g), 5u) - obj16(g, OBJ_X));
    if (distance & 0x8000u) {
        distance = (uint16_t)(0u - distance);
    }
    g->x = owner(g) & 0xFFu;
    g->y &= 0xFFu;
    return ((uint16_t)(distance - 0x12u) & 0x8000u) != 0u;
}

static void set_link_attr(Game *g) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 8u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + 69u)));
}

static void set_chain_look(Game *g, uint8_t anim) {
    set_obj8(g, OBJ_SPRITE_SET, 0x3Eu);
    start_anim(g, anim);
}

static void set_side_speed(Game *g) {
    set_obj16(g, OBJ_X_SPEED, (obj16(g, OBJ_GROUP) & 0x4000u) ? 0x0700u : 0xF900u);
}

static void advance_when_called(Game *g) {
    if (obj8(g, OBJ_SPAWN_FLAG) == ram8(g, CHAIN_WAITED_FOR)) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(sponge_chain_random_spark) {
    if (ram8(g, RAGE_PHASE) == 2u && !(random8(g) & 7u)) {
        find_enemy_shot_slot(g);
        if (g->z) {
            uint16_t slot = g->x;
            set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) - 1u));
            set_slot8(g, slot, OBJ_TYPE, 0x10u);
            set_slot8(g, slot, OBJ_PARAM, 0x0Cu);
            set_slot8(g, slot, OBJ_ATTR, obj8(g, OBJ_ATTR));
            set_slot16(g, slot, OBJ_X, obj16(g, OBJ_X));
            random(g);
            if (g->a & 1u) {
                set_slot16(g, slot, 0x10u, slot16(g, slot, 0x10u) & 0x7FFFu);
                set_slot16(g, slot, 8u, (uint16_t)(obj16(g, OBJ_Y) + 4u));
            } else {
                set_slot16(g, slot, 0x10u, slot16(g, slot, 0x10u) | 0x8000u);
                set_slot16(g, slot, 8u, (uint16_t)(obj16(g, OBJ_Y) - 4u));
            }
        }
    }
    narrow_index(g);
}

ROUTINE(sponge_chain_side_start) {
    set_link_attr(g);
    set_side_speed(g);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 8u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_chain_look(g, 0x20u);
}

ROUTINE(sponge_chain_side_wait) {
    follow_owner_height(g);
    if (ram8(g, CHAIN_CANCELLED) != 0u) {
        remove_object(g);
        return;
    }
    advance_when_called(g);
    draw_on_screen(g);
}

ROUTINE(sponge_chain_side_out) {
    follow_owner_height(g);
    sponge_chain_random_spark(g);
    if (ram8(g, CHAIN_CANCELLED) != 0u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_STATE, 6u);
    } else {
        move_object_x(g);
        follow_owner_height(g);
    }
    check_far_off_screen(g);
    if (g->c) {
        remove_object(g);
        return;
    }
    draw_on_screen(g);
}

ROUTINE(sponge_chain_side_end) {
    if (close_to_owner(g)) {
        remove_object(g);
        return;
    }
    sponge_chain_random_spark(g);
    draw_on_screen(g);
}

ROUTINE(sponge_chain_side) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sponge_chain_side_start(g); break;
    case 2u: sponge_chain_side_wait(g); break;
    case 4u: sponge_chain_side_out(g); break;
    case 6u: sponge_chain_side_end(g); break;
    default: break;
    }
    remove_when_asked(g);
}

ROUTINE(sponge_chain_throw_start) {
    set_link_attr(g);
    set_side_speed(g);
    follow_owner_height(g);
    set_obj8(g, OBJ_X_ACCEL, 8u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_chain_look(g, 0x20u);
}

static void turn_back(Game *g) {
    set_obj16(g, OBJ_X_SPEED, (uint16_t)(0u - obj16(g, OBJ_X_SPEED)));
    set_obj8(g, OBJ_STATE, 6u);
}

ROUTINE(sponge_chain_throw_wait) {
    if (ram8(g, CHAIN_CANCELLED) != 0u) {
        turn_back(g);
    } else {
        advance_when_called(g);
    }
    draw_on_screen(g);
}

ROUTINE(sponge_chain_throw_out) {
    sponge_chain_random_spark(g);
    if (ram8(g, CHAIN_CANCELLED) != 0u) {
        turn_back(g);
    } else {
        move_object_x(g);
    }
    draw_on_screen(g);
}

ROUTINE(sponge_chain_throw_unused) {
    uint16_t at = obj16(g, 0x02u);
    g->x = at;
    set_obj16(g, 0x08u, (uint16_t)(slot16(g, at, 8u) - 7u));
    narrow_index(g);
    sponge_chain_random_spark(g);
    if (obj8(g, 0x0Cu) == ram8(g, CHAIN_WAITED_FOR)) {
        set_obj8(g, 0x01u, 8u);
    }
    draw_on_screen(g);
}

ROUTINE(sponge_chain_throw_remove) {
    remove_object(g);
}

ROUTINE(sponge_chain_throw_back) {
    if (close_to_owner(g)) {
        sponge_chain_throw_remove(g);
        return;
    }
    sponge_chain_random_spark(g);
    move_object_x(g);
    draw_on_screen(g);
}

ROUTINE(sponge_chain_throw) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sponge_chain_throw_start(g); break;
    case 2u: sponge_chain_throw_wait(g); break;
    case 4u: sponge_chain_throw_out(g); break;
    case 6u: sponge_chain_throw_back(g); break;
    default: break;
    }
    g->x = owner(g);
    bool owner_attacking = slot8(g, g->x, 2u) == 6u;
    narrow_index(g);
    if (!owner_attacking) {
        sponge_chain_throw_remove(g);
    }
    remove_when_asked(g);
}

ROUTINE(sponge_chain_up_start) {
    set_link_attr(g);
    set_obj16(g, OBJ_Y_SPEED, 0x0700u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_chain_look(g, 0x21u);
}

static void drop_if_owner_high(Game *g) {
    g->x = owner(g);
    if (!((uint8_t)(slot8(g, g->x, 3u) - 0x10u) & 0x80u)) {
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_STATE, 8u);
    }
}

ROUTINE(sponge_chain_up_wait) {
    drop_if_owner_high(g);
    narrow_index(g);
    advance_when_called(g);
    draw_on_screen(g);
}

ROUTINE(sponge_chain_up_out) {
    drop_if_owner_high(g);
    narrow_index(g);
    if (ram8(g, CHAIN_CANCELLED) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0200u);
        set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_Y));
        set_obj8(g, OBJ_STATE, 6u);
    } else {
        move_object_y(g);
    }
    draw_on_screen(g);
}

ROUTINE(sponge_chain_up_pull) {
    drop_if_owner_high(g);
    g->x = owner(g);
    bool above = (uint16_t)(owner_y(g, 0x1Cu) - obj16(g, OBJ_X_SPEED)) & 0x8000u;
    if (!above) {
        set_obj16(g, OBJ_Y, obj16(g, OBJ_X_SPEED));
    }
    narrow_index(g);
    if (!above) {
        draw_on_screen(g);
    }
}

static bool owner_passed(Game *g) {
    g->x = owner(g);
    return ((uint16_t)(owner_y(g, 0x1Cu) - obj16(g, OBJ_Y)) & 0x8000u) != 0u;
}

ROUTINE(sponge_chain_up_fall) {
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    move_fall(g);
    bool gone = owner_passed(g);
    narrow_index(g);
    if (gone) {
        remove_object(g);
    } else {
        draw_on_screen(g);
    }
}

ROUTINE(sponge_chain_up) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sponge_chain_up_start(g); break;
    case 2u: sponge_chain_up_wait(g); break;
    case 4u: sponge_chain_up_out(g); break;
    case 6u: sponge_chain_up_pull(g); break;
    case 8u: sponge_chain_up_fall(g); break;
    default: break;
    }
    remove_when_asked(g);
}

ROUTINE(sponge_chain_lower_start) {
    set_link_attr(g);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_chain_look(g, 0x21u);
}

ROUTINE(sponge_chain_lower_wait) {
    advance_when_called(g);
    draw_on_screen(g);
}

ROUTINE(sponge_chain_lower_fall) {
    if (owner_passed(g)) {
        narrow_index(g);
        remove_object(g);
        return;
    }
    if (ram8(g, CHAIN_CANCELLED) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA00u);
    }
    narrow_index(g);
    move_fall(g);
    draw_on_screen(g);
}

ROUTINE(sponge_chain_lower) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sponge_chain_lower_start(g); break;
    case 2u: sponge_chain_lower_wait(g); break;
    case 4u: sponge_chain_lower_fall(g); break;
    default: break;
    }
}

static void set_vine_look(Game *g) {
    g->x = obj8(g, VINE_ANGLE);
    start_anim(g, table8(g, SPONGE_VINE_START_DATA, g->x));
    g->x = obj8(g, VINE_ANGLE);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | table8(g, SPONGE_VINE_START_DATA_2, g->x)));
}

ROUTINE(sponge_vine_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Eu);
    set_obj8(g, OBJ_LAYER, 8u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + 69u)));
    set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y_SPEED, obj16(g, OBJ_Y));
    set_vine_look(g);
    if (obj8(g, VINE_DEPTH) == 2u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        count_slot(g, slot, 0x1Fu);
        set_slot8(g, slot, OBJ_PARAM, 8u);
        set_slot8(g, slot, OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_slot8(g, slot, OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_slot16(g, slot, OBJ_X, obj16(g, OBJ_X));
        set_slot16(g, slot, OBJ_Y, obj16(g, OBJ_Y));
        set_slot8(g, slot, VINE_ANGLE, obj8(g, VINE_ANGLE));
        set_slot8(g, slot, VINE_DEPTH, (uint8_t)(obj8(g, VINE_DEPTH) + 1u));
        set_obj16(g, LINK_OWNER, slot);
    }
    narrow_index(g);
}

ROUTINE(sponge_vine_tip) {
    draw_on_screen(g);
}

static uint16_t signed_offset(Game *g, uint32_t table, uint32_t signs, uint16_t at) {
    uint16_t offset = table8(g, table, at);
    if (table16(g, signs, at) & 0x4000u) {
        offset |= 0xFF00u;
    }
    return (uint16_t)(0u - offset);
}

ROUTINE(sponge_vine_bend) {
    direction_to_player(g);
    set_ram8(g, 0x0000u, (uint8_t)((g->a & 0xFEu) << 2));
    uint16_t base = owner(g);
    uint8_t angle = slot8(g, base, VINE_ANGLE);
    uint8_t turn = (uint8_t)(angle - ram8(g, 0x0000u));
    if (turn != 0u) {
        set_obj8(g, VINE_ANGLE, (uint8_t)(((turn & 0x7Fu) >= 0x40u ? angle + 8u : angle - 8u) & 0x7Fu));
        set_vine_look(g);
    }
    base = owner(g);
    uint16_t at = obj8(g, VINE_ANGLE);
    set_obj16(g, OBJ_X, (uint16_t)(signed_offset(g, SPONGE_VINE_BEND_DATA, SPONGE_VINE_START_DATA_2, at)
                                   + slot16(g, base, 5u)));
    set_obj16(g, OBJ_Y, (uint16_t)(signed_offset(g, SPONGE_VINE_BEND_DATA_2, SPONGE_VINE_BEND_DATA, at)
                                   + slot16(g, base, 8u)));
    at = slot8(g, base, VINE_ANGLE);
    set_obj16(g, OBJ_X, (uint16_t)(signed_offset(g, SPONGE_VINE_BEND_DATA_3, SPONGE_VINE_BEND_DATA_2, at)
                                   + obj16(g, OBJ_X)));
    set_obj16(g, OBJ_Y, (uint16_t)(signed_offset(g, SPONGE_VINE_BEND_DATA_4, SPONGE_VINE_BEND_DATA_3, at)
                                   + obj16(g, OBJ_Y)));
    g->x = at;
    g->y = base & 0xFFu;
    sponge_vine_tip(g);
}

ROUTINE(sponge_vine_remove) {
    if (obj8(g, VINE_DEPTH) != 2u) {
        set_slot8(g, owner(g), 1u, 6u);
        g->x = owner(g) & 0xFFu;
        g->y &= 0xFFu;
    } else {
        add_ram8(g, VINE_COUNT, -1);
    }
    remove_object(g);
}

ROUTINE(sponge_vine) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sponge_vine_start(g); break;
    case 2u: sponge_vine_bend(g); break;
    case 4u: sponge_vine_tip(g); break;
    case 6u: sponge_vine_remove(g); break;
    default: break;
    }
}

static void set_up_flash(Game *g, uint8_t raise, uint8_t anim, uint8_t layer) {
    add_obj8(g, OBJ_STATE, 1);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_ATTR,
             (uint8_t)(((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + 70u)) + raise));
    set_chain_look(g, anim);
    set_obj8(g, OBJ_LAYER, layer);
}

ROUTINE(sponge_lightning_flash) {
    if (obj8(g, OBJ_STATE) == 0u) {
        set_up_flash(g, 0u, 0x25u, 2u);
    }
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_object(g);
        return;
    }
    step_and_draw(g);
}

ROUTINE(sponge_rage_glow) {
    if (obj8(g, OBJ_STATE) == 0u) {
        set_up_flash(g, 4u, 0x28u, 0u);
    }
    uint16_t at = owner(g);
    bool alive = slot16(g, at, 0u) != 0u;
    if (alive) {
        set_obj16(g, OBJ_X, slot16(g, at, 5u));
        set_obj16(g, OBJ_Y, slot16(g, at, 8u));
    }
    g->x = at & 0xFFu;
    g->y &= 0xFFu;
    if (!alive || ram8(g, RAGE_PHASE) != 2u) {
        remove_object(g);
        return;
    }
    step_and_draw(g);
}

ROUTINE(sponge_rage_prop_wait) {
    if (ram8(g, RAGE_PHASE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        start_anim(g, 0x1Cu);
    }
    draw_on_screen(g);
}

ROUTINE(sponge_rage_prop_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 69u));
    set_chain_look(g, 0x19u);
    set_obj8(g, OBJ_LAYER, 4u);
    sponge_rage_prop_wait(g);
}

ROUTINE(sponge_rage_prop_run) {
    uint8_t phase = ram8(g, RAGE_PHASE);
    if (phase == 0u || (phase & 0x80u)) {
        step_and_draw(g);
        return;
    }
    remove_object(g);
}

ROUTINE(sponge_rage_prop) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sponge_rage_prop_start(g); break;
    case 2u: sponge_rage_prop_wait(g); break;
    case 4u: sponge_rage_prop_run(g); break;
    default: break;
    }
}

ROUTINE(update_wire_sponge_effect) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0x0u: sponge_chain_side(g); break;
    case 0x2u: sponge_chain_throw(g); break;
    case 0x4u: sponge_chain_up(g); break;
    case 0x6u: sponge_chain_lower(g); break;
    case 0x8u: sponge_vine(g); break;
    case 0xAu: sponge_lightning_flash(g); break;
    case 0xCu: sponge_rage_glow(g); break;
    case 0xEu: sponge_rage_prop(g); break;
    default: break;
    }
}
