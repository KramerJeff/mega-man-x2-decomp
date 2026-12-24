#include "helpers.h"

#define SHIELD_SOLDIER 0x37u
#define SOLDIER_HAS_SHIELD 0x36u
#define SOLDIER_SHIELD_UP 0x37u
#define SOLDIER_TYPE 0x49u
#define CAUGHT 0x80u

static void set_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static uint32_t soldier(Game *g, uint32_t field) {
    return ((uint32_t)g->db << 16) + obj16(g, SHIELD_SOLDIER) + field;
}

ROUTINE(update_soldier_shield) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: soldier_shield_start(g); break;
    case 2u: soldier_shield_run(g); break;
    case 4u: soldier_shield_remove(g); break;
    default: break;
    }
}

ROUTINE(soldier_shield_start) {
    set_obj8(g, OBJ_WEAKNESS, 0x0Cu);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SOLDIER_SHIELD_START_HITBOX);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    start_anim(g, 9u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(soldier_shield_run) {
    soldier_shield_check_owner(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if (mem8(g, soldier(g, SOLDIER_SHIELD_UP)) == 0u) {
        g->x = (uint8_t)obj16(g, SHIELD_SOLDIER);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: soldier_shield_held(g); break;
    case 2u: soldier_shield_knocked_off(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(soldier_shield_held) {
    place_soldier_shield(g);
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (g->n) {
        play_sound_here(g, 0x3Eu);
        set_ram8(g, (uint16_t)(obj16(g, SHIELD_SOLDIER) + SOLDIER_HAS_SHIELD), 0u);
        g->x = (uint8_t)obj16(g, SHIELD_SOLDIER);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(soldier_shield_knocked_off) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: soldier_shield_fly_start(g); break;
    case 2u: soldier_shield_fly_up(g); break;
    case 4u: soldier_shield_fall(g); break;
    case 6u: soldier_shield_caught(g); break;
    case 8u: soldier_shield_follow_catch(g); break;
    default: break;
    }
}

ROUTINE(soldier_shield_fly_start) {
    place_soldier_shield(g);
    add_obj16(g, OBJ_X, (obj8(g, OBJ_ATTR) & 0x40u) ? 0x000C : -12);
    set_obj16(g, OBJ_Y_SPEED, 0x0480u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SOLDIER_SHIELD_FLY_START_HITBOX);
    set_obj8(g, OBJ_Y_ACCEL, 0x18u);
    start_anim(g, 6u);
    set_step(g, 2u);
}

ROUTINE(soldier_shield_fly_up) {
    step_anim(g);
    move_fall(g);
    if (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) {
        set_step(g, 4u);
    }
}

ROUTINE(soldier_shield_fall) {
    step_anim(g);
    move_fall(g);
    g->x = obj16(g, SHIELD_SOLDIER);
    check_overlap(g);
    if (g->c) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)SOLDIER_SHIELD_START_HITBOX);
        set_ram8(g, (uint16_t)(obj16(g, SHIELD_SOLDIER) + SOLDIER_HAS_SHIELD), CAUGHT);
        g->x = (uint8_t)obj16(g, SHIELD_SOLDIER);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_step(g, 6u);
    }
}

ROUTINE(soldier_shield_caught) {
    start_anim(g, 9u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_step(g, 8u);
    soldier_shield_follow_catch(g);
}

ROUTINE(soldier_shield_follow_catch) {
    uint16_t pose;
    if (!(mem8(g, soldier(g, SOLDIER_HAS_SHIELD)) & CAUGHT)) {
        g->x = (uint8_t)obj16(g, SHIELD_SOLDIER);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        place_soldier_shield(g);
        return;
    }
    pose = (uint16_t)((mem16(g, soldier(g, OBJ_FRAME_FLAGS)) & 0x007Fu) * 2u);
    set_obj16(g, OBJ_X, mem16(g, soldier(g, OBJ_X)));
    set_obj16(g, OBJ_Y,
              (uint16_t)(mem16(g, soldier(g, OBJ_Y)) - rom16(g, SOLDIER_SHIELD_FOLLOW_CATCH_DATA + pose)));
    g->x = (uint8_t)obj16(g, SHIELD_SOLDIER);
    g->y = (uint8_t)pose;
}

ROUTINE(soldier_shield_remove) {
    remove_object(g);
}

ROUTINE_RETURNS(place_soldier_shield, OUT_A8) {
    uint8_t facing;
    set_obj16(g, OBJ_X, mem16(g, soldier(g, OBJ_X)));
    set_obj16(g, OBJ_Y, mem16(g, soldier(g, OBJ_Y)));
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x40u));
    facing = mem8(g, soldier(g, OBJ_ATTR)) & 0x40u;
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | facing));
    g->a = (uint16_t)((mem16(g, soldier(g, OBJ_Y)) & 0xFF00u) | facing);
    g->x = (uint8_t)obj16(g, SHIELD_SOLDIER);
}

ROUTINE_RETURNS(soldier_shield_check_owner, OUT_CARRY) {
    uint8_t state;
    if (mem8(g, soldier(g, OBJ_ACTIVE)) == 0u || mem8(g, soldier(g, OBJ_TYPE)) != SOLDIER_TYPE) {
        g->c = true;
    } else {
        state = mem8(g, soldier(g, OBJ_STATE));
        g->c = state == 4u || state == 6u;
    }
    g->x = (uint8_t)obj16(g, SHIELD_SOLDIER);
}
