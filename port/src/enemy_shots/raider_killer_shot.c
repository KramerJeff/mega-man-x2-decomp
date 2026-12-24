#include "common.h"

#define BLADE_DIRECTION 0x37u
#define WAVE_OWNER 0x38u
#define WAVE_PAUSE 0x3Au
#define WAVE_FLASH 0x3Bu
#define OWNER_WAVE_OUT 0x38u

static void set_fixed_colour(Game *g, uint8_t level) {
    set_ram8(g, WRAM_FIXED_RED, level);
    set_ram8(g, WRAM_FIXED_GREEN, level);
    set_ram8(g, WRAM_FIXED_BLUE, level);
}

static void leave(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
}

static void settle_in(Game *g) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

static void set_up(Game *g, uint8_t power) {
    set_obj8(g, OBJ_LAYER, 2u);
    set_power(g, power);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
}

ROUTINE(update_raider_killer_shot) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: raider_blade(g); break;
    case 2u: raider_split_ball(g); break;
    case 4u: raider_split_blade(g); break;
    case 6u: raider_wave(g); break;
    default: break;
    }
}

ROUTINE(raider_blade) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: raider_blade_start(g); break;
    case 2u: raider_blade_run(g); break;
    case 4u: raider_killer_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(raider_blade_start) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) + 2u));
    set_up(g, 2u);
    start_anim(g, 0x0Bu);
    set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0x03C0u : 0xFC40u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)RAIDER_BLADE_START_HITBOX);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    settle_in(g);
}

ROUTINE(raider_blade_run) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        step_anim(g);
        if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
            start_anim(g, 0x0Cu);
            set_obj8(g, OBJ_SUB_STATE, 2u);
        }
        draw_on_screen(g);
        return;
    }
    if (far_off_screen(g)) {
        leave(g);
        return;
    }
    step_anim(g);
    move_object_x(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

ROUTINE(raider_killer_shot_remove) {
    remove_enemy(g);
}

ROUTINE(raider_split_ball) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: raider_split_ball_start(g); break;
    case 2u: raider_split_ball_run(g); break;
    case 4u: raider_killer_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(raider_split_ball_start) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) + 2u));
    set_up(g, 0xFFu);
    start_anim(g, 0x0Du);
    settle_in(g);
}

ROUTINE(raider_split_ball_run) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_a8(g, 0x12u);
        spawn_raider_killer_shot(g);
        set_a8(g, 0x18u);
        spawn_raider_killer_shot(g);
        set_a8(g, 0x1Eu);
        spawn_raider_killer_shot(g);
        leave(g);
    }
    draw_on_screen(g);
}

ROUTINE(raider_split_blade) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: raider_split_blade_start(g); break;
    case 2u: raider_split_blade_run(g); break;
    case 4u: raider_killer_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(raider_split_blade_start) {
    set_up(g, 3u);
    start_anim(g, (uint8_t)(obj8(g, BLADE_DIRECTION) + 0x0Eu));
    g->x = (uint8_t)(obj8(g, BLADE_DIRECTION) * 2u);
    switch (g->x) {
    case 0u: raider_split_blade_down(g); break;
    case 2u: raider_split_blade_front(g); break;
    case 4u: raider_split_blade_back(g); break;
    default: break;
    }
}

static void launch(Game *g) {
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    settle_in(g);
    draw_on_screen(g);
}

static void launch_at_angle(Game *g, uint8_t angle) {
    g->x = angle;
    set_obj16(g, OBJ_X_SPEED, (uint16_t)(rom16(g, SINE_TABLE + angle) * 2u));
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)(rom16(g, COSINE_TABLE + angle) * 2u));
    set_obj16(g, OBJ_HITBOX, (uint16_t)RAIDER_SPLIT_BLADE_BACK_HITBOX);
    launch(g);
}

ROUTINE(raider_split_blade_down) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)RAIDER_SPLIT_BLADE_DOWN_HITBOX);
    launch(g);
}

ROUTINE(raider_split_blade_front) {
    launch_at_angle(g, facing_right(g) ? 0x30u : 0x50u);
}

ROUTINE(raider_split_blade_back) {
    launch_at_angle(g, facing_right(g) ? 0x50u : 0x30u);
}

ROUTINE(raider_split_blade_run) {
    if (far_off_screen(g)) {
        leave(g);
        return;
    }
    step_anim(g);
    move_object(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

ROUTINE(raider_wave) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: raider_wave_start(g); break;
    case 2u: raider_wave_run(g); break;
    case 4u: raider_wave_remove(g); break;
    default: break;
    }
}

