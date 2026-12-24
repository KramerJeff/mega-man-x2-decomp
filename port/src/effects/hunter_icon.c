#include "common.h"

#define ICON_TARGET OBJ_X_SPEED
#define ICON_BLINK OBJ_X_ACCEL
#define ICON_DONE (WRAM_SCENE_VARS + 1u)
#define ICON_CHOSEN (WRAM_SCENE_VARS + 4u)
#define ICON_PALETTE_TARGET 0x0150u

static uint8_t hunter_number(const Game *g) {
    return obj8(g, OBJ_PARAM) & 0x7Fu;
}

static bool ended(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

ROUTINE(load_hunter_icon_palette) {
    g->x = (uint16_t)(hunter_number(g) << 4);
    load_palette_set_at(g);
    narrow_index(g);
}

static void load_palette(Game *g, uint16_t source) {
    g->y = source;
    load_hunter_icon_palette(g);
}

static void show_face(Game *g) {
    g->x = hunter_number(g);
    start_anim(g, table8(g, HUNTER_ICON_SHOW_FACE_DATA, hunter_number(g)));
}

static uint8_t place_index(uint8_t state) {
    return (uint8_t)((uint8_t)(state - 1u) * 4u);
}

ROUTINE(hunter_icon_arrive_begin) {
    load_palette(g, ICON_PALETTE_TARGET);
    start_anim(g, 4u);
    g->x = obj8(g, OBJ_PARAM);
    uint8_t state = ram8(g, WRAM_HUNTER_STATE + g->x) & 0x8Fu;
    if (state == 0u || (state & 0x80u)) {
        set_ram8(g, ICON_DONE + g->x, 0xFFu);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    g->x = place_index(state);
    set_obj16(g, OBJ_X, table16(g, HUNTER_ICON_ARRIVE_BEGIN_X, g->x));
    set_obj16(g, OBJ_Y, 0u);
    set_obj16(g, ICON_TARGET, table16(g, HUNTER_ICON_ARRIVE_BEGIN_X_SPEED, g->x));
    set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
    play_sound_here(g, 0x10u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(hunter_icon_drop_in) {
    move_object_y(g);
    if (obj16(g, OBJ_Y) >= obj16(g, ICON_TARGET)) {
        start_anim(g, 5u);
        set_obj8(g, OBJ_STEP, 4u);
    }
    draw_on_screen(g);
}

ROUTINE(hunter_icon_land) {
    if (ended(g)) {
        g->x = hunter_number(g);
        start_anim(g, table8(g, HUNTER_ICON_LAND_DATA, hunter_number(g)));
        set_obj8(g, OBJ_STEP, 6u);
    }
    draw_on_screen(g);
}

ROUTINE(hunter_icon_show_face) {
    narrow_index(g);
    if (ended(g)) {
        load_palette(g, table16(g, HUNTER_ICON_SHOW_FACE_DATA_2, (uint16_t)(hunter_number(g) * 2u)));
        set_ram8(g, ICON_DONE + hunter_number(g), 1u);
        show_face(g);
        set_obj8(g, OBJ_STEP, 8u);
    }
    draw_on_screen(g);
}

ROUTINE(hunter_icon_wait_choice) {
    if (ram8(g, ICON_CHOSEN) != 0u) {
        set_obj8(g, OBJ_ATTR, 0x2Eu);
        g->x = 0x0070u;
        g->y = ICON_PALETTE_TARGET;
        load_palette_set_at(g);
        narrow_index(g);
        start_anim(g, 0u);
        set_obj8(g, ICON_BLINK, 0u);
        set_obj8(g, OBJ_STEP, 0x0Au);
    }
    draw_on_screen(g);
}

ROUTINE(hunter_icon_blink) {
    uint8_t time = obj8(g, ICON_BLINK);
    if (time < 0x1Eu) {
        time++;
        set_obj8(g, ICON_BLINK, time);
        if (!(time & 1u)) {
            return;
        }
    }
    draw_on_screen(g);
}

ROUTINE(hunter_icon_arrive) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: hunter_icon_arrive_begin(g); break;
    case 0x2u: hunter_icon_drop_in(g); break;
    case 0x4u: hunter_icon_land(g); break;
    case 0x6u: hunter_icon_show_face(g); break;
    case 0x8u: hunter_icon_wait_choice(g); break;
    case 0xAu: hunter_icon_blink(g); break;
    default: break;
    }
}

ROUTINE(hunter_icon_depart_begin) {
    set_obj16(g, OBJ_X, 0x01FFu);
    set_obj16(g, OBJ_Y, 0x01FFu);
    load_palette(g, table16(g, HUNTER_ICON_SHOW_FACE_DATA_2, (uint16_t)(hunter_number(g) * 2u)));
    show_face(g);
    g->x = hunter_number(g);
    uint8_t state = ram8(g, WRAM_HUNTER_STATE + g->x);
    if (state != 0u && (!(state & 0x80u) || (state & 0x40u))) {
        g->x = place_index(state & 0x0Fu);
        set_obj16(g, OBJ_X, table16(g, HUNTER_ICON_ARRIVE_BEGIN_X, g->x));
        set_obj16(g, OBJ_Y, table16(g, HUNTER_ICON_ARRIVE_BEGIN_X_SPEED, g->x));
        set_obj16(g, OBJ_Y_SPEED, 0x0400u);
        play_sound_here(g, 0x11u);
    }
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(hunter_icon_depart_wait) {
    g->x = hunter_number(g);
    if (ram8(g, ICON_DONE + g->x) == 0u) {
        return;
    }
    uint8_t state = ram8(g, WRAM_HUNTER_STATE + g->x);
    if ((state == 0u || (state & 0x80u)) && !(state & 0x40u)) {
        set_ram8(g, ICON_DONE + g->x, 0u);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(hunter_icon_change_back) {
    if (!ended(g)) {
        return;
    }
    load_palette(g, ICON_PALETTE_TARGET);
    start_anim(g, 9u);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(hunter_icon_beam_form) {
    if (!ended(g)) {
        return;
    }
    start_anim(g, 4u);
    set_obj16(g, OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) - 8u));
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    set_obj8(g, OBJ_STEP, 8u);
}

ROUTINE(hunter_icon_beam_up) {
    move_object_y(g);
    if (!((uint16_t)(obj16(g, OBJ_Y) + 0x20u) & 0x8000u)) {
        return;
    }
    g->x = hunter_number(g);
    set_ram8(g, ICON_DONE + g->x, 0u);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(hunter_icon_depart) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: hunter_icon_depart_begin(g); break;
    case 2u: hunter_icon_depart_wait(g); break;
    case 4u: hunter_icon_change_back(g); break;
    case 6u: hunter_icon_beam_form(g); break;
    case 8u: hunter_icon_beam_up(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(hunter_icon_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: hunter_icon_arrive(g); break;
    case 2u: hunter_icon_depart(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(hunter_icon_start) {
    set_obj8(g, OBJ_TILE_BASE, 0x30u);
    set_obj8(g, OBJ_ATTR, (uint8_t)(hunter_number(g) * 2u + 0x20u));
    set_obj8(g, OBJ_SPRITE_SET, 0x91u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, (obj8(g, OBJ_PARAM) & 0x80u) ? 2u : 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(hunter_icon_remove) {
    remove_object(g);
}

ROUTINE(update_hunter_icon) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: hunter_icon_start(g); break;
    case 2u: hunter_icon_run(g); break;
    case 4u: hunter_icon_remove(g); break;
    default: break;
    }
}
