#include "common.h"

#define AIMED_TIMER 0x37u

ROUTINE(update_aimed_shot) {
    if (obj8(g, OBJ_STATE) == 0u) {
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | 0x30u));
        set_power(g, 3u);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_obj8(g, OBJ_WEAKNESS, 0u);
        set_obj8(g, AIMED_TIMER, 0x5Au);
        g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 4u);
        set_obj16(g, OBJ_X_SPEED, rom16(g, SINE_TABLE + g->x));
        set_obj16(g, OBJ_Y_SPEED, rom16(g, COSINE_TABLE + g->x));
        set_obj16(g, OBJ_HITBOX, (uint16_t)UPDATE_AIMED_SHOT_HITBOX);
        start_anim(g, 5u);
        add_obj8(g, OBJ_STATE, 1);
        return;
    }
    if (!far_off_screen(g)) {
        add_obj8(g, AIMED_TIMER, -1);
        if (obj8(g, AIMED_TIMER) != 0u) {
            step_anim(g);
            move_object(g);
            hurt_player_on_touch(g);
            if (obj8(g, AIMED_TIMER) < 0x1Eu) {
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
