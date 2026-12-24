#include "common.h"

#define MISSILE_HEADING 0x39u
#define MISSILE_ANGLE 0x3Au
#define MISSILE_TIMER 0x3Du
#define MISSILE_OWNER 0x37u
#define OWNER_MISSILES 0x37u

static void end_flight(Game *g, uint8_t how) {
    set_obj8(g, OBJ_SUB_STATE, how);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(update_homing_missile) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: homing_missile_start(g); break;
    case 2u: homing_missile_fly(g); break;
    case 4u: homing_missile_end(g); break;
    default: break;
    }
}

ROUTINE(homing_missile_start) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)HOMING_MISSILE_START_HITBOX);
    set_obj8(g, MISSILE_ANGLE, 0x10u);
    set_obj8(g, MISSILE_HEADING, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0xFFu);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Bu);
    start_anim(g, 5u);
    set_obj8(g, MISSILE_TIMER, 0x80u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(homing_missile_fly) {
    uint16_t heading;
    if (far_off_screen(g)) {
        end_flight(g, 4u);
        return;
    }
    direction_to_player(g);
    heading = obj16(g, MISSILE_HEADING);
    if (((uint8_t)(g->a - obj8(g, MISSILE_ANGLE)) & 0x10u) == 0u) {
        heading = (uint16_t)(heading + 0x40u);
    } else {
        heading = (uint16_t)(heading - 0x40u);
    }
    set_obj16(g, MISSILE_HEADING, heading);
    g->x = (uint8_t)((high_byte(heading) & 0x1Fu) * 4u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DEATH_ORB_SHORT_LIFE_X_SPEED + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DEATH_ORB_SHORT_LIFE_Y_SPEED + g->x));
    move_object(g);
    probe_terrain_long(g);
    if ((uint8_t)g->a == 0u) {
        hurt_player_on_touch(g);
        if (g->z) {
            add_obj8(g, MISSILE_TIMER, -1);
            if (obj8(g, MISSILE_TIMER) != 0u) {
                draw_on_screen(g);
                return;
            }
        }
    }
    end_flight(g, 0u);
}

ROUTINE(homing_missile_end) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: homing_missile_explode(g); break;
    case 2u: homing_missile_wait(g); break;
    case 4u: homing_missile_remove(g); break;
    default: break;
    }
}

ROUTINE(homing_missile_explode) {
    set_obj8(g, MISSILE_TIMER, 0x14u);
    spawn_explosion(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(homing_missile_wait) {
    add_obj8(g, MISSILE_TIMER, -1);
    if (obj8(g, MISSILE_TIMER) == 0u) {
        homing_missile_remove(g);
    }
}

ROUTINE(homing_missile_remove) {
    g->x = obj16(g, MISSILE_OWNER);
    set_ram8(g, (uint32_t)g->x + OWNER_MISSILES, (uint8_t)(peek8(g, (uint32_t)g->x + OWNER_MISSILES) - 1u));
    remove_enemy(g);
}
