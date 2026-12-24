#include "common.h"

#define PLATFORM_SOUND_TIMER OBJ_FLOOR_SNAP_OFF
#define PLATFORM_DELAY OBJ_FLOOR_TILE
#define PLATFORM_SINK_LEFT OBJ_WALL_TILE
#define PLAYER_SLOT 0x09D8u

ROUTINE(update_sinking_platform) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: sinking_platform_start(g); break;
    case 2u: sinking_platform_run(g); break;
    case 4u: sinking_platform_remove(g); break;
    default: break;
    }
}

ROUTINE(sinking_platform_start) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 88u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 88u));
    set_obj8(g, OBJ_LAYER, 4u);
    add_obj16(g, OBJ_Y, 0x58);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SINKING_PLATFORM_START_HITBOX);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x52u);
    start_anim(g, 0u);
    sinking_platform_set_sound_timer(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(sinking_platform_run) {
    sinking_platform_check_far(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    add_obj8(g, PLATFORM_SOUND_TIMER, -1);
    if (obj8(g, PLATFORM_SOUND_TIMER) == 0u) {
        play_sound_here(g, 0x70u);
        sinking_platform_set_sound_timer(g);
    }
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_player_out(g);
    g->x = PLAYER_SLOT;
    check_overlap(g);
    if (g->c) {
        add_obj8(g, OBJ_CONTACT, 1);
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: sinking_platform_wait_for_player(g); break;
    case 2u: sinking_platform_begin_sink(g); break;
    case 4u: sinking_platform_sink(g); break;
    default: break;
    }
    if ((obj8(g, OBJ_CONTACT) & 0x7Fu) != 0u) {
        carry_player(g);
    }
    draw_near_screen(g);
}

ROUTINE(sinking_platform_wait_for_player) {
    if ((obj8(g, OBJ_CONTACT) & 0x7Fu) != 0u) {
        set_obj8(g, PLATFORM_DELAY, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(sinking_platform_begin_sink) {
    if (obj8(g, PLATFORM_DELAY) != 0u) {
        add_obj8(g, PLATFORM_DELAY, -1);
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
    g->a = (uint16_t)((0x06B0u - obj16(g, OBJ_Y) + 0x60u) & 0x00FFu);
    set_obj8(g, PLATFORM_SINK_LEFT, (uint8_t)g->a);
    start_shake_x(g);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

static void puff_smoke(Game *g) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x01u) == 0u) {
        return;
    }
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    uint16_t slot = g->x;
    set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
    set_slot8(g, slot, OBJ_TYPE, 0x10u);
    set_slot8(g, slot, OBJ_PARAM, 0x14u);
    set_slot8(g, slot, OBJ_STATE, 0u);
    set_slot8(g, slot, OBJ_SUB_STATE, 0x10u);
    set_slot8(g, slot, OBJ_STEP, 0u);
    set_slot8(g, slot, OBJ_ATTR, 0x34u);
    set_slot16(g, slot, OBJ_Y_SPEED, 0x0100u);
    set_slot16(g, slot, OBJ_X_SPEED, 0u);
    random(g);
    set_slot16(g, slot, OBJ_X, (uint16_t)((ram16(g, WRAM_RANDOM_SEED) & 0x001Fu) - 0x10u + obj16(g, OBJ_X)));
    set_slot16(g, slot, OBJ_Y, 0x06B0u);
}

ROUTINE(sinking_platform_sink) {
    if (obj8(g, PLATFORM_SINK_LEFT) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    add_obj8(g, PLATFORM_SINK_LEFT, -1);
    if ((obj8(g, PLATFORM_SINK_LEFT) & 0x3Fu) == 0u) {
        play_sound_here(g, 0x71u);
    }
    move_object(g);
    puff_smoke(g);
}

ROUTINE(sinking_platform_remove) {
    remove_and_respawn(g);
}

ROUTINE(sinking_platform_set_sound_timer) {
    set_obj8(g, PLATFORM_SOUND_TIMER, (uint8_t)((random8(g) & 0x7Fu) + 0x40u));
}

static uint16_t distance(uint16_t from, uint16_t to) {
    uint16_t apart = (uint16_t)(from - to);
    return (apart & 0x8000u) != 0u ? (uint16_t)(0u - apart) : apart;
}

ROUTINE_RETURNS(sinking_platform_check_far, OUT_CARRY) {
    g->c = distance(obj16(g, OBJ_X), ram16(g, WRAM_PLAYER_X)) >= 0x0180u;
    if (!g->c) {
        g->c = distance(obj16(g, OBJ_Y), ram16(g, WRAM_PLAYER_Y)) >= 0x0180u;
    }
}
