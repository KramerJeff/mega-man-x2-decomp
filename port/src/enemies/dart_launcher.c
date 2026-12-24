#include "helpers.h"

#define LAUNCHER_ATTR 0x33u
#define LAUNCHER_TIMER 0x34u
#define DARTS_ALIVE (WRAM_SCENE_VARS + 14u)

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static void spawn_piece(Game *g, uint8_t number) {
    g->x = number;
    dart_launcher_spawn_piece(g);
}

ROUTINE(update_dart_launcher) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: dart_launcher_start(g); break;
    case 2u: dart_launcher_run(g); break;
    case 4u: dart_launcher_end(g); break;
    default: break;
    }
}

ROUTINE(dart_launcher_start) {
    init_object(g);
    set_obj8(g, LAUNCHER_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_HEALTH, 0x18u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)DART_LAUNCHER_START_HITBOX);
    set_obj8(g, OBJ_STATE, 2u);
    set_phase(g, 0u);
}

ROUTINE(dart_launcher_run) {
    check_far_off_screen(g);
    if (!g->c) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, LAUNCHER_ATTR)));
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: dart_launcher_wait(g); break;
        case 2u: dart_launcher_fire(g); break;
        default: break;
        }
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (g->z || !g->n) {
            if (!g->z) {
                set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
            }
            draw_on_screen(g);
            return;
        }
        spawn_explosion(g);
        spawn_piece(g, 0u);
        spawn_piece(g, 1u);
        set_a8(g, 1u);
        drop_random_item(g);
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(dart_launcher_wait) {
    if (obj8(g, OBJ_STEP) == 0u) {
        start_anim(g, 0u);
        set_obj8(g, LAUNCHER_TIMER, 0x1Eu);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    add_obj8(g, LAUNCHER_TIMER, -1);
    if (obj8(g, LAUNCHER_TIMER) != 0u) {
        return;
    }
    if (ram8(g, DARTS_ALIVE) >= 3u) {
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    play_sound_here(g, 0x30u);
    start_anim(g, 1u);
    set_phase(g, 2u);
}

ROUTINE(dart_launcher_fire) {
    uint16_t slot;
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        return;
    }
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_phase(g, 0u);
        return;
    }
    add_ram8(g, DARTS_ALIVE, 1);
    find_enemy_slot(g);
    if (g->z) {
        slot = g->x;
        add_ram8(g, slot + OBJ_ACTIVE, 1);
        set_ram8(g, slot + OBJ_TYPE, 0x58u);
        set_ram8(g, slot + OBJ_PARAM, 0u);
        set_ram16(g, slot + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, slot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) - 4u));
    }
    g->x &= 0xFFu;
}

ROUTINE(dart_launcher_end) {
    remove_and_respawn(g);
}

ROUTINE(dart_launcher_spawn_piece) {
    uint8_t number = (uint8_t)g->x;
    play_sound_here(g, rom8(g, DART_LAUNCHER_SPAWN_PIECE_DATA_2 + number));
    g->x = (uint8_t)(number << 1);
    set_ram16(g, 0x0000u, (uint16_t)(obj16(g, OBJ_X) + rom16(g, DART_LAUNCHER_SPAWN_PIECE_DATA + g->x)));
    set_ram16(g, 0x0002u, obj16(g, OBJ_Y));
    set_ram16(g, 0x0004u, 0x0508u);
    spawn_effect_at(g);
}
