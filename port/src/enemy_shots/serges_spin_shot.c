#include "common.h"
#include "cx4.h"

#define SPIN_SIDE 0x34u
#define SPIN_ANGLE 0x35u

ROUTINE(update_serges_spin_shot) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        uint16_t speed;
        add_obj8(g, OBJ_STATE, 1);
        serges_set_palette_5(g);
        set_obj8(g, OBJ_LAYER, 6u);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_power(g, 1u);
        reg_write16(g, CX4_X, (uint16_t)((obj16(g, SPIN_ANGLE) + 0xFF80u) & 0x01FFu));
        reg_write16(g, CX4_Y, 0x0600u);
        reg_write8(g, CX4_X_HIGH, 0u);
        reg_write8(g, CX4_Y_HIGH, 0u);
        call_cx4(g, 0x10u);
        speed = reg_read16(g, CX4_SPEED);
        if ((obj8(g, SPIN_SIDE) & 0x40u) == 0u) {
            speed = negate16(speed);
        }
        set_obj16(g, OBJ_X_SPEED, speed);
        set_obj16(g, OBJ_Y_SPEED, negate16(reg_read16(g, CX4_X_SPEED)));
        set_obj16(g, OBJ_HITBOX, (uint16_t)UPDATE_SERGES_SPIN_SHOT_HITBOX);
        set_obj8(g, OBJ_SPRITE_SET, 0x7Cu);
        set_obj8(g, OBJ_VISIBLE, 0x7Cu);
        set_a8(g, 0x0Du);
        serges_set_anim(g);
        return;
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_enemy(g);
        return;
    }
    move_object(g);
    hurt_player_on_touch(g);
    serges_step_anim(g);
    draw_on_screen(g);
}
