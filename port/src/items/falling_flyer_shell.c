#include "common.h"

#define SHELL_PIECES OBJ_HEALTH

ROUTINE(update_falling_flyer_shell) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: falling_flyer_shell_start(g); break;
    case 2u: falling_flyer_shell_run(g); break;
    case 4u: falling_flyer_shell_destroyed(g); break;
    default: break;
    }
}

ROUTINE(falling_flyer_shell_start) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 4u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 4u));
    set_obj8(g, OBJ_SPRITE_SET, 0x06u);
    start_anim(g, 9u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)FALLING_FLYER_SHELL_START_HITBOX);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(falling_flyer_shell_run) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    if (ram8(g, WRAM_BOSS_VARS + 28u) == 0u) {
        move_brake_both(g);
        set_obj16(g, OBJ_PROBE_X, 0u);
        set_obj16(g, OBJ_PROBE_Y, 0x0008u);
        probe_terrain_long(g);
        if ((uint8_t)g->a == 0x3Eu) {
            set_obj8(g, SHELL_PIECES, 0x0Au);
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
    }
    step_anim(g);
    draw_on_screen(g);
}

static void throw_piece(Game *g) {
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    uint16_t slot = g->x;
    set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
    set_slot8(g, slot, OBJ_TYPE, 0x2Bu);
    uint8_t left = (uint8_t)(obj8(g, SHELL_PIECES) - 1u);
    set_obj8(g, SHELL_PIECES, left);
    set_slot8(g, slot, OBJ_PARAM, (uint8_t)((left >> 2) | 0x80u));
    set_slot16(g, slot, OBJ_SPAWN_FLAG, 0u);
    set_slot16(g, slot, OBJ_X, obj16(g, OBJ_X));
    set_slot16(g, slot, OBJ_Y, obj16(g, OBJ_Y));
    set_slot8(g, slot, OBJ_ATTR, obj8(g, OBJ_ATTR) | rom8(g, FALLING_FLYER_SHELL_DESTROYED_DATA + obj8(g, SHELL_PIECES)));
}

ROUTINE(falling_flyer_shell_destroyed) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        uint8_t shells = ram8(g, WRAM_BOSS_VARS + 48u);
        if (shells != 0u) {
            set_ram8(g, WRAM_BOSS_VARS + 48u, (uint8_t)(shells - 1u));
        }
        remove_object(g);
        return;
    }
    if (obj8(g, SHELL_PIECES) != 0u) {
        throw_piece(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    spawn_explosion(g);
    play_sound_here(g, 0x23u);
}

ROUTINE(falling_flyer_shell_unused_probe) {
    add_obj16(g, OBJ_Y, 8);
    probe_terrain_long(g);
    add_obj16(g, OBJ_Y, -8);
}
