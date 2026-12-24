#include "common.h"

#define BALL_LIFE 0x37u

ROUTINE(update_timed_ball_shot) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        set_obj8(g, OBJ_LAYER, 4u);
        set_obj8(g, OBJ_WEAKNESS, 3u);
        set_obj8(g, OBJ_HITBOX, (uint8_t)UPDATE_TIMED_BALL_SHOT_HITBOX);
        set_obj8(g, OBJ_HITBOX + 1u, high_byte(UPDATE_TIMED_BALL_SHOT_HITBOX));
        set_obj8(g, OBJ_DAMAGE, 1u);
        set_obj8(g, OBJ_HEALTH, 0xFFu);
        set_obj8(g, OBJ_INVULNERABLE, 0xFFu);
        set_obj8(g, OBJ_SPRITE_SET, 0x1Cu);
        start_anim(g, 9u);
        set_obj8(g, BALL_LIFE, 0x60u);
        add_obj8(g, OBJ_STATE, 1);
        return;
    }
    if (!far_off_screen(g)) {
        move_object(g);
        hurt_player_on_touch(g);
        add_obj8(g, BALL_LIFE, -1);
        if (obj8(g, BALL_LIFE) != 0u) {
            if (obj8(g, BALL_LIFE) >= 0x10u || (ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
                draw_on_screen(g);
            }
            return;
        }
    }
    remove_enemy(g);
}
