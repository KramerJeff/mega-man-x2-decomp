#include "common.h"

#define SCRATCH_MUZZLE_Y 0x0002u

ROUTINE(charged_shot_start) {
    init_buster_shot(g);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) + ram16(g, SCRATCH_MUZZLE_Y)));
    set_hitbox(g, CHARGED_SHOT_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)CHARGED_SHOT_START_TILE_SET);
    set_speed_by_facing(g, 0x0600u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Eu);
    start_anim(g, 0x00u);
}

ROUTINE(charged_shot_grow) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        start_anim(g, 0x00u);
    }
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    step_anim(g);
    move_shot_to_muzzle(g);
    set_hitbox(g, CHARGED_SHOT_START_HITBOX + (obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu));
}

ROUTINE(charged_shot_fly) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_hitbox(g, CHARGED_SHOT_FLY_HITBOX);
        start_anim(g, 0x01u);
    }
    move_object(g);
    step_anim(g);
}

ROUTINE(charged_shot_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: charged_shot_grow(g); break;
    case 2u: charged_shot_fly(g); break;
    default: break;
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_INVULNERABLE, 4u);
    }
}

ROUTINE(charged_shot_pierce) {
    set_obj8(g, OBJ_STATE, 2u);
    charged_shot_run(g);
}

ROUTINE(charged_shot_deflect_begin) {
    move_to_hit_point(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    start_anim(g, 0x03u);
}

ROUTINE(charged_shot_deflect_end) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    } else {
        step_anim(g);
    }
}

ROUTINE(charged_shot_deflected) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: charged_shot_deflect_begin(g); break;
    case 2u: charged_shot_deflect_end(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(charged_shot_hit_begin) {
    move_to_hit_point(g);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    draw_on_screen(g);
    start_anim(g, 0x02u);
}

ROUTINE(charged_shot_hit_fade) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(charged_shot_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(charged_shot_hit) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: charged_shot_hit_begin(g); break;
    case 2u: charged_shot_hit_fade(g); break;
    case 4u: charged_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(update_charged_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: charged_shot_start(g); break;
    case 2u: charged_shot_run(g); break;
    case 4u: charged_shot_deflected(g); break;
    case 6u: charged_shot_pierce(g); break;
    case 8u: charged_shot_hit(g); break;
    default: break;
    }
    load_frame_tiles(g);
}
