#include "helpers.h"
#include "../enemy_shots/cx4.h"

#define PARENT 0x33u
#define REST_ATTR 0x35u
#define SWEEPS 0x37u
#define ANGLE 0x38u
#define SAVED_X 0x38u
#define SAVED_Y 0x3Au
#define DONE 0x3Cu
#define PARENT_ATTACK 0x3Bu
#define PARENT_BEATEN 0x3Fu
#define LOADING_FLAG 0x0040u
#define MISSILE_COUNT (WRAM_SCENE_VARS + 6u)
#define WALL_BEATEN (WRAM_SCENE_VARS + 7u)
#define LIGHT_OFF_COLOURS (WRAM_SCENE_VARS + 12u)
#define WINDOW_LOGIC_COPY 0x1FAAu
#define OBJ_WINDOW_LOGIC_COPY 0x1FABu
#define WH0 0x2126u
#define WH1 0x2127u
#define WBGLOG 0x212Au
#define WOBJLOG 0x212Bu
#define TMW 0x212Eu
#define TSW 0x212Fu
#define BEAM_ANGLE_PARAM 0x7F8Cu
#define BEAM_ANGLE_PARAM_2 0x7F8Fu
#define BEAM_LENGTH_PARAM 0x7F92u

static uint16_t parent_at(const Game *g, uint32_t field) {
    return (uint16_t)(obj16(g, PARENT) + field);
}

static void set_parent8(Game *g, uint32_t field, uint8_t value) {
    set_ram8(g, parent_at(g, field), value);
}

static uint16_t distance_to(uint16_t from, uint16_t to) {
    uint16_t distance = (uint16_t)(from - to);
    return distance >= 0x8000u ? (uint16_t)(0u - distance) : distance;
}

static void save_colours(Game *g) {
    set_ram8(g, LIGHT_OFF_COLOURS, ram8(g, WRAM_FIXED_RED));
    set_ram8(g, LIGHT_OFF_COLOURS + 1u, ram8(g, WRAM_FIXED_GREEN));
    set_ram8(g, LIGHT_OFF_COLOURS + 2u, ram8(g, WRAM_FIXED_BLUE));
}

static void restore_colours(Game *g) {
    set_ram8(g, WRAM_FIXED_RED, ram8(g, LIGHT_OFF_COLOURS));
    set_ram8(g, WRAM_FIXED_GREEN, ram8(g, LIGHT_OFF_COLOURS + 1u));
    set_ram8(g, WRAM_FIXED_BLUE, ram8(g, LIGHT_OFF_COLOURS + 2u));
}

static void show_light(Game *g) {
    set_ram8(g, WRAM_HDMA_CHANNELS + 28u, 1u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 35u, 1u);
    set_ram8(g, WRAM_MESSAGE_STATE, (uint8_t)(ram8(g, WRAM_MESSAGE_STATE) | 0x80u));
}

static void set_screen_windows(Game *g) {
    reg_write8(g, TMW, 0x17u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0x17u);
    reg_write8(g, TSW, 0x13u);
    set_ram8(g, WRAM_WINDOW_SUB, 0x13u);
}

static bool light_must_stop(Game *g) {
    check_player_in_light_cover(g);
    if (g->c || ram8(g, WRAM_SCENE_VARS + 10u) != 0u) {
        return true;
    }
    g->x = obj16(g, PARENT) & 0xFFu;
    g->y &= 0xFFu;
    return mem8(g, ((uint32_t)g->db << 16) | parent_at(g, PARENT_ATTACK)) >= 0x80u;
}

static void stop_light(Game *g) {
    sea_canthller_hide_light(g);
    restore_colours(g);
    set_a8(g, 6u);
    set_obj8(g, OBJ_STEP, 6u);
}

static void restart_sweep(Game *g, uint8_t angle, uint8_t turn) {
    set_obj8(g, OBJ_X_ACCEL, angle);
    set_obj8(g, OBJ_Y_ACCEL, turn);
}

ROUTINE(update_sea_canthller_part) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sea_canthller_part_start(g); break;
    case 2u: sea_canthller_part_run(g); break;
    case 4u: sea_canthller_part_wreck(g); break;
    default: break;
    }
}

