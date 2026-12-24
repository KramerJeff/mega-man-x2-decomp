#include "common.h"

#define SHOT_TIMER 0x37u
#define SHOT_OWNER 0x38u
#define SHOT_BLINK_ROUNDS 0x3Au

static void start_shot(Game *g, uint8_t power) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 59u));
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0xC0u) | ram8(g, WRAM_SPRITE_SET_ATTR + 59u)));
    set_obj8(g, OBJ_GROUP, 0x3Bu);
    set_obj8(g, OBJ_LAYER, 2u);
    set_power(g, power);
}

static void start_charged_shot(Game *g, uint32_t hitbox, uint8_t anim) {
    start_shot(g, 3u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0x0480u : 0xFB80u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)hitbox);
    set_obj8(g, OBJ_SPRITE_SET, 0x98u);
    start_anim(g, anim);
    set_obj8(g, SHOT_TIMER, 0x1Eu);
}

static void charge(Game *g, uint8_t anim) {
    g->x = obj16(g, SHOT_OWNER);
    if ((peek8(g, (uint32_t)g->x + OBJ_HEALTH) & 0x7Fu) == 0u) {
        g->x &= 0xFFu;
        remove_enemy(g);
        return;
    }
    g->x &= 0xFFu;
    add_obj8(g, SHOT_TIMER, -1);
    if (obj8(g, SHOT_TIMER) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        start_anim(g, anim);
        move_object(g);
    }
    step_anim(g);
    set_a8(g, obj8(g, SHOT_TIMER) & 1u);
    if (obj8(g, SHOT_TIMER) & 1u) {
        draw_on_screen(g);
    }
}

static void start_blinking(Game *g) {
    set_obj8(g, SHOT_TIMER, 0x2Au);
    set_obj8(g, SHOT_BLINK_ROUNDS, 0x10u);
}

static void blink_along(Game *g) {
    move_object(g);
    hurt_player_on_touch(g);
    step_anim(g);
    if (far_off_screen(g)) {
        remove_enemy(g);
        return;
    }
    if (obj8(g, SHOT_TIMER) & 0x80u) {
        set_obj8(g, SHOT_TIMER, 0u);
        add_obj8(g, SHOT_BLINK_ROUNDS, -1);
        if (obj8(g, SHOT_BLINK_ROUNDS) == 0u) {
            remove_enemy(g);
            return;
        }
    }
    if (obj8(g, SHOT_TIMER) != 0u) {
        draw_on_screen(g);
    } else {
        g->c = (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
        if (g->c) {
            draw_on_screen(g);
        }
    }
    add_obj8(g, SHOT_TIMER, -1);
}

static void draw_or_remove(Game *g) {
    if (far_off_screen(g)) {
        remove_enemy(g);
        return;
    }
    draw_on_screen(g);
}

ROUTINE(update_scorpion_shot) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: scorpion_small_shot(g); break;
    case 2u: scorpion_large_shot(g); break;
    case 4u: scorpion_tail_shot(g); break;
    default: break;
    }
}

ROUTINE(scorpion_small_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: scorpion_small_shot_start(g); break;
    case 2u: scorpion_small_shot_charge(g); break;
    case 4u: scorpion_small_shot_launch(g); break;
    case 6u: scorpion_small_shot_fly(g); break;
    default: break;
    }
}

ROUTINE(scorpion_small_shot_start) {
    start_charged_shot(g, SCORPION_SMALL_SHOT_START_HITBOX, 2u);
    scorpion_small_shot_charge(g);
}

ROUTINE(scorpion_small_shot_charge) {
    charge(g, 3u);
}

ROUTINE(scorpion_small_shot_launch) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STATE, 6u);
        start_anim(g, 4u);
        play_sound_here(g, 0x2Eu);
        move_object(g);
        move_object(g);
        start_blinking(g);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(scorpion_small_shot_fly) {
    blink_along(g);
}

ROUTINE(scorpion_large_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: scorpion_large_shot_start(g); break;
    case 2u: scorpion_large_shot_charge(g); break;
    case 4u: scorpion_large_shot_launch(g); break;
    case 6u: scorpion_large_shot_stretch(g); break;
    case 8u: scorpion_large_shot_fly(g); break;
    default: break;
    }
}

ROUTINE(scorpion_large_shot_start) {
    start_charged_shot(g, SCORPION_LARGE_SHOT_START_HITBOX, 7u);
    scorpion_large_shot_charge(g);
}

ROUTINE(scorpion_large_shot_charge) {
    charge(g, 8u);
}

ROUTINE(scorpion_large_shot_launch) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STATE, 6u);
        start_anim(g, 9u);
        play_sound_here(g, 0x2Eu);
        move_object(g);
        move_object(g);
        move_object(g);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(scorpion_large_shot_stretch) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STATE, 8u);
        start_anim(g, 0x0Au);
        start_blinking(g);
    }
    move_object(g);
    hurt_player_on_touch(g);
    step_anim(g);
    draw_or_remove(g);
}

ROUTINE(scorpion_large_shot_fly) {
    blink_along(g);
}

ROUTINE(scorpion_tail_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: scorpion_tail_shot_start(g); break;
    case 2u: scorpion_tail_shot_fly(g); break;
    default: break;
    }
}

ROUTINE(scorpion_tail_shot_cancel) {
    g->x &= 0xFFu;
    remove_enemy(g);
}

ROUTINE(scorpion_tail_shot_start) {
    start_shot(g, 2u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SCORPION_TAIL_SHOT_START_HITBOX);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_SPRITE_SET, 0x98u);
    start_anim(g, 0x10u);
    scorpion_tail_shot_fly(g);
}

ROUTINE(scorpion_tail_shot_fly) {
    move_fall(g);
    hurt_player_on_touch(g);
    step_anim(g);
    draw_or_remove(g);
}
