#include "common.h"

#define EYES_SIGNAL (WRAM_SCENE_VARS + 9u)

ROUTINE(cf0_eyes_wait) {
    uint16_t owner = obj16(g, OBJ_SPAWN_FLAG);
    g->x = owner & 0xFFu;
    g->y &= 0xFFu;
    set_obj16(g, OBJ_X, slot16(g, owner, 5u));
    set_obj16(g, OBJ_Y, slot16(g, owner, 8u));
    if (ram8(g, EYES_SIGNAL) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(cf0_eyes_light_up) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) && ram8(g, 0x1F39u) != 0u) {
        play_sound_here(g, 0x74u);
    }
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_ram8(g, EYES_SIGNAL, 2u);
        set_slot8(g, obj16(g, OBJ_SPAWN_FLAG), 0x12u, 4u);
        g->x &= 0xFFu;
        g->y &= 0xFFu;
    }
    step_anim(g);
}

ROUTINE(cf0_eyes_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Au);
    start_anim(g, 1u);
}

ROUTINE(cf0_eyes_run) {
    set_obj8(g, OBJ_ATTR, slot8(g, obj16(g, OBJ_SPAWN_FLAG), 0x11u));
    g->y &= 0xFFu;
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: cf0_eyes_wait(g); break;
    case 2u: cf0_eyes_light_up(g); break;
    default: break;
    }
    draw_near_screen(g);
}

ROUTINE(cf0_eyes_remove) {
    remove_object(g);
}

ROUTINE(update_cf0_eyes) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: cf0_eyes_start(g); break;
    case 2u: cf0_eyes_run(g); break;
    case 4u: cf0_eyes_remove(g); break;
    default: break;
    }
}
