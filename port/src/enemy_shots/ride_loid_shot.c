#include "common.h"

ROUTINE(update_ride_loid_shot) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_WEAKNESS, 0u);
        set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x40u) | 0x34u));
        set_obj8(g, OBJ_LAYER, 0u);
        set_power(g, 1u);
        set_obj8(g, OBJ_VISIBLE, 1u);
        set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0x0300u : 0xFD00u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)UPDATE_RIDE_LOID_SHOT_HITBOX);
        set_obj8(g, OBJ_SPRITE_SET, 8u);
        start_anim(g, 4u);
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_enemy(g);
        return;
    }
    move_object_x(g);
    draw_on_screen(g);
    hurt_player_on_touch(g);
}
