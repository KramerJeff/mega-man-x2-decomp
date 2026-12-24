#include "common.h"

ROUTINE(update_lobbed_shell) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: lobbed_shell_start(g); break;
    case 2u: lobbed_shell_run(g); break;
    case 4u: lobbed_shell_remove(g); break;
    default: break;
    }
}

ROUTINE(lobbed_shell_start) {
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x40u));
    if (obj8(g, OBJ_X_ACCEL) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0xFF00u);
        add_obj16(g, OBJ_X, -5);
    } else {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x40u));
        set_obj16(g, OBJ_X_SPEED, 0x0100u);
        add_obj16(g, OBJ_X, 5);
    }
    add_obj16(g, OBJ_Y, -5);
    set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)LOBBED_SHELL_START_HITBOX);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Du);
    start_anim(g, 9u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(lobbed_shell_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: lobbed_shell_fly(g); break;
    case 2u: lobbed_shell_burst(g); break;
    default: break;
    }
    step_anim(g);
    if (far_off_screen(g)) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    draw_on_screen(g);
}

ROUTINE(lobbed_shell_fly) {
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x07u) == 0u) {
        hurt_player_on_touch(g);
        move_object(g);
        return;
    }
    set_obj8(g, OBJ_HITBOX, 0x14u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xDEu);
    start_anim(g, 0x0Au);
    play_sound_here(g, 0x41u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(lobbed_shell_burst) {
    uint8_t flags = obj8(g, OBJ_FRAME_FLAGS);
    if (flags & 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_a8(g, flags & 0x7Fu);
    if ((flags & 0x7Fu) != 0u) {
        hurt_player_on_touch(g);
    }
}

ROUTINE(lobbed_shell_remove) {
    remove_enemy(g);
}