ROUTINE(sea_canthller_part_start) {
    set_a8(g, ram8(g, LOADING_FLAG));
    if (ram8(g, LOADING_FLAG) != 0u) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x40u));
    set_obj8(g, REST_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, REST_ATTR + 1u, 0u);
    set_obj8(g, DONE, 0u);
    uint8_t entry = (uint8_t)(obj8(g, OBJ_PARAM) << 3);
    set_obj16(g, OBJ_HITBOX, rom16(g, SEA_CANTHLLER_PART_START_HITBOX + entry));
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_HEALTH, rom8(g, SEA_CANTHLLER_PART_START_HEALTH + entry));
    set_obj8(g, OBJ_LAYER, rom8(g, SEA_CANTHLLER_PART_START_LAYER + entry));
    set_obj8(g, OBJ_SUB_STATE, rom8(g, SEA_CANTHLLER_PART_START_SUB_STATE + entry));
    g->x = entry;
    set_a8(g, rom8(g, SEA_CANTHLLER_PART_START_DATA + entry));
    set_anim(g);
    if (obj8(g, OBJ_SUB_STATE) == 8u) {
        for (uint32_t i = 0u; i < 14u; i++) {
            set_ram8(g, 0x08EDu + i, rom8(g, SEA_CANTHLLER_PART_START_DATA_2 + i));
        }
        g->x = (uint8_t)(SEA_CANTHLLER_PART_START_DATA_2 + 14u);
        g->y = 0xFBu;
        g->a = 0xFFFFu;
    }
    set_a8(g, 2u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(sea_canthller_part_run) {
    if (ram8(g, WALL_BEATEN) != 0u) {
        if (obj8(g, OBJ_SUB_STATE) == 8u) {
            sea_canthller_hide_light(g);
            copy_light_beam_windows(g);
            restore_colours(g);
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, REST_ATTR)));
        set_a8(g, 4u);
        set_obj8(g, OBJ_INVULNERABLE, 4u);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    sea_canthller_part_follow(g);
    set_a8(g, obj8(g, REST_ATTR));
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, REST_ATTR)));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sea_canthller_part_idle(g); break;
    case 2u: sea_canthller_launch_missiles(g); break;
    case 4u:
    case 6u: sea_canthller_part_shoot(g); break;
    case 8u: sea_canthller_light(g); break;
    default: break;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_WEAKNESS, 0u);
    if (ram8(g, WRAM_SCENE_VARS + 9u) == 0u) {
        set_a8(g, 0u);
        set_obj8(g, OBJ_WEAKNESS, 2u);
        set_a8(g, 2u);
    }
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            sea_canthller_part_break(g);
        }
        set_a8(g, 0x0Eu);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    hurt_player_on_touch(g);
    step_anim(g);
    uint8_t blink = ram8(g, parent_at(g, OBJ_PARAM));
    g->x = obj16(g, PARENT) & 0xFFu;
    set_a8(g, blink);
    if (blink != 0u) {
        set_a8(g, ram8(g, WRAM_FRAME_COUNTER));
        if ((g->a & 1u) != 0u) {
            return;
        }
    }
    draw_near_screen(g);
}

ROUTINE(sea_canthller_part_idle) {
    (void)g;
}

ROUTINE(sea_canthller_light) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: sea_canthller_light_start(g); break;
    case 2u: sea_canthller_light_sweep(g); break;
    case 4u: sea_canthller_light_burn(g); break;
    case 6u: sea_canthller_light_off(g); break;
    default: break;
    }
}

