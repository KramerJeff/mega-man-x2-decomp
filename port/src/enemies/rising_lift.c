#include "helpers.h"

#define LIFT_TIMER 0x33u
#define LIFT_X 0x0980u
#define LIFT_SPEED 0x0100u
#define AREA_LEFT 0x0880u
#define AREA_RIGHT 0x0A70u

static void begin_lift(Game *g) {
    add_obj8(g, OBJ_STATE, 1);
    set_obj16(g, OBJ_X, LIFT_X);
}

static void run_back_layer_lift(Game *g) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        begin_lift(g);
        set_obj16(g, OBJ_Y, 0x0380u);
        set_obj16(g, OBJ_LAYER, 0x0080u);
        set_obj16(g, OBJ_ANIM_STEP, 0x0570u);
        set_obj16(g, OBJ_Y_SPEED, LIFT_SPEED);
        spawn_rising_lift_platforms(g);
    }
    rising_lift_check_player_area(g);
    if (!g->z) {
        remove_and_respawn(g);
        return;
    }
    rising_lift_switch_back_layer(g);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x1Fu) == 0u && (ram8(g, WRAM_MAIN_LAYERS) & 2u)) {
        play_sound_here(g, 0x71u);
    }
    move_object_y(g);
    back_layer_follow_object(g);
}

ROUTINE(update_rising_lift) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        run_back_layer_lift(g);
        return;
    }
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        begin_lift(g);
        g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
        set_obj16(g, OBJ_Y, rom16(g, UPDATE_RISING_LIFT_Y + g->x));
        set_obj16(g, OBJ_Y_SPEED, LIFT_SPEED);
        set_obj16(g, OBJ_HITBOX, (uint16_t)UPDATE_RISING_LIFT_HITBOX);
    }
    rising_lift_check_player_area(g);
    if (!g->z) {
        remove_object(g);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: rising_lift_rise(g); break;
    case 2u: rising_lift_wrap(g); break;
    default: break;
    }
}

ROUTINE(rising_lift_rise) {
    move_object_y(g);
    rising_lift_carry_player(g);
    if (obj16(g, OBJ_Y) < 0x00D0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, LIFT_TIMER, 0x1Eu);
    }
}

ROUTINE(rising_lift_wrap) {
    move_object_y(g);
    add_obj8(g, LIFT_TIMER, -1);
    if (obj8(g, LIFT_TIMER) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        add_obj16(g, OBJ_Y, 0x0500);
    }
}

ROUTINE(rising_lift_check_player_area) {
    uint16_t x = ram16(g, WRAM_PLAYER_X);
    g->z = x >= AREA_LEFT && (x < AREA_RIGHT || ram16(g, WRAM_PLAYER_Y) >= 0x0350u);
}

ROUTINE(rising_lift_carry_player) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_player_out(g);
    touch_player(g);
    if (obj8(g, OBJ_CONTACT) & 1u) {
        carry_player(g);
    }
}

ROUTINE(spawn_rising_lift_platforms) {
    for (g->y = 5u; g->y != 0u; g->y--) {
        find_enemy_slot(g);
        if (!g->z) {
            break;
        }
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x1Cu);
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)g->y);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(rising_lift_switch_back_layer) {
    uint8_t layers = ram8(g, WRAM_MAIN_LAYERS);
    set_a8(g, 2u);
    g->x = AREA_RIGHT & 0xFFu;
    if (ram16(g, WRAM_PLAYER_X) > AREA_RIGHT) {
        if (ram16(g, WRAM_PLAYER_LAST_X) <= AREA_RIGHT) {
            set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(layers & ~2u));
        }
    } else if (ram16(g, WRAM_PLAYER_LAST_X) > AREA_RIGHT) {
        set_ram8(g, WRAM_MAIN_LAYERS, (uint8_t)(layers | 2u));
    }
}
