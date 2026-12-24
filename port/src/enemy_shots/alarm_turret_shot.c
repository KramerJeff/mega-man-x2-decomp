#include "common.h"

#define ALARM_TIMER 0x33u

static void set_boosted_speed(Game *g, uint32_t speed, uint32_t table, uint16_t index) {
    g->a = rom16(g, table + index);
    alarm_turret_speed_up_shot(g);
    set_obj16(g, speed, g->a);
}

ROUTINE(update_alarm_turret_shot) {
    if (obj8(g, OBJ_STATE) == 0u) {
        uint8_t index;
        set_obj8(g, OBJ_LAYER, 4u);
        set_obj8(g, ALARM_TIMER, 0x2Du);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x30u));
        direction_to_player(g);
        index = (uint8_t)((uint8_t)g->a * 4u);
        g->x = index;
        set_boosted_speed(g, OBJ_X_SPEED, SINE_TABLE, index);
        set_boosted_speed(g, OBJ_Y_SPEED, COSINE_TABLE, index);
        set_obj16(g, OBJ_HITBOX, (uint16_t)UPDATE_ALARM_TURRET_SHOT_HITBOX);
        set_power(g, 2u);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_obj8(g, OBJ_WEAKNESS, 0u);
        start_anim(g, 3u);
        add_obj8(g, OBJ_STATE, 1);
        return;
    }
    if (!far_off_screen(g)) {
        add_obj8(g, ALARM_TIMER, -1);
        if (obj8(g, ALARM_TIMER) != 0u) {
            step_anim(g);
            move_object(g);
            hurt_player_on_touch(g);
            if (obj8(g, ALARM_TIMER) < 0x14u) {
                g->c = (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
                if (!g->c) {
                    return;
                }
            }
            draw_on_screen(g);
            return;
        }
    }
    remove_enemy(g);
}

ROUTINE(alarm_turret_speed_up_shot) {
    uint16_t speed = g->a;
    g->a = (uint16_t)(((speed >> 1) | (speed & 0x8000u)) + speed);
}

ROUTINE(alarm_turret_push_player) {
    uint16_t hitbox = obj16(g, OBJ_HITBOX);
    set_obj16(g, OBJ_HITBOX, (uint16_t)ALARM_TURRET_PUSH_PLAYER_HITBOX);
    g->x = 0x09D8u;
    check_overlap(g);
    if (g->c) {
        set_ram8(g, WRAM_PLAYER_CONTACT, (uint8_t)(ram8(g, WRAM_PLAYER_CONTACT) | 0xC0u));
        g->y = ram16(g, 0u);
        if (g->y & 0x8000u) {
            set_ram8(g, WRAM_PLAYER_CONTACT, (uint8_t)(ram8(g, WRAM_PLAYER_CONTACT) & ~0x40u));
        }
    }
    g->x = hitbox & 0xFFu;
    set_obj16(g, OBJ_HITBOX, hitbox);
}