ROUTINE(sea_canthller_light_start) {
    set_ram8(g, WRAM_HDMA_CHANNELS + 28u, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 35u, 0u);
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    reg_write8(g, WBGLOG, 0u);
    set_ram8(g, WINDOW_LOGIC_COPY, 0u);
    reg_write8(g, WOBJLOG, 0u);
    set_ram8(g, OBJ_WINDOW_LOGIC_COPY, 0u);
    set_screen_windows(g);
    reg_write8(g, WH0, 0xFFu);
    reg_write8(g, WH1, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0xE0u);
    set_obj8(g, OBJ_Y_ACCEL, 0xFFu);
    set_a8(g, 2u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(sea_canthller_light_sweep) {
    bool stop = light_must_stop(g);
    if (!stop) {
        check_player_near_light(g);
        stop = !g->z || obj8(g, OBJ_HEALTH) == 0u;
    }
    if (stop) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        stop_light(g);
        return;
    }
    sea_canthller_swing_light(g);
    set_light_beam_colour_math(g);
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    build_wide_beam(g);
    copy_light_beam_windows(g);
    set_a8(g, 1u);
    show_light(g);
    set_a8(g, 0x80u);
    check_light_on_screen(g);
    if (!g->z) {
        return;
    }
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) & 0x7Fu);
    if ((uint8_t)g->a == 0u) {
        play_sound_here(g, 0x73u);
    }
    check_player_in_wide_beam(g);
    if (!g->z) {
        return;
    }
    restart_sweep(g, 0xE0u, 0xFEu);
    if (ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X)) {
        restart_sweep(g, 0x20u, 0x02u);
    }
    set_obj8(g, SWEEPS, 0u);
    save_colours(g);
    set_ram8(g, WRAM_FIXED_RED, 0xFFu);
    set_ram8(g, WRAM_FIXED_GREEN, 0xFFu);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    g->x = obj16(g, PARENT) & 0xFFu;
    g->y &= 0xFFu;
    set_parent8(g, PARENT_ATTACK, 0x40u);
    set_a8(g, 4u);
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(sea_canthller_light_burn) {
    bool stop = light_must_stop(g);
    if (!stop) {
        stop = ram8(g, WRAM_PLAYER_HEALTH) == 0u || obj8(g, OBJ_HEALTH) == 0u;
    }
    if (stop) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        stop_light(g);
        return;
    }
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) & 7u);
    if ((uint8_t)g->a == 0u) {
        play_sound_here(g, 0x2Du);
    }
    sea_canthller_swing_light(g);
    set_light_beam_colour_math(g);
    set_ram8(g, WRAM_WINDOW_BG12, 0x22u);
    set_a8(g, 0x22u);
    random(g);
    uint8_t roll = (uint8_t)g->a;
    set_obj8(g, ANGLE, roll);
    uint8_t colour = (uint8_t)(roll * 3u);
    g->x = colour;
    set_ram8(g, WRAM_FIXED_RED, rom8(g, SEA_CANTHLLER_LIGHT_BURN_FIXED_RED + colour));
    set_ram8(g, WRAM_FIXED_GREEN, rom8(g, SEA_CANTHLLER_LIGHT_BURN_FIXED_GREEN + colour));
    set_a8(g, rom8(g, SEA_CANTHLLER_LIGHT_BURN_FIXED_BLUE + colour));
    set_ram8(g, WRAM_FIXED_BLUE, (uint8_t)g->a);
    build_narrow_beam(g);
    copy_light_beam_windows(g);
    set_a8(g, 1u);
    show_light(g);
    set_a8(g, ram8(g, WRAM_PLAYER_HURT_OFF));
    if (ram8(g, WRAM_PLAYER_HURT_OFF) == 0u) {
        check_player_in_narrow_beam(g);
        if (g->z) {
            set_a8(g, 1u);
            set_ram8(g, WRAM_PLAYER_DAMAGE, 1u);
            damage_player_knockback(g);
        }
    }
    set_a8(g, obj8(g, SWEEPS));
    if (obj8(g, SWEEPS) < 2u) {
        return;
    }
    restart_sweep(g, 0xE0u, 0xFFu);
    set_obj8(g, SWEEPS, 0u);
    restore_colours(g);
    g->x = obj16(g, PARENT) & 0xFFu;
    g->y &= 0xFFu;
    set_parent8(g, PARENT_ATTACK, 0u);
    set_a8(g, 2u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(sea_canthller_light_off) {
    check_player_near_light(g);
    if (!g->z) {
        return;
    }
    check_player_in_light_cover(g);
    if (!g->c) {
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(sea_canthller_launch_missiles) {
    set_a8(g, obj8(g, OBJ_HEALTH));
    if (obj8(g, OBJ_HEALTH) == 0u) {
        return;
    }
    set_a8(g, ram8(g, parent_at(g, PARENT_ATTACK)));
    if ((uint8_t)g->a != 2u) {
        return;
    }
    uint8_t count = ram8(g, MISSILE_COUNT);
    if (count >= 0x80u) {
        count = 0u;
    }
    set_a8(g, count);
    set_ram8(g, MISSILE_COUNT, count);
    for (;;) {
        set_a8(g, ram8(g, MISSILE_COUNT));
        if (ram8(g, MISSILE_COUNT) >= 3u) {
            break;
        }
        find_enemy_shot_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t shot = g->x;
        add_ram8(g, shot + OBJ_ACTIVE, 1);
        set_ram8(g, shot + OBJ_TYPE, 0x13u);
        uint8_t number = ram8(g, MISSILE_COUNT);
        set_ram8(g, shot + OBJ_PARAM, number);
        g->y = (uint16_t)((number & 0x7Fu) * 2u);
        set_ram16(g, shot + OBJ_X,
                  (uint16_t)(rom16(g, SEA_CANTHLLER_LAUNCH_MISSILES_DATA + g->y) + obj16(g, OBJ_X)));
        set_ram16(g, shot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) - 0x000Fu));
        set_ram16(g, shot + OBJ_SUB_STATE, 0u);
        set_ram8(g, shot + OBJ_STATE, 0u);
        play_sound_here(g, 0x13u);
        add_ram8(g, MISSILE_COUNT, 1);
    }
    set_parent8(g, PARENT_ATTACK, 0u);
    g->x = obj16(g, PARENT) & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sea_canthller_part_shoot) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        set_a8(g, obj8(g, OBJ_HEALTH));
        if (obj8(g, OBJ_HEALTH) == 0u) {
            return;
        }
        set_a8(g, ram8(g, parent_at(g, PARENT_ATTACK)));
        g->x = obj16(g, PARENT) & 0xFFu;
        g->y &= 0xFFu;
        if ((uint8_t)g->a != 4u) {
            return;
        }
        start_anim(g, 0x0Bu);
        set_a8(g, 2u);
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    uint8_t flags = obj8(g, OBJ_FRAME_FLAGS);
    set_a8(g, flags);
    if (flags >= 0x80u) {
        g->x = obj16(g, PARENT) & 0xFFu;
        g->y &= 0xFFu;
        set_parent8(g, PARENT_ATTACK, 0u);
        start_anim(g, 0x0Eu);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    set_a8(g, flags & 0x7Fu);
    if ((flags & 0x7Fu) == 0u) {
        return;
    }
    find_enemy_shot_slot(g);
    if (!g->z) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        return;
    }
    uint16_t shot = g->x;
    add_ram8(g, shot + OBJ_ACTIVE, 1);
    set_ram8(g, shot + OBJ_TYPE, 0x12u);
    set_ram8(g, shot + OBJ_PARAM, 0u);
    set_ram8(g, shot + OBJ_STATE, 0u);
    set_ram16(g, shot + OBJ_SUB_STATE, 0u);
    set_ram16(g, shot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + 0x003Cu));
    set_ram16(g, shot + OBJ_Y, obj16(g, OBJ_Y));
    g->a = obj16(g, PARENT);
    set_ram16(g, shot + 0x37u, g->a);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sea_canthller_part_wreck) {
    sea_canthller_part_follow(g);
    if (obj8(g, DONE) == 0u && ram8(g, WALL_BEATEN) < 0x80u) {
        set_a8(g, ram8(g, WRAM_FRAME_COUNTER));
        if ((g->a & 1u) != 0u) {
            draw_near_screen(g);
        }
        return;
    }
    remove_object(g);
}

