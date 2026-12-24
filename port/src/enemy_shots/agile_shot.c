#include "common.h"

#define WAVE_HUM_TIMER 0x39u
#define SCRAP_KIND 0x37u
#define SCRAP_STOP_X 0x38u

ROUTINE(update_agile_shot) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: agile_wave_split(g); break;
    case 2u:
    case 4u: agile_wave(g); break;
    case 6u: agile_scrap(g); break;
    default: break;
    }
}

ROUTINE(agile_wave_split) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: agile_wave_split_start(g); break;
    case 2u: agile_wave_split_wait(g); break;
    case 4u: agile_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(agile_wave_split_start) {
    set_obj8(g, OBJ_LAYER, 0u);
    set_power(g, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    add_obj16(g, OBJ_X, facing_right(g) ? 4 : -4);
    start_anim(g, 8u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(agile_wave_split_wait) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_a8(g, 2u);
        agile_wave_split_spawn(g);
        set_a8(g, 4u);
        agile_wave_split_spawn(g);
        set_obj8(g, OBJ_STATE, 4u);
    }
    draw_on_screen(g);
}

ROUTINE(agile_shot_remove) {
    remove_enemy(g);
}

ROUTINE(agile_wave_split_spawn) {
    uint8_t param = (uint8_t)g->a;
    find_enemy_shot_slot(g);
    if (!g->z) {
        return;
    }
    set_ram8(g, g->x + OBJ_ACTIVE, (uint8_t)(ram8(g, g->x + OBJ_ACTIVE) + 1u));
    set_ram8(g, g->x + OBJ_TYPE, 0x2Au);
    set_ram8(g, g->x + OBJ_PARAM, param);
    set_ram8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
}

ROUTINE(agile_wave) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: agile_wave_start(g); break;
    case 2u: agile_wave_run(g); break;
    case 4u: agile_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(agile_wave_start) {
    set_obj8(g, OBJ_LAYER, 2u);
    set_power(g, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)AGILE_WAVE_START_HITBOX);
    add_obj16(g, OBJ_X, facing_right(g) ? -6 : 6);
    set_obj16(g, OBJ_X_SPEED, 0u);
    g->x = obj8(g, OBJ_PARAM);
    set_obj16(g, OBJ_Y_SPEED, g->x == 2u ? 0x0380u : 0xFC80u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    start_anim(g, 9u);
    set_obj8(g, WAVE_HUM_TIMER, 1u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(agile_wave_run) {
    if (far_off_screen(g)) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    step_anim(g);
    if (obj8(g, OBJ_PARAM) != 2u) {
        add_obj8(g, WAVE_HUM_TIMER, -1);
        if (obj8(g, WAVE_HUM_TIMER) == 0u) {
            set_obj8(g, WAVE_HUM_TIMER, 0x0Au);
            play_sound_here(g, 0x70u);
        }
    }
    move_object(g);
    if (obj8(g, OBJ_PARAM) != 2u) {
        g->x = obj8(g, OBJ_SUB_STATE);
        switch (g->x) {
        case 0u: agile_wave_fall(g); break;
        case 2u: agile_wave_along_floor(g); break;
        default: break;
        }
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

ROUTINE(agile_wave_fall) {
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        set_obj16(g, OBJ_X_SPEED, facing_right(g) ? 0xFC80u : 0x0380u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(agile_wave_along_floor) {
    uint8_t touch;
    collide_terrain(g);
    touch = obj8(g, OBJ_TERRAIN_TOUCH);
    if ((touch & 0x03u) != 0u || (touch & 0x04u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(agile_scrap) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: agile_scrap_start(g); break;
    case 2u: agile_scrap_fly(g); break;
    case 4u: agile_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(agile_scrap_start) {
    uint16_t speed;
    uint8_t flip = 0u;
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) + 2u));
    set_obj8(g, OBJ_LAYER, 4u);
    set_power(g, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    g->x = (uint8_t)((obj8(g, SCRAP_KIND) & 0x7Fu) << 3);
    set_obj16(g, OBJ_X, rom16(g, AGILE_SCRAP_START_X + g->x));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_SCENE_VARS + 2u) - rom16(g, AGILE_SCRAP_START_DATA + g->x)));
    speed = rom16(g, AGILE_SCRAP_START_DATA_2 + g->x);
    if ((speed & 0x8000u) == 0u) {
        flip = 0x40u;
    }
    set_obj16(g, OBJ_X_SPEED, speed);
    set_obj16(g, SCRAP_STOP_X, rom16(g, AGILE_SCRAP_START_DATA_3 + g->x));
    set_obj16(g, OBJ_Y_SPEED, 0u);
    g->y = flip;
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | flip));
    start_anim(g, 0x0Au);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(agile_scrap_fly) {
    if ((obj8(g, SCRAP_KIND) & 0x80u) == 0u) {
        if (far_off_screen(g)) {
            set_obj8(g, OBJ_STATE, 4u);
        } else {
            step_anim(g);
            move_object(g);
        }
    } else {
        step_anim(g);
        move_object(g);
        if (obj16(g, OBJ_X) == obj16(g, SCRAP_STOP_X)) {
            set_ram8(g, WRAM_SCENE_VARS + 4u, 0u);
            set_ram16(g, WRAM_SCENE_VARS + 5u, obj16(g, OBJ_X));
            set_ram16(g, WRAM_SCENE_VARS + 7u, obj16(g, OBJ_Y));
            set_ram16(g, WRAM_SCENE_VARS + 9u, obj16(g, OBJ_X_SPEED));
            set_obj8(g, OBJ_STATE, 4u);
        }
    }
    draw_on_screen(g);
}
