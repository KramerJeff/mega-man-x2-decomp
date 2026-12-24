#include "common.h"

#define PORTRAIT_HIDDEN OBJ_X_ACCEL
#define PORTRAIT_TIME OBJ_GROUP
#define PORTRAIT_OWNER OBJ_SPAWN_FLAG

static void brightness(Game *g, int amount) {
    add_ram8(g, WRAM_FIXED_RED, amount);
    add_ram8(g, WRAM_FIXED_GREEN, amount);
    add_ram8(g, WRAM_FIXED_BLUE, amount);
}

ROUTINE(opening_portrait_x_start) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, PORTRAIT_HIDDEN, 2u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

ROUTINE(opening_portrait_x_wait_white) {
    if ((ram8(g, WRAM_FIXED_RED) & 0x1Fu) == 0x1Fu) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, PORTRAIT_HIDDEN, 0u);
        set_obj8(g, PORTRAIT_TIME, 0xF0u);
        play_sound_centred(g, 2u);
        set_obj16(g, OBJ_Y_SPEED, 0x0040u);
    }
}

ROUTINE(opening_portrait_x_fade_in) {
    brightness(g, -1);
    if (!(ram8(g, WRAM_FIXED_BLUE) & 0x1Fu)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(opening_portrait_x_rise) {
    if (obj8(g, PORTRAIT_TIME) == 0x40u) {
        opening_portrait_spawn_glint(g);
    }
    add_obj8(g, PORTRAIT_TIME, -1);
    if (obj8(g, PORTRAIT_TIME) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        play_sound_centred(g, 6u);
        set_ram8(g, WRAM_COLOUR_SELECT, 0u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
    }
    if (!(ram8(g, WRAM_FRAME_COUNTER) & 3u)) {
        opening_portrait_spawn_streak(g);
    }
}

ROUTINE(opening_portrait_x_done) {
    (void)g;
}

ROUTINE(opening_portrait_x_fade_out) {
    brightness(g, 1);
    if ((ram8(g, WRAM_FIXED_BLUE) & 0x1Fu) >= 0x1Fu) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_ram8(g, WRAM_STAGE_END, 0x80u);
    }
}

ROUTINE(opening_portrait_x) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: opening_portrait_x_start(g); break;
    case 0x2u: opening_portrait_x_wait_white(g); break;
    case 0x4u: opening_portrait_x_fade_in(g); break;
    case 0x6u: opening_portrait_x_rise(g); break;
    case 0x8u: opening_portrait_x_fade_out(g); break;
    default: break;
    }
    move_object_y(g);
}

ROUTINE(opening_portrait_glint) {
    uint16_t owner = obj16(g, PORTRAIT_OWNER);
    set_obj16(g, OBJ_X, slot16(g, owner, 5u));
    set_obj16(g, OBJ_Y, slot16(g, owner, 8u));
    g->y &= 0xFFu;
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
            add_obj8(g, OBJ_SUB_STATE, 1);
            play_sound_centred(g, 0x1Du);
            start_anim(g, 7u);
        }
    } else if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(opening_portrait_streak) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_LAYER, random8(g) & 2u);
        set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0xE0u));
        random(g);
        set_obj16(g, OBJ_X, (uint16_t)((g->a & 0xFFu) + ram16(g, WRAM_CAMERA_X)));
        g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
        set_obj16(g, OBJ_Y_SPEED, table16(g, OPENING_PORTRAIT_START_Y_SPEED, g->x));
        return;
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    move_object_y(g);
}

ROUTINE(opening_portrait_run) {
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    switch (g->x) {
    case 0u: opening_portrait_x(g); break;
    case 2u: opening_portrait_glint(g); break;
    case 4u:
    case 6u: opening_portrait_streak(g); break;
    default: break;
    }
    step_anim(g);
    if (obj8(g, PORTRAIT_HIDDEN) == 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(opening_portrait_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x9Du);
    set_obj8(g, PORTRAIT_HIDDEN, 0u);
    g->x = obj8(g, OBJ_PARAM);
    set_obj8(g, OBJ_ATTR, table8(g, OPENING_PORTRAIT_START_ATTR, g->x));
    start_anim(g, table8(g, OPENING_PORTRAIT_START_Y_SPEED, g->x));
}

ROUTINE(update_opening_portrait) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: opening_portrait_start(g); break;
    case 2u: opening_portrait_run(g); break;
    case 4u: scene_actor_remove(g); break;
    default: break;
    }
}