ROUTINE(raider_wave_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: raider_wave_flash(g); break;
    case 2u: raider_wave_flash_fade(g); break;
    case 4u: raider_wave_pause(g); break;
    default: break;
    }
}

ROUTINE(raider_wave_flash) {
    bool right;
    set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) | 0x04u));
    set_ram8(g, WRAM_SUB_LAYERS, 0x13u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x84u);
    set_fixed_colour(g, 0x1Fu);
    set_obj8(g, WAVE_FLASH, 0u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 0x0Au);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    raider_wave_place_layer(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)RAIDER_WAVE_FLASH_HITBOX);
    right = obj8(g, OBJ_ATTR) != 0u;
    g->y = right ? 0x10u : 0xF0u;
    set_obj16(g, OBJ_X_SPEED, right ? 0x0100u : 0xFF00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, (uint8_t)g->y);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

static void show_wave(Game *g) {
    set_obj8(g, OBJ_VISIBLE, 1u);
    take_shot_hits(g);
}

ROUTINE(raider_wave_flash_fade) {
    uint8_t level = (uint8_t)(ram8(g, WRAM_FIXED_RED) - 1u);
    set_fixed_colour(g, level);
    if (level == 0u) {
        set_ram8(g, WRAM_COLOUR_SELECT, 2u);
        set_ram8(g, WRAM_COLOUR_MATH, 4u);
        set_obj8(g, WAVE_PAUSE, 0x1Eu);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    show_wave(g);
}

ROUTINE(raider_wave_pause) {
    add_obj8(g, WAVE_PAUSE, -1);
    if (obj8(g, WAVE_PAUSE) == 0u) {
        settle_in(g);
    }
    show_wave(g);
}

ROUTINE(raider_wave_run) {
    bool gone;
    set_obj8(g, OBJ_WEAKNESS, 3u);
    if (obj8(g, WAVE_FLASH) != 0u) {
        add_obj8(g, WAVE_FLASH, -1);
    } else {
        set_fixed_colour(g, 0u);
    }
    raider_wave_move_x(g);
    raider_wave_place_layer(g);
    set_obj8(g, OBJ_VISIBLE, 1u);
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (g->n) {
        spawn_explosion(g);
        leave(g);
    } else {
        if (!g->z) {
            set_fixed_colour(g, 0x1Fu);
            set_obj8(g, WAVE_FLASH, 4u);
        }
        g->a = ram16(g, WRAM_BG3_X);
        gone = facing_right(g) ? g->a < 0x0030u : g->a >= 0x00F8u;
        if (gone) {
            leave(g);
        }
    }
    set_obj8(g, OBJ_WEAKNESS, 0u);
}

ROUTINE(raider_wave_remove) {
    set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) & ~0x04u));
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    g->x = obj16(g, WAVE_OWNER);
    set_ram8(g, (uint32_t)g->x + OWNER_WAVE_OUT, 0u);
    g->x &= 0xFFu;
    remove_enemy(g);
}

ROUTINE(raider_wave_place_layer) {
    uint16_t across = (uint16_t)(((obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_TARGET_MIN_X)) ^ 0x00FFu) + 1u);
    uint16_t down = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_TARGET_MIN_Y));
    set_ram16(g, 0x0000u, across);
    set_ram16(g, 0x0002u, down);
    set_ram16(g, WRAM_BG3_X, (uint16_t)(across + 0x14u));
    g->x = obj8(g, OBJ_ATTR);
    g->a = (uint16_t)((g->x != 0u ? 0x0120u : 0x0020u) - down);
    set_ram16(g, WRAM_BG3_Y, g->a);
}

ROUTINE(raider_wave_move_x) {
    uint16_t speed = (uint16_t)(obj16(g, OBJ_X_SPEED) + sign8(obj8(g, OBJ_X_ACCEL)));
    uint32_t sum;
    set_obj16(g, OBJ_X_SPEED, speed);
    sum = (uint32_t)obj16(g, OBJ_X_SUB) + speed;
    set_obj16(g, OBJ_X_SUB, (uint16_t)sum);
    g->x = (speed & 0x8000u) != 0u ? 0xFFu : 0u;
    set_obj8(g, OBJ_X + 1u, (uint8_t)(obj8(g, OBJ_X + 1u) + g->x + (sum >> 16)));
    g->a = (uint16_t)(((uint16_t)sum & 0xFF00u) | obj8(g, OBJ_X + 1u));
}
