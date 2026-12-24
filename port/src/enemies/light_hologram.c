#include "helpers.h"

#define HOLOGRAM_BLINK 0x34u
#define HOLOGRAM_HIDDEN 0x35u
#define HOLOGRAM_WAS_PAUSED 0x36u
#define SAVED_CAMERA 0x1F000u

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj8(g, OBJ_STEP, 0u);
}

static bool first_step(Game *g) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        return false;
    }
    add_obj8(g, OBJ_STEP, 1);
    return true;
}

static void sound_long(Game *g, uint8_t command) {
    set_a8(g, command);
    sound_queue_long(g);
}

static void move_mouth(Game *g, uint8_t silent, uint8_t talking) {
    if (ram8(g, WRAM_MESSAGE_PAUSED) != obj8(g, HOLOGRAM_WAS_PAUSED)) {
        start_anim(g, obj8(g, HOLOGRAM_WAS_PAUSED) == 0u ? silent : talking);
    }
    step_anim(g);
}

static void note_pause(Game *g) {
    set_obj8(g, HOLOGRAM_WAS_PAUSED, ram8(g, WRAM_MESSAGE_PAUSED));
}

ROUTINE(update_light_hologram) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: light_hologram_start(g); break;
    case 2u: light_hologram_run(g); break;
    case 4u: light_hologram_remove(g); break;
    default: break;
    }
}

ROUTINE(light_hologram_start) {
    uint8_t stage;
    init_object(g);
    set_obj8(g, OBJ_GROUP, 0x89u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        return;
    }
    set_obj8(g, HOLOGRAM_BLINK, 3u);
    set_obj8(g, HOLOGRAM_HIDDEN, 0u);
    stage = ram8(g, WRAM_STAGE);
    if (stage == 0x0Bu || stage == 6u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) ^ 0x40u));
    }
    set_ram8(g, WRAM_PLAYER_FACING, (uint8_t)((obj8(g, OBJ_ATTR) & 0x40u) ^ 0x40u));
    g->y = 2u;
    sound_long(g, 0xF6u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)LIGHT_HOLOGRAM_START_TILE_SET);
}

ROUTINE(light_hologram_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: light_hologram_appear(g); break;
    case 2u: light_hologram_talk(g); break;
    case 4u: light_hologram_vanish(g); break;
    case 6u: light_portrait(g); break;
    default: break;
    }
    if (obj8(g, OBJ_PARAM) != 0u) {
        draw_on_screen(g);
        return;
    }
    if (obj8(g, HOLOGRAM_HIDDEN) == 0u) {
        draw_on_screen(g);
    }
    add_obj8(g, HOLOGRAM_BLINK, -1);
    if (obj8(g, HOLOGRAM_BLINK) == 0u) {
        set_obj8(g, HOLOGRAM_HIDDEN, (uint8_t)(obj8(g, HOLOGRAM_HIDDEN) ^ 0x01u));
        g->x = obj8(g, HOLOGRAM_HIDDEN);
        set_obj8(g, HOLOGRAM_BLINK, rom8(g, LIGHT_HOLOGRAM_RUN_DATA + g->x));
    }
    load_frame_tiles(g);
}

ROUTINE(light_hologram_appear) {
    if (first_step(g)) {
        start_anim(g, 0u);
        return;
    }
    step_anim(g);
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        return;
    }
    set_phase(g, 2u);
    start_anim(g, 1u);
    set_ram8(g, 0x0000u, 0x80u);
    set_ram8(g, 0x0002u, 0x50u);
    set_ram8(g, 0x0004u, 0x58u);
    set_ram8(g, 0x0006u, 0x30u);
    g->x = ram8(g, WRAM_STAGE);
    set_ram8(g, 0x0008u, rom8(g, LIGHT_HOLOGRAM_APPEAR_DATA + g->x));
    open_message_window_at(g);
}

ROUTINE(light_hologram_talk) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        if (ram8(g, WRAM_MESSAGE_CUE) == 0u) {
            return;
        }
        play_sound_centred(g, 0x5Bu);
        add_obj8(g, OBJ_STEP, 1);
        start_anim(g, 2u);
        note_pause(g);
        light_hologram_spawn_portrait(g);
        return;
    }
    if (!(ram8(g, WRAM_MESSAGE_STATE) & 0x80u)) {
        set_phase(g, 4u);
        return;
    }
    if (ram8(g, WRAM_MESSAGE_RUNNING) != 0u) {
        move_mouth(g, 1u, 2u);
    }
    note_pause(g);
}

ROUTINE(light_hologram_vanish) {
    if (first_step(g)) {
        g->y = 0x10u;
        sound_long(g, 0xF5u);
        start_anim(g, 5u);
        return;
    }
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        sound_long(g, 0xF1u);
    }
    if (!(obj8(g, OBJ_FRAME_FLAGS) & 0x80u)) {
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    player_leave_door(g);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ram16(g, SAVED_CAMERA));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, SAVED_CAMERA + 2u));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, SAVED_CAMERA + 4u));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, SAVED_CAMERA + 6u));
}

ROUTINE(light_portrait) {
    if (first_step(g)) {
        note_pause(g);
        start_anim(g, 4u);
        return;
    }
    if (ram8(g, WRAM_MESSAGE_CUE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    move_mouth(g, 3u, 4u);
    note_pause(g);
}

ROUTINE(light_hologram_remove) {
    remove_object(g);
}

ROUTINE(light_hologram_spawn_portrait) {
    uint16_t portrait;
    find_enemy_slot(g);
    if (g->z) {
        portrait = g->x;
        add_ram8(g, portrait + OBJ_ACTIVE, 1);
        set_ram8(g, portrait + OBJ_TYPE, 0x5Cu);
        set_ram8(g, portrait + OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & 0x3Fu));
        set_ram8(g, portrait + OBJ_PARAM, 1u);
        set_ram16(g, portrait + OBJ_X, (uint16_t)(0x00C0u + ram16(g, WRAM_CAMERA_X)));
        set_ram16(g, portrait + OBJ_Y, (uint16_t)(0x0038u + ram16(g, WRAM_CAMERA_Y)));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
