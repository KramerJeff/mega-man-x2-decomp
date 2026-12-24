#include "common.h"

ROUTINE(update_agile_wave) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        uint8_t attr;
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_LAYER, 4u);
        set_obj8(g, OBJ_HEALTH, 0x7Fu);
        set_obj8(g, OBJ_WEAKNESS, 0u);
        set_obj8(g, OBJ_DAMAGE, 1u);
        set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 90u));
        attr = (uint8_t)((ram8(g, WRAM_SPRITE_SET_ATTR + 90u) & 0xF1u) | 0x0Au);
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | attr));
        g->x = obj8(g, OBJ_PARAM);
        add_obj16(g, OBJ_Y, g->x != 0u ? -0x37 : -0x5E);
        add_obj16(g, OBJ_X, facing_right(g) ? 0x2A : -0x2A);
        set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0x0400u : 0xFC00u);
        set_obj8(g, OBJ_SPRITE_SET, 0x45u);
        start_anim(g, obj8(g, OBJ_PARAM));
        draw_near_screen(g);
        return;
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_enemy(g);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: agile_wave_form(g); break;
    case 2u: agile_wave_fly(g); break;
    default: break;
    }
    agile_wave_set_hitbox(g);
    take_shot_hits(g);
    hurt_player_on_touch(g);
    g->c = (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
    if (g->c) {
        draw_near_screen(g);
    }
}

ROUTINE(agile_wave_form) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    step_anim(g);
}

ROUTINE(agile_wave_fly) {
    move_object_x(g);
}

ROUTINE(agile_wave_set_hitbox) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)((obj16(g, OBJ_FRAME_FLAGS) & 0x000Fu) * 4u + 0xE0CCu));
}
