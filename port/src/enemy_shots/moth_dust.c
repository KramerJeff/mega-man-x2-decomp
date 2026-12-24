#include "common.h"

#define DUST_ATTR 0x37u
#define DUST_CLOCK 0x3Au

ROUTINE(update_moth_dust) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: moth_dust_start(g); break;
    case 2u: moth_dust_fall(g); break;
    default: break;
    }
}

ROUTINE(moth_dust_start) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 115u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 115u));
    set_obj8(g, DUST_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 115u));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0xFFu);
    set_obj16(g, OBJ_HITBOX, (uint16_t)MOTH_DUST_START_HITBOX);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
    set_obj8(g, OBJ_SPRITE_SET, 0x69u);
    start_anim(g, 0u);
    set_obj8(g, DUST_CLOCK, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(moth_dust_fall) {
    if (far_off_screen(g)) {
        remove_enemy(g);
        return;
    }
    add_obj8(g, DUST_CLOCK, 1);
    set_a8(g, obj8(g, DUST_CLOCK) & 0x0Fu);
    if ((obj8(g, DUST_CLOCK) & 0x0Fu) == 0u) {
        find_effect_slot(g);
        if (g->z) {
            set_ram8(g, g->x + OBJ_ACTIVE, (uint8_t)(ram8(g, g->x + OBJ_ACTIVE) + 1u));
            set_ram8(g, g->x + OBJ_TYPE, 0x10u);
            set_ram8(g, g->x + OBJ_PARAM, 0x23u);
            set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            set_ram8(g, g->x + OBJ_STATE, 0u);
            set_ram8(g, g->x + OBJ_SUB_STATE, 0x10u);
            set_ram8(g, g->x + OBJ_STEP, 0u);
            set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
            set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
            set_ram16(g, g->x + OBJ_Y_SPEED, 0xFF00u);
            set_ram16(g, g->x + OBJ_X_SPEED, 0u);
        }
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    move_object(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
}
