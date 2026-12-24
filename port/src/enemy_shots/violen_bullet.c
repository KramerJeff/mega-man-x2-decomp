#include "common.h"

#define BULLET_TIMER 0x33u
#define BULLET_FACING_WORD 0x33u

static bool fires_right(const Game *g) {
    return (obj16(g, BULLET_FACING_WORD) & 0x4000u) != 0u;
}

ROUTINE(update_violen_bullet) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        uint16_t speed;
        uint16_t offset;
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 124u));
        set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 124u));
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_obj8(g, OBJ_DAMAGE, 2u);
        set_obj8(g, OBJ_WEAKNESS, 2u);
        set_obj8(g, OBJ_HEALTH, 2u);
        g->x = obj8(g, OBJ_PARAM);
        g->x = (uint8_t)(rom16(g, UPDATE_VIOLEN_BULLET_DATA + g->x) * 4u);
        speed = (uint16_t)(rom16(g, SINE_TABLE + g->x) * 2u);
        set_obj16(g, OBJ_X_SPEED, fires_right(g) ? speed : negate16(speed));
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(rom16(g, COSINE_TABLE + g->x) * 2u));
        g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
        offset = sign8(rom8(g, UPDATE_VIOLEN_BULLET_DATA_2 + g->x));
        add_obj16(g, OBJ_X, fires_right(g) ? negate16(offset) : offset);
        add_obj16(g, OBJ_Y, sign8(rom8(g, UPDATE_VIOLEN_BULLET_DATA_3 + g->x)));
        set_obj16(g, OBJ_HITBOX, (uint16_t)UPDATE_VIOLEN_BULLET_HITBOX);
        set_obj8(g, BULLET_TIMER, 0x1Eu);
        set_obj8(g, OBJ_VISIBLE, 0x1Eu);
        set_obj8(g, OBJ_SPRITE_SET, 0x7Au);
        set_a8(g, 0u);
        violen_set_anim(g);
        return;
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_enemy(g);
        return;
    }
    add_obj8(g, BULLET_TIMER, -1);
    if (obj8(g, BULLET_TIMER) == 0u) {
        set_a8(g, 1u);
        violen_set_anim(g);
    }
    violen_step_anim(g);
    move_object(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
}
