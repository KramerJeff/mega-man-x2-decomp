#include "helpers.h"

#define LIGHT_TIMER 0x33u
#define LIGHT_PERIOD 0x34u
#define LIGHT_ALARM_TIMER 0x3Au
#define LIGHT_SAVED_X 0x3Bu
#define LIGHT_SAVED_Y 0x3Du
#define ALARMS (WRAM_SCENE_VARS + 4u)
#define ROOM_END 0x1BC0u

ROUTINE(update_searchlight) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: searchlight_start(g); break;
    case 2u: searchlight_sweep(g); break;
    case 4u: searchlight_alarm(g); break;
    default: break;
    }
}

ROUTINE(searchlight_start) {
    uint8_t path;
    init_object(g);
    set_obj8(g, OBJ_LAYER, 8u);
    path = (uint8_t)(obj8(g, OBJ_PARAM) * 5u);
    g->x = path;
    set_obj16(g, 0x35u, rom16(g, SEARCHLIGHT_START_DATA + path));
    set_obj16(g, OBJ_X_SPEED, rom16(g, SEARCHLIGHT_START_DATA + path));
    set_obj16(g, 0x37u, rom16(g, SEARCHLIGHT_START_DATA_2 + path));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, SEARCHLIGHT_START_DATA_2 + path));
    set_obj16(g, OBJ_HITBOX, (uint16_t)SEARCHLIGHT_START_HITBOX);
    set_obj8(g, LIGHT_PERIOD, rom8(g, SEARCHLIGHT_START_DATA_3 + path));
    set_obj8(g, LIGHT_TIMER, obj8(g, LIGHT_PERIOD) >> 1);
    start_anim(g, 0u);
    searchlight_sweep(g);
}

static bool is_beam_only(const Game *g) {
    return (obj8(g, OBJ_PARAM) & 0x80u) != 0u;
}

static bool player_gone(const Game *g) {
    return !((uint16_t)(ram16(g, WRAM_PLAYER_X) - ROOM_END) & 0x8000u);
}

static void leave(Game *g) {
    if (is_beam_only(g)) {
        set_ram8(g, WRAM_FIXED_RED, 0u);
    }
    remove_and_respawn(g);
}

static bool sees_player(Game *g) {
    uint8_t tile;
    g->x = 0x09D8u;
    check_overlap(g);
    g->x &= 0xFFu;
    if (!g->c) {
        return false;
    }
    set_obj16(g, LIGHT_SAVED_X, obj16(g, OBJ_X));
    set_obj16(g, LIGHT_SAVED_Y, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    tile = (uint8_t)g->a;
    set_ram8(g, 0x0000u, tile);
    set_obj16(g, OBJ_X, obj16(g, LIGHT_SAVED_X));
    set_obj16(g, OBJ_Y, obj16(g, LIGHT_SAVED_Y));
    return tile != 0x0Fu;
}

static void raise_alarm(Game *g) {
    add_ram8(g, ALARMS, 1);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x13u);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, LIGHT_ALARM_TIMER, 0x0Fu);
}

static void flicker(Game *g) {
    if ((ram8(g, WRAM_FRAME_COUNTER) + obj8(g, OBJ_PARAM)) & 1u) {
        draw_on_screen(g);
    }
}

ROUTINE(searchlight_sweep) {
    bool spotted = is_beam_only(g);
    if (!spotted) {
        move_object(g);
        spotted = sees_player(g);
    }
    if (spotted) {
        raise_alarm(g);
    } else {
        add_obj8(g, LIGHT_TIMER, -1);
        if (obj8(g, LIGHT_TIMER) == 0u) {
            set_obj16(g, OBJ_X_SPEED, (uint16_t)-obj16(g, OBJ_X_SPEED));
            set_obj16(g, OBJ_Y_SPEED, (uint16_t)-obj16(g, OBJ_Y_SPEED));
            set_obj8(g, LIGHT_TIMER, obj8(g, LIGHT_PERIOD));
        }
    }
    if (!is_beam_only(g)) {
        step_anim(g);
        searchlight_check_near_screen(g);
        if (g->c) {
            leave(g);
            return;
        }
        flicker(g);
    }
    if (player_gone(g)) {
        leave(g);
    }
}

ROUTINE(searchlight_alarm) {
    uint8_t time;
    uint8_t red;
    if (player_gone(g)) {
        leave(g);
        return;
    }
    add_obj8(g, LIGHT_ALARM_TIMER, 1);
    time = obj8(g, LIGHT_ALARM_TIMER);
    if (time == 0x90u) {
        set_ram8(g, ALARMS, 0u);
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_ram8(g, WRAM_FIXED_RED, 0u);
    } else {
        if ((time & 0x1Fu) == 1u) {
            play_sound_here(g, 0x7Au);
        } else {
            time &= 0x1Fu;
        }
        red = (uint8_t)(time - 0x10u);
        if (red & 0x80u) {
            red = (uint8_t)-red;
        }
        set_ram8(g, WRAM_FIXED_RED, red);
    }
    if (!is_beam_only(g)) {
        flicker(g);
    }
}

ROUTINE(searchlight_check_near_screen) {
    g->c = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X) + 0x00A0u) >= 0x0240u;
    if (!g->c) {
        g->c = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y) + 0x00A0u) >= 0x0220u;
    }
}
