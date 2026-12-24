#include "common.h"

#define SHOT_TIMER 0x37u

ROUTINE(update_fan_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: fan_shot_start(g); break;
    case 2u: fan_shot_fly(g); break;
    default: break;
    }
}

ROUTINE(fan_shot_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_LAYER, 2u);
        set_obj8(g, OBJ_HEALTH, 2u);
        set_obj8(g, OBJ_WEAKNESS, 0u);
        set_obj8(g, OBJ_DAMAGE, 2u);
        set_obj8(g, SHOT_TIMER, 0x3Cu);
        set_obj16(g, OBJ_HITBOX, (uint16_t)FAN_SHOT_START_HITBOX);
        set_obj8(g, OBJ_SPRITE_SET, 0x28u);
        start_anim(g, 4u);
    }
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_VISIBLE, 2u);
        set_obj8(g, OBJ_WEAKNESS, 2u);
        fan_shot_set_offset(g);
        fan_shot_set_speed(g);
        start_anim(g, (uint8_t)(obj8(g, OBJ_PARAM) + 9u));
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(fan_shot_fly) {
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        add_obj8(g, SHOT_TIMER, -1);
        if (obj8(g, SHOT_TIMER) != 0u) {
            uint8_t left;
            move_object(g);
            hurt_player_on_touch(g);
            left = obj8(g, SHOT_TIMER);
            if (left < 0x14u) {
                g->c = (left & 1u) != 0u;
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

ROUTINE(fan_shot_set_offset) {
    uint16_t offset;
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    add_obj16(g, OBJ_Y, sign8(rom8(g, FAN_SHOT_SET_OFFSET_DATA_2 + g->x)));
    offset = sign8(rom8(g, FAN_SHOT_SET_OFFSET_DATA + g->x));
    add_obj16(g, OBJ_X, facing_right(g) ? negate16(offset) : offset);
}

ROUTINE(fan_shot_set_speed) {
    uint16_t angle;
    g->x = obj8(g, OBJ_PARAM);
    angle = rom16(g, (facing_right(g) ? FAN_SHOT_SET_SPEED_DATA_2 : FAN_SHOT_SET_SPEED_DATA) + g->x);
    g->x = (uint8_t)(angle * 4u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, SINE_TABLE + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, COSINE_TABLE + g->x));
}
