#include "common.h"

#define OBJ_LIFE OBJ_GROUP
#define UPPERCUT_GOING 0x10u

ROUTINE(update_uppercut_spark) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_SPRITE_SET, 0x40u);
        set_obj8(g, OBJ_LIFE, 0x20u);
        uint16_t speed = (uint16_t)(random8(g) + 0x0100u);
        set_obj16(g, OBJ_X_SPEED, faces_right(g) ? (uint16_t)(0u - speed) : speed);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_Y_ACCEL, 0x0008u);
        start_anim(g, (uint8_t)((random8(g) & 1u) + 1u));
        return;
    }
    if ((ram8(g, WRAM_PLAYER_SCENE_FLAGS) & UPPERCUT_GOING) != 0u) {
        add_obj8(g, OBJ_LIFE, -1);
        if (obj8(g, OBJ_LIFE) != 0u) {
            move_brake_both(g);
            draw_on_screen(g);
            return;
        }
    }
    remove_object(g);
}
