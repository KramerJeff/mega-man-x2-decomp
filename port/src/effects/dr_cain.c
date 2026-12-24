#include "common.h"

#define ALL_SCENES_SEEN 0x20u

ROUTINE(scene_actor_remove) {
    remove_object(g);
}

ROUTINE(dr_cain_choose_text) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    player_enter_door(g);
    check_all_hunters_beaten(g);
    uint8_t text = 0x13u;
    bool greeted = false;
    if (g->n) {
        if (!(ram8(g, WRAM_STORY_SCENES) & ALL_SCENES_SEEN)) {
            set_ram8(g, WRAM_STORY_SCENES, ALL_SCENES_SEEN);
            text = 0x18u;
            greeted = true;
        }
    }
    if (!greeted) {
        count_weapons_long(g);
        if (ram8(g, 0x0000u) == 0xFFu) {
            text = 0x17u;
            g->x = text;
            check_all_hunters_beaten(g);
            if (g->n) {
                text = 0x37u;
            }
        }
    }
    g->x = text;
    set_a8(g, text);
    start_scene_text(g);
}

ROUTINE(dr_cain_wait_text) {
    if (!(ram8(g, WRAM_MESSAGE_STATE) & 0x80u)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        force_teleport_out(g);
        return;
    }
    if (ram8(g, WRAM_MESSAGE_CUE) == 2u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        start_anim(g, 1u);
    }
}

ROUTINE(dr_cain_nothing) {
    (void)g;
}

ROUTINE(dr_cain_idle_text) {
    if (ram8(g, WRAM_MESSAGE_CUE) != 2u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        start_anim(g, 0u);
    }
    dr_cain_nothing(g);
}

ROUTINE(dr_cain_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_ATTR, 0x39u);
    set_obj8(g, OBJ_SPRITE_SET, 0x9Fu);
    start_anim(g, 0u);
    draw_on_screen(g);
}

ROUTINE(dr_cain_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: dr_cain_choose_text(g); break;
    case 2u: dr_cain_wait_text(g); break;
    case 4u: dr_cain_idle_text(g); break;
    case 6u: dr_cain_nothing(g); break;
    default: break;
    }
    if (ram8(g, WRAM_MESSAGE_PAUSED) == 0u) {
        step_anim(g);
    }
    draw_on_screen(g);
}

ROUTINE(update_dr_cain) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: dr_cain_start(g); break;
    case 2u: dr_cain_run(g); break;
    case 4u: scene_actor_remove(g); break;
    default: break;
    }
}
