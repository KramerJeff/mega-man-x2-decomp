#include "helpers.h"

#define BALL_FRAME 0x33u
#define BALL_ANGLE 0x35u
#define BALL_SCALE 0x37u
#define BALL_HEALTH_BEFORE 0x3Cu
#define BALL_EXPLODE_TIMER 0x3Du
#define BALL_READY (WRAM_SCENE_VARS + 4u)
#define BALL_START_X (WRAM_SCENE_VARS + 5u)
#define BALL_START_Y (WRAM_SCENE_VARS + 7u)
#define BALL_START_SPEED (WRAM_SCENE_VARS + 9u)
#define CX4_PARAMS 0x7F80u

ROUTINE(update_scrap_ball) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: scrap_ball_enter(g); break;
    case 2u: scrap_ball_run(g); break;
    case 4u: scrap_ball_remove(g); break;
    default: break;
    }
}

ROUTINE(scrap_ball_enter) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: scrap_ball_start(g); break;
    case 2u: scrap_ball_wait_loaded(g); break;
    default: break;
    }
    scrap_ball_draw_scaled(g);
}

ROUTINE(scrap_ball_start) {
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Cu);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_DAMAGE, 6u);
    set_obj16(g, BALL_ANGLE, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)SCRAP_BALL_START_TILE_SET);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SCRAP_BALL_START_HITBOX);
    set_obj16(g, BALL_SCALE, 0x5000u);
    set_obj8(g, OBJ_SPRITE_SET, 0x99u);
    start_anim(g, 0u);
    set_obj8(g, BALL_FRAME, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(scrap_ball_wait_loaded) {
    if (obj8(g, BALL_FRAME) == 0u) {
        set_ram8(g, BALL_READY, 1u);
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(scrap_ball_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: scrap_ball_wait(g); break;
    case 2u: scrap_ball_fly(g); break;
    case 4u: scrap_ball_exploding(g); break;
    default: break;
    }
}

ROUTINE(scrap_ball_wait) {
    uint16_t speed;
    if (ram8(g, BALL_READY) != 0u) {
        return;
    }
    speed = ram16(g, BALL_START_SPEED);
    set_obj16(g, OBJ_X, (uint16_t)(((speed & 0x8000u) ? 0xFFF8u : 0x0008u) + ram16(g, BALL_START_X)));
    set_obj16(g, OBJ_X_SPEED, speed);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y, ram16(g, BALL_START_Y));
    g->x = speed & 0xFFu;
    set_obj8(g, OBJ_X_ACCEL, 0x10u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(scrap_ball_fly) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: scrap_ball_shrink(g); break;
    case 2u: scrap_ball_shake(g); break;
    case 4u: scrap_ball_cross(g); break;
    case 6u: scrap_ball_fly_off(g); break;
    default: break;
    }
    scrap_ball_draw_scaled(g);
    draw_on_screen(g);
}

ROUTINE(scrap_ball_shrink) {
    move_slow_down_x(g);
    if (obj8(g, BALL_FRAME) == 0u) {
        add_obj16(g, BALL_SCALE, -0x0800);
        if (obj16(g, BALL_SCALE) == 0x1000u) {
            set_obj8(g, OBJ_STEP, 2u);
        }
    }
}

ROUTINE(scrap_ball_shake) {
    move_slow_down_x(g);
    if (obj8(g, BALL_FRAME) == 0u) {
        set_a8(g, 0x3Cu);
        start_shake_x(g);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x30u));
        set_obj8(g, OBJ_X_ACCEL, 0x10u);
        set_obj8(g, OBJ_Y_ACCEL, 0x10u);
        play_sound_here(g, 0x73u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(scrap_ball_cross) {
    move_speed_up_x(g);
    if (obj8(g, BALL_FRAME) == 0u) {
        add_obj16(g, BALL_SCALE, -0x0200);
        if (obj16(g, BALL_SCALE) == 0x0A00u) {
            set_obj8(g, OBJ_STEP, 6u);
        }
    }
    scrap_ball_touch(g);
}

ROUTINE(scrap_ball_fly_off) {
    move_speed_up_x(g);
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    scrap_ball_touch(g);
}

ROUTINE(scrap_ball_exploding) {
    scrap_ball_spawn_explosion(g);
    add_obj8(g, BALL_EXPLODE_TIMER, -1);
    if (obj8(g, BALL_EXPLODE_TIMER) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(scrap_ball_remove) {
    set_ram8(g, BALL_READY, 0xFFu);
    remove_object(g);
}

ROUTINE(scrap_ball_spawn_explosion) {
    g->x = random8(g) & 7u;
    play_sound_here(g, rom8(g, SCRAP_BALL_SPAWN_EXPLOSION_DATA + g->x));
    find_effect_slot(g);
    if (g->z) {
        uint16_t blast = g->x;
        add_ram8(g, blast + OBJ_ACTIVE, 1);
        set_ram8(g, blast + OBJ_TYPE, 0x10u);
        set_ram8(g, blast + OBJ_PARAM, 0x2Au);
        set_ram8(g, blast + OBJ_SUB_STATE, 0u);
        set_ram8(g, blast + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) + 2u));
        random_offset_32(g);
        set_ram16(g, blast + OBJ_X, (uint16_t)(g->a + obj16(g, OBJ_X)));
        random_offset_32(g);
        set_ram16(g, blast + OBJ_Y, (uint16_t)(g->a + obj16(g, OBJ_Y)));
    }
    g->x &= 0xFFu;
}

ROUTINE(random_offset_32) {
    bool negative;
    random(g);
    negative = (g->a & 1u) != 0u;
    g->a = (uint16_t)((g->a >> 1) & 0x001Fu);
    if (negative) {
        g->a = (uint16_t)-g->a;
    }
}

ROUTINE(scrap_ball_touch) {
    set_obj8(g, BALL_HEALTH_BEFORE, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    hurt_player_on_touch(g);
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) >= obj8(g, BALL_HEALTH_BEFORE)) {
        take_shot_hits(g);
        if (g->z) {
            return;
        }
    }
    set_obj8(g, BALL_EXPLODE_TIMER, 0x2Du);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(move_slow_down_x) {
    if (obj8(g, OBJ_X_SPEED + 1u) & 0x80u) {
        move_brake_y_speed_x(g);
    } else {
        move_brake_both(g);
    }
}

ROUTINE(move_speed_up_x) {
    if (obj8(g, OBJ_X_SPEED + 1u) & 0x80u) {
        move_brake_both(g);
    } else {
        move_brake_y_speed_x(g);
    }
}

static void put(Game *g, uint32_t offset, uint8_t value) {
    reg_write8(g, CX4_PARAMS + offset, value);
}

static void put_point(Game *g, uint32_t offset, uint16_t value) {
    put(g, offset, (uint8_t)value);
    put(g, offset + 1u, high_byte(value));
    put(g, offset + 2u, 0u);
}

ROUTINE(scrap_ball_draw_scaled) {
    uint16_t angle;
    load_frame_tiles_cx4(g);
    angle = (uint16_t)(~obj16(g, BALL_ANGLE) & 0x01FFu);
    reg_write16(g, CX4_PARAMS, angle);
    put(g, 0x02u, 0u);
    put(g, 0x03u, 0x2Fu);
    put(g, 0x04u, 0u);
    put(g, 0x05u, 0u);
    put(g, 0x06u, 0x2Fu);
    put(g, 0x07u, 0u);
    put(g, 0x08u, 0u);
    put(g, 0x09u, 0x30u);
    put(g, 0x0Au, 0u);
    put(g, 0x0Bu, 0u);
    put(g, 0x0Cu, 0x30u);
    put(g, 0x0Du, 0u);
    put(g, 0x0Eu, 0u);
    put_point(g, 0x0Fu, obj16(g, BALL_SCALE));
    put_point(g, 0x12u, obj16(g, BALL_SCALE));
    g->x = obj8(g, BALL_FRAME);
    put(g, 0x15u, rom8(g, SCRAP_BALL_DRAW_SCALED_DATA + g->x));
    put(g, 0x16u, 0x10u);
    put(g, 0x17u, 0u);
    set_a8(g, 3u);
    g->x = 1u;
    g->y = 0u;
    cx4_load_and_run(g);
    set_a8(g, (uint8_t)(obj8(g, BALL_FRAME) + 0x1Cu));
    copy_cx4_picture(g);
    add_obj8(g, BALL_FRAME, 1);
    if (obj8(g, BALL_FRAME) == 3u) {
        set_obj8(g, BALL_FRAME, 0u);
        g->x = 0x48u;
        load_boss_tiles(g);
    }
}