ROUTINE(sea_canthller_part_follow) {
    uint16_t parent = obj16(g, PARENT);
    set_obj16(g, OBJ_X, ram16(g, (uint16_t)(parent + OBJ_X)));
    g->a = ram16(g, (uint16_t)(parent + OBJ_Y));
    set_obj16(g, OBJ_Y, g->a);
    g->x = parent & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sea_canthller_swing_light) {
    uint8_t angle = (uint8_t)(obj8(g, OBJ_X_ACCEL) + obj8(g, OBJ_Y_ACCEL));
    set_obj8(g, OBJ_X_ACCEL, angle);
    set_a8(g, angle);
    bool turn = obj8(g, OBJ_Y_ACCEL) >= 0x80u ? angle < 0x20u : angle >= 0xE0u;
    if (turn) {
        set_a8(g, (uint8_t)(0u - obj8(g, OBJ_Y_ACCEL)));
        set_obj8(g, OBJ_Y_ACCEL, (uint8_t)g->a);
        add_obj8(g, SWEEPS, 1);
    }
}

ROUTINE(check_player_near_light) {
    g->a = distance_to(ram16(g, WRAM_PLAYER_X), obj16(g, OBJ_X));
    bool near = g->a < 0x0400u;
    if (near) {
        g->a = distance_to(ram16(g, WRAM_PLAYER_Y), obj16(g, OBJ_Y));
        near = g->a < 0x0400u;
    }
    g->z = near;
}

ROUTINE(check_light_on_screen) {
    uint16_t x = obj16(g, OBJ_X);
    uint16_t y = obj16(g, OBJ_Y);
    uint16_t left = ram16(g, WRAM_CAMERA_X);
    uint16_t top = ram16(g, WRAM_CAMERA_Y);
    bool inside = left < x && (uint16_t)(left + 0x0100u) >= x && top < y && (uint16_t)(top + 0x00E0u) >= y;
    g->z = inside;
}

