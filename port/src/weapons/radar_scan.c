#include "common.h"

#define OBJ_FOUND_X 0x37u
#define OBJ_FOUND_Y 0x39u
#define OBJ_TIMER 0x3Bu
#define SCAN_TARGET_TYPE 0x3Bu
#define SCAN_TYPE 0x02u
#define SCAN_HIDDEN 0x40u
#define CX4_DX 0x7F80u
#define CX4_DY 0x7F83u
#define CX4_SPEED 0x7F86u
#define CX4_SPEED_HIGH 0x7F88u
#define CX4_X_STEP 0x7F89u
#define CX4_Y_STEP 0x7F8Cu
#define ARRIVED 0x000Cu

static void run_chip(Game *g, uint16_t command) {
    set_a8(g, 0x02u);
    g->y = command;
    cx4_run(g);
}

ROUTINE(radar_scan_aim) {
    reg_write16(g, CX4_DX, (uint16_t)(obj16(g, OBJ_FOUND_X) - obj16(g, OBJ_X)));
    reg_write16(g, CX4_DY, (uint16_t)(obj16(g, OBJ_FOUND_Y) - obj16(g, OBJ_Y)));
    reg_write16(g, CX4_SPEED, 0x0400u);
    reg_write8(g, CX4_SPEED_HIGH, 0u);
}

ROUTINE(radar_scan_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 2u);
    set_obj8(g, OBJ_VISIBLE, 2u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x36u));
    set_obj8(g, OBJ_GROUP, 0u);
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) + 0xFFF0u));
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_speed_by_facing(g, 0x0200u);
    set_obj8(g, OBJ_TIMER, 0x3Cu);
    set_obj8(g, OBJ_SPRITE_SET, 0x93u);
    start_anim(g, 0x00u);
}

static void look_for_target(Game *g) {
    set_obj8(g, OBJ_TYPE, SCAN_TARGET_TYPE);
    list_same_effects(g);
    set_a8(g, (uint8_t)g->y);
    if ((uint8_t)g->y != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        g->x = ram16(g, 0x0000u);
        set_obj16(g, OBJ_FOUND_X, ram16(g, g->x + OBJ_X));
        set_obj16(g, OBJ_FOUND_Y, ram16(g, g->x + OBJ_Y));
        g->x &= 0xFFu;
    }
    set_obj8(g, OBJ_TYPE, SCAN_TYPE);
    set_a8(g, SCAN_TYPE);
}

ROUTINE(radar_scan_search) {
    move_object_x(g);
    uint8_t timer = obj8(g, OBJ_TIMER);
    set_a8(g, timer);
    if (timer != 0u) {
        add_obj8(g, OBJ_TIMER, -1);
    } else {
        look_for_target(g);
    }
}

ROUTINE(radar_scan_home_in) {
    radar_scan_aim(g);
    run_chip(g, 0x15u);
    if (reg_read16(g, CX4_DX) < ARRIVED) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_TIMER, 0x78u);
        start_anim(g, 0x01u);
        return;
    }
    radar_scan_aim(g);
    run_chip(g, 0x0Du);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, CX4_X_STEP));
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)(0u - reg_read16(g, CX4_Y_STEP)));
    move_object(g);
}

ROUTINE(radar_scan_found) {
    add_obj8(g, OBJ_TIMER, -1);
    if (obj8(g, OBJ_TIMER) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_TIMER, 0x3Cu);
    }
    uint8_t beat = obj8(g, OBJ_TIMER) & 0x0Fu;
    set_a8(g, beat);
    if (beat == 0u) {
        play_sound_here(g, 0x59u);
    }
}

ROUTINE(radar_scan_blink_out) {
    add_obj8(g, OBJ_TIMER, -1);
    if (obj8(g, OBJ_TIMER) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    uint8_t group = obj8(g, OBJ_GROUP) ^ SCAN_HIDDEN;
    set_obj8(g, OBJ_GROUP, group);
    set_a8(g, group);
}

ROUTINE(radar_scan_run) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: radar_scan_search(g); break;
    case 2u: radar_scan_home_in(g); break;
    case 4u: radar_scan_found(g); break;
    case 6u: radar_scan_blink_out(g); break;
    default: break;
    }
    step_anim(g);
    if ((obj8(g, OBJ_GROUP) & SCAN_HIDDEN) == 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(radar_scan_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(update_radar_scan) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: radar_scan_start(g); break;
    case 2u: radar_scan_run(g); break;
    case 4u: radar_scan_remove(g); break;
    default: break;
    }
}
