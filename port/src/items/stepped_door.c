#include "common.h"

#define DOOR_LEVEL OBJ_HEALTH
#define DOOR_WAIT OBJ_DAMAGE
#define PLAYER_SLOT 0x09D8u

ROUTINE(update_stepped_door) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: stepped_door_start(g); break;
    case 2u: stepped_door_run(g); break;
    case 4u: stepped_door_remove(g); break;
    default: break;
    }
}

ROUTINE(stepped_door_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)STEPPED_DOOR_START_HITBOX);
    stepped_door_run(g);
}

ROUTINE(stepped_door_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: stepped_door_wait_front(g); break;
    case 2u: stepped_door_open(g); break;
    case 4u: stepped_door_wait_back(g); break;
    case 6u: stepped_door_close(g); break;
    default: break;
    }
}

static bool is_player_at_door(Game *g) {
    g->x = PLAYER_SLOT;
    check_overlap(g);
    return g->c;
}

ROUTINE(stepped_door_wait_front) {
    if (is_player_at_door(g)) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)STEPPED_DOOR_WAIT_FRONT_HITBOX);
    }
}

static void change_step(Game *g, uint16_t blocks) {
    set_obj8(g, DOOR_WAIT, 8u);
    play_sound_here(g, 0x0Cu);
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X));
    uint8_t level = obj8(g, DOOR_LEVEL);
    uint16_t offset = (uint16_t)(int16_t)(int8_t)rom8(g, STEPPED_DOOR_OPEN_DATA + level);
    set_ram16(g, 0x002Eu, (uint16_t)(offset + obj16(g, OBJ_Y)));
    g->a = blocks;
    change_blocks_at(g);
}

ROUTINE(stepped_door_open) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, DOOR_LEVEL, 3u);
        set_obj8(g, DOOR_WAIT, 1u);
        return;
    }
    add_obj8(g, DOOR_WAIT, -1);
    if (obj8(g, DOOR_WAIT) != 0u) {
        return;
    }
    add_obj8(g, DOOR_LEVEL, -1);
    if (obj8(g, DOOR_LEVEL) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    change_step(g, 0x0009u);
}

ROUTINE(stepped_door_wait_back) {
    if (is_player_at_door(g)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(stepped_door_close) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, DOOR_LEVEL, 0xFFu);
        set_obj8(g, DOOR_WAIT, 1u);
        return;
    }
    add_obj8(g, DOOR_WAIT, -1);
    if (obj8(g, DOOR_WAIT) != 0u) {
        return;
    }
    add_obj8(g, DOOR_LEVEL, 1);
    if (obj8(g, DOOR_LEVEL) == 2u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    change_step(g, 0x000Au);
}

ROUTINE(stepped_door_remove) {
    remove_object(g);
}