static bool light_points_at_player(Game *g, uint8_t half_width) {
    light_angle_to_player(g);
    uint16_t angle = reg_read16(g, CX4_SPEED);
    g->a = angle;
    if (angle >= 0x0100u) {
        return false;
    }
    set_obj8(g, ANGLE, (uint8_t)angle);
    uint8_t edge = (uint8_t)(obj8(g, OBJ_X_ACCEL) - half_width);
    set_a8(g, edge);
    if (edge >= (uint8_t)angle) {
        return false;
    }
    set_a8(g, (uint8_t)(edge + half_width * 2u));
    return (uint8_t)g->a >= (uint8_t)angle;
}

ROUTINE(check_player_in_wide_beam) {
    g->z = light_points_at_player(g, 0x10u);
}

ROUTINE(check_player_in_narrow_beam) {
    set_a8(g, ram8(g, WRAM_PLAYER_HURT_OFF));
    g->z = ram8(g, WRAM_PLAYER_HURT_OFF) == 0u && light_points_at_player(g, 0x04u);
}

ROUTINE(check_player_in_light_cover) {
    uint16_t player_x = ram16(g, WRAM_PLAYER_X);
    uint16_t player_y = ram16(g, WRAM_PLAYER_Y);
    g->y &= 0xFFu;
    for (g->x = 0u; g->x < 0x18u; g->x = (uint16_t)((g->x + 8u) & 0xFFu)) {
        g->a = player_x;
        if (player_x < rom16(g, CHECK_PLAYER_IN_LIGHT_COVER_DATA + g->x)
            || player_x >= rom16(g, CHECK_PLAYER_IN_LIGHT_COVER_DATA_2 + g->x)) {
            g->a = (uint16_t)(g->x + 8u);
            continue;
        }
        g->a = player_y;
        if (player_y >= rom16(g, CHECK_PLAYER_IN_LIGHT_COVER_DATA_3 + g->x)
            && player_y < rom16(g, CHECK_PLAYER_IN_LIGHT_COVER_DATA_4 + g->x)) {
            g->c = true;
            return;
        }
        g->a = (uint16_t)(g->x + 8u);
    }
    g->c = false;
}

ROUTINE(light_angle_to_player) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    reg_write16(g, CX4_X, (uint16_t)(obj16(g, OBJ_X) + 0x0017u - ram16(g, WRAM_PLAYER_X)));
    reg_write16(g, CX4_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y) - 0x0015u));
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    call_cx4(g, 0x1Fu);
}

static uint16_t beam_angle(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    return (uint16_t)((obj16(g, OBJ_X_ACCEL) - 0x0080u) & 0x00FFu);
}

ROUTINE(build_wide_beam) {
    uint16_t angle = (uint16_t)(beam_angle(g) - 0x0010u);
    reg_write16(g, BEAM_ANGLE_PARAM, angle);
    reg_write16(g, BEAM_ANGLE_PARAM_2, (uint16_t)(angle + 0x0020u));
    reg_write16(g, BEAM_LENGTH_PARAM, 0u);
    build_light_beam(g);
}

ROUTINE(build_narrow_beam) {
    uint16_t angle = beam_angle(g);
    reg_write16(g, BEAM_ANGLE_PARAM, angle);
    reg_write16(g, BEAM_ANGLE_PARAM_2, angle);
    reg_write16(g, BEAM_LENGTH_PARAM, 0x0100u);
    build_light_beam(g);
}

ROUTINE(build_light_beam) {
    reg_write16(g, 0x7F80u, ram16(g, WRAM_CAMERA_X));
    reg_write16(g, 0x7F83u, ram16(g, WRAM_CAMERA_Y));
    reg_write16(g, 0x7F86u, (uint16_t)(obj16(g, OBJ_X) + 0x0017u));
    reg_write16(g, 0x7F89u, (uint16_t)(obj16(g, OBJ_Y) + 0x0018u));
    for (int offset = 0x12; offset >= 0; offset -= 3) {
        reg_write8(g, 0x7F82u + (uint32_t)offset, 0u);
    }
    g->x = 0xFDu;
    call_cx4(g, 0x22u);
}

ROUTINE(sea_canthller_hide_light) {
    set_ram8(g, WRAM_HDMA_CHANNELS + 28u, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 35u, 0u);
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, (uint8_t)(ram8(g, WRAM_COLOUR_SELECT) & 0x0Fu));
    reg_write8(g, WH1, 0u);
    reg_write8(g, WH0, 0xFFu);
    set_screen_windows(g);
    set_ram8(g, WRAM_MESSAGE_STATE, (uint8_t)(ram8(g, WRAM_MESSAGE_STATE) & 0x7Fu));
    set_a8(g, 0x80u);
}

