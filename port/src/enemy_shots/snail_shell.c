#include "common.h"

#define SHELL_KICK_SIDE 0x37u
#define SHELL_BOUNCES 0x38u
#define SHELL_DASH_DELAY 0x39u
#define KICK_WORD 0x36u

static void thud(Game *g) {
    play_sound_here(g, 0x73u);
}

static void cap_fall(Game *g) {
    set_a8(g, 0xFBu);
    if (((uint8_t)(0xFBu - obj8(g, OBJ_Y_SPEED + 1u)) & 0x80u) == 0u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, 0xFBu);
    }
}

ROUTINE(update_snail_shell) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: snail_shell_start(g); break;
    case 2u: snail_shell_run(g); break;
    case 4u: snail_shell_remove(g); break;
    default: break;
    }
}

ROUTINE(snail_shell_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0xFC00u : 0x0400u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SNAIL_SHELL_START_HITBOX);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    set_obj8(g, SHELL_DASH_DELAY, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x2Eu);
    start_anim(g, 0x14u);
    draw_on_screen(g);
}

ROUTINE(snail_shell_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: snail_shell_fly(g); break;
    case 2u: snail_shell_bounce(g); break;
    case 4u: snail_shell_rest(g); break;
    case 6u: snail_shell_knocked(g); break;
    default: break;
    }
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u && ram8(g, WRAM_STAGE_END) == 0u) {
        set_obj8(g, OBJ_CONTACT, 0x80u);
        push_player_out(g);
        touch_player(g);
        snail_shell_check_dash(g);
    }
    take_shot_hits(g);
    collide_terrain(g);
    draw_on_screen(g);
}

ROUTINE(snail_shell_fly) {
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        thud(g);
        set_obj8(g, SHELL_BOUNCES, 3u);
        set_a8(g, 0x1Eu);
        start_shake_x(g);
        set_obj16(g, OBJ_X_SPEED, (obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u ? 0x0100u : 0xFF00u);
        set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    }
    move_object_x(g);
}

ROUTINE(snail_shell_bounce) {
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        uint16_t speed;
        thud(g);
        start_anim(g, 0x15u);
        add_obj8(g, SHELL_BOUNCES, -1);
        if (obj8(g, SHELL_BOUNCES) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 4u);
            return;
        }
        speed = (uint16_t)(negate16(obj16(g, OBJ_Y_SPEED)) + 0xFE00u);
        set_obj16(g, OBJ_Y_SPEED, (speed & 0x8000u) != 0u ? 0x0100u : speed);
    }
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) {
        thud(g);
        set_obj16(g, OBJ_X_SPEED, negate16(obj16(g, OBJ_X_SPEED)));
    }
    move_brake_both(g);
    cap_fall(g);
}

ROUTINE(snail_shell_rest) {
    (void)g;
}

ROUTINE(snail_shell_knocked) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        snail_shell_bounce(g);
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    set_obj16(g, OBJ_X_SPEED, (obj16(g, KICK_WORD) & 0x4000u) != 0u ? 0x0200u : 0xFE00u);
    set_obj16(g, OBJ_Y_SPEED, 0x0600u);
    thud(g);
    set_obj8(g, SHELL_BOUNCES, 3u);
    start_anim(g, 0x14u);
}

ROUTINE(snail_shell_remove) {
    remove_enemy(g);
}

ROUTINE(snail_shell_check_dash) {
    if (obj8(g, SHELL_DASH_DELAY) != 0u) {
        add_obj8(g, SHELL_DASH_DELAY, -1);
        return;
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)SNAIL_SHELL_CHECK_DASH_HITBOX);
    g->x = 0x09D8u;
    check_overlap(g);
    if (g->c && (uint8_t)(ram8(g, WRAM_PLAYER_X_SPEED + 1u) + 2u) >= 4u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, SHELL_DASH_DELAY, 0x1Eu);
        set_obj8(g, SHELL_KICK_SIDE, ram8(g, WRAM_PLAYER_ATTR) & 0x40u);
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)SNAIL_SHELL_START_HITBOX);
    g->x = SNAIL_SHELL_START_HITBOX & 0xFFu;
    g->y &= 0xFFu;
}
