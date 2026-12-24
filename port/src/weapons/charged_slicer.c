#include "common.h"

#define OBJ_BREAK_STEP 0x37u
#define BLADE_TYPE 0x14u
#define FALL_LIMIT 0xF8u

ROUTINE(charged_slicer_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_BREAK_STEP, 0u);
    set_obj8(g, OBJ_TILE_BASE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    }
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 4u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, CHARGED_SLICER_START_X_SPEED + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, CHARGED_SLICER_START_Y_SPEED + g->x));
    g->x >>= 1;
    set_obj16(g, OBJ_Y_ACCEL, rom16(g, CHARGED_SLICER_START_Y_ACCEL + g->x));
    set_hitbox(g, CHARGED_SLICER_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)CHARGED_SLICER_START_TILE_SET);
    set_obj8(g, OBJ_SPRITE_SET, 0x87u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        start_anim(g, 0x01u);
    } else {
        move_shot_to_muzzle_long(g);
        start_anim(g, 0x00u);
        load_frame_tiles(g);
    }
    draw_on_screen(g);
}

static void spawn_blades(Game *g) {
    for (g->y = 4u; g->y != 0u; g->y--) {
        find_shot_slot(g);
        if (!g->z) {
            break;
        }
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, BLADE_TYPE);
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)g->y);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
}

ROUTINE(charged_slicer_split) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        start_anim(g, 0x01u);
        spawn_blades(g);
    }
    step_anim(g);
}

ROUTINE(charged_slicer_rise) {
    step_anim(g);
    move_brake_both(g);
    if (obj8(g, OBJ_Y_SPEED + 1u) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_Y_ACCEL, 0x60u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        start_anim(g, 0x02u);
    }
}

ROUTINE(charged_slicer_rain) {
    if ((uint16_t)(ram16(g, WRAM_CAMERA_Y) - obj16(g, OBJ_Y)) >= 0x8000u && obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    move_brake_both(g);
    if ((uint8_t)(FALL_LIMIT - obj8(g, OBJ_Y_SPEED + 1u)) < 0x80u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, FALL_LIMIT);
    }
}

ROUTINE(charged_slicer_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: charged_slicer_split(g); break;
    case 2u: charged_slicer_rise(g); break;
    case 4u: charged_slicer_rain(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(charged_slicer_break_begin) {
    set_obj8(g, OBJ_BREAK_STEP, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    play_sound_here(g, 0x3Eu);
    set_hitbox(g, CHARGED_SLICER_BREAK_BEGIN_HITBOX);
    start_anim(g, 0x03u);
}

ROUTINE(charged_slicer_break_end) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_INVULNERABLE, 0x0Au);
    }
    step_anim(g);
}

ROUTINE(charged_slicer_break) {
    set_obj8(g, OBJ_INVULNERABLE, obj8(g, OBJ_INVULNERABLE) ^ 1u);
    g->x = obj8(g, OBJ_BREAK_STEP);
    switch (g->x) {
    case 0u: charged_slicer_break_begin(g); break;
    case 2u: charged_slicer_break_end(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(charged_slicer_hit) {
    set_obj8(g, OBJ_STATE, 8u);
    charged_slicer_break(g);
}

ROUTINE(charged_slicer_remove) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    }
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(update_charged_slicer) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: charged_slicer_start(g); break;
    case 0x02u: charged_slicer_run(g); break;
    case 0x04u:
    case 0x06u: charged_slicer_hit(g); break;
    case 0x08u: charged_slicer_break(g); break;
    case 0x0Au: charged_slicer_remove(g); break;
    default: break;
    }
}