static void copy_window_table(Game *g, uint32_t source, uint32_t target) {
    for (uint32_t i = 0u; i < 0xE2u; i++) {
        set_ram8(g, target + i, reg_read8(g, source + i));
    }
}

ROUTINE(copy_light_beam_windows) {
    bool odd = (ram16(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
    copy_window_table(g, 0x6800u, odd ? 0x1E200u : 0x1E000u);
    copy_window_table(g, 0x6900u, odd ? 0x1E300u : 0x1E100u);
    uint32_t table = odd ? COPY_LIGHT_BEAM_WINDOWS_DATA_2 : COPY_LIGHT_BEAM_WINDOWS_DATA;
    for (uint32_t i = 0u; i < 14u; i++) {
        set_ram8(g, 0x095Cu + i, rom8(g, table + i));
    }
    g->a = 0xFFFFu;
    g->x = (uint8_t)(table + 14u);
    g->y = 0x6Au;
}

ROUTINE(set_light_beam_colour_math) {
    set_ram8(g, WRAM_WINDOW_BG34, 2u);
    set_ram8(g, WRAM_WINDOW_OBJ, (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u ? 0u : 0x22u);
    set_ram8(g, WRAM_COLOUR_SELECT, (uint8_t)((ram8(g, WRAM_COLOUR_SELECT) & 3u) | 0x80u));
    set_a8(g, (uint8_t)(ram8(g, WRAM_COLOUR_MATH) | 0x20u));
    set_ram8(g, WRAM_COLOUR_MATH, (uint8_t)g->a);
}

ROUTINE(sea_canthller_part_break) {
    set_parent8(g, PARENT_BEATEN, (uint8_t)(ram8(g, parent_at(g, PARENT_BEATEN)) - 1u));
    uint8_t entry = (uint8_t)(obj16(g, OBJ_PARAM) << 2);
    g->x = entry;
    g->y &= 0xFFu;
    set_obj16(g, SAVED_X, obj16(g, OBJ_X));
    set_obj16(g, OBJ_X, (uint16_t)(obj16(g, OBJ_X) + rom16(g, SEA_CANTHLLER_PART_BREAK_DATA_2 + entry)));
    set_obj16(g, SAVED_Y, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + rom16(g, SEA_CANTHLLER_PART_BREAK_DATA_3 + entry)));
    spawn_explosion(g);
    set_obj16(g, OBJ_X, obj16(g, SAVED_X));
    set_obj16(g, OBJ_Y, obj16(g, SAVED_Y));
    uint8_t row = (uint8_t)(obj8(g, OBJ_PARAM) << 3);
    g->x = row;
    uint8_t anim = rom8(g, SEA_CANTHLLER_PART_BREAK_DATA + row);
    set_a8(g, anim);
    if (anim < 0x80u) {
        set_anim(g);
        return;
    }
    add_obj8(g, DONE, 1);
    find_effect_slot(g);
    if (g->z) {
        uint16_t wreck = g->x;
        add_ram8(g, wreck + OBJ_ACTIVE, 1);
        set_ram8(g, wreck + OBJ_TYPE, 0x2Bu);
        set_ram8(g, wreck + OBJ_PARAM, (uint8_t)(obj8(g, OBJ_PARAM) + 0x5Fu));
        set_ram8(g, wreck + OBJ_STATE, 0u);
        set_ram8(g, wreck + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & 0xF1u));
        set_ram8(g, wreck + OBJ_X_ACCEL, 0u);
        set_ram8(g, wreck + OBJ_Y_ACCEL, 8u);
        set_ram16(g, wreck + OBJ_SPAWN_FLAG, 0u);
        set_ram16(g, wreck + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, wreck + OBJ_Y, obj16(g, OBJ_Y));
        g->y = obj16(g, PARENT);
        set_ram16(g, wreck + OBJ_X_SPEED, ram16(g, (uint16_t)(g->y + OBJ_X_SPEED)));
        g->a = ram16(g, (uint16_t)(g->y + OBJ_Y_SPEED));
        set_ram16(g, wreck + OBJ_Y_SPEED, g->a);
        set_ram16(g, wreck + OBJ_SUB_STATE, 0u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_a8(g, 4u);
    set_obj8(g, OBJ_STATE, 4u);
}
