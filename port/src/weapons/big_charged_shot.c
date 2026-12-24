#include "common.h"

#define OBJ_MUZZLE_INDEX 0x3Cu

static void fit_hitbox_to_frame(Game *g) {
    set_hitbox(g, BIG_CHARGED_SHOT_DEFLECT_END_DATA + (obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) * 4u);
}

static void follow_muzzle_x(Game *g) {
    g->x = obj8(g, OBJ_MUZZLE_INDEX);
    uint16_t offset = rom8(g, MUZZLE_X + g->x);
    if (!faces_right(g)) {
        offset = (uint16_t)(0u - offset);
    }
    set_obj16(g, OBJ_X, (uint16_t)(offset + ram16(g, WRAM_PLAYER_X)));
}

ROUTINE(big_charged_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 2u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    move_shot_to_muzzle_long(g);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)BIG_CHARGED_SHOT_START_TILE_SET);
    set_obj8(g, OBJ_SPRITE_SET, 0x9Eu);
}

ROUTINE(big_charged_shot_grow) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        start_anim(g, 0x00u);
    }
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    step_anim(g);
    follow_muzzle_x(g);
}

ROUTINE(big_charged_shot_fly) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_speed_by_facing(g, 0x0800u);
        start_anim(g, 0x01u);
    } else {
        move_object_x(g);
        step_anim(g);
    }
}

ROUTINE(big_charged_shot_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: big_charged_shot_grow(g); break;
    case 2u: big_charged_shot_fly(g); break;
    default: break;
    }
    load_frame_tiles(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_INVULNERABLE, 4u);
    }
    fit_hitbox_to_frame(g);
}

ROUTINE(big_charged_shot_pierce) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    big_charged_shot_run(g);
}

ROUTINE(big_charged_shot_hit_begin) {
    move_to_hit_point(g);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    draw_on_screen(g);
    start_anim(g, 0x02u);
    load_frame_tiles(g);
}

ROUTINE(big_charged_shot_hit_fade) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    draw_on_screen(g);
    load_frame_tiles(g);
    step_anim(g);
}

ROUTINE(big_charged_shot_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(big_charged_shot_hit) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: big_charged_shot_hit_begin(g); break;
    case 2u: big_charged_shot_hit_fade(g); break;
    case 4u: big_charged_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(big_charged_shot_deflect_begin) {
    move_to_hit_point(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    start_anim(g, 0x03u);
}

ROUTINE(big_charged_shot_deflect_end) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    } else {
        step_anim(g);
    }
}

ROUTINE(big_charged_shot_deflected) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: big_charged_shot_deflect_begin(g); break;
    case 2u: big_charged_shot_deflect_end(g); break;
    default: break;
    }
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(update_big_charged_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: big_charged_shot_start(g); break;
    case 2u: big_charged_shot_run(g); break;
    case 4u: big_charged_shot_deflected(g); break;
    case 6u: big_charged_shot_pierce(g); break;
    case 8u: big_charged_shot_hit(g); break;
    default: break;
    }
}
