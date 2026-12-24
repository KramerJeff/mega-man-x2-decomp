#include "common.h"

#define SEEKER_OWNER 0x37u
#define SEEKER_HEADING 0x39u
#define SEEKER_ANGLE 0x3Au
#define SEEKER_FUSE 0x3Du
#define SEEKER_LAST_ANGLE 0x3Eu
#define SEEKER_ATTR 0x3Fu
#define OWNER_MISSILES 0x3Eu

static void vanish(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
}

static void blow_up(Game *g) {
    spawn_explosion(g);
    vanish(g);
}

static uint8_t angle_anim(const Game *g) {
    return (uint8_t)(((obj8(g, SEEKER_ANGLE) >> 1) & 0x0Fu) + 0x0Bu);
}

static void steer(Game *g) {
    uint16_t heading;
    set_obj8(g, SEEKER_LAST_ANGLE, obj8(g, SEEKER_ANGLE));
    direction_to_player(g);
    heading = obj16(g, SEEKER_HEADING);
    if (((uint8_t)(g->a - obj8(g, SEEKER_ANGLE)) & 0x10u) == 0u) {
        heading = (uint16_t)(heading + 0xC0u);
    } else {
        heading = (uint16_t)(heading - 0xC0u);
    }
    set_obj16(g, SEEKER_HEADING, heading);
    if (obj8(g, SEEKER_ANGLE) != obj8(g, SEEKER_LAST_ANGLE)) {
        start_anim(g, angle_anim(g));
    }
}

ROUTINE(update_seeker_missile) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: seeker_missile_start(g); break;
    case 2u: seeker_missile_run(g); break;
    case 4u: seeker_missile_remove(g); break;
    default: break;
    }
}

ROUTINE(seeker_missile_start) {
    uint8_t angle;
    uint8_t attr;
    set_obj16(g, OBJ_HITBOX, (uint16_t)SEEKER_MISSILE_START_HITBOX);
    angle = (obj8(g, OBJ_PARAM) & 0x80u) != 0u ? 0x08u : 0x18u;
    set_obj8(g, SEEKER_ANGLE, angle);
    set_obj8(g, SEEKER_LAST_ANGLE, angle);
    set_obj8(g, SEEKER_HEADING, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 21u));
    attr = (uint8_t)(ram8(g, WRAM_SPRITE_SET_ATTR + 21u) | 0x30u);
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, SEEKER_ATTR, attr);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x15u);
    start_anim(g, angle_anim(g));
    set_obj8(g, SEEKER_FUSE, 0xC8u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(seeker_missile_run) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, SEEKER_ATTR)));
    if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) == 0u) {
        steer(g);
    }
    g->x = (uint8_t)((obj8(g, SEEKER_ANGLE) & 0x1Fu) * 4u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, SEEKER_MISSILE_RUN_X_SPEED + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, SEEKER_MISSILE_RUN_Y_SPEED + g->x));
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    if ((uint8_t)g->a >= 0x33u) {
        blow_up(g);
        return;
    }
    move_object(g);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            blow_up(g);
            return;
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    hurt_player_on_touch(g);
    if (!g->z) {
        blow_up(g);
        return;
    }
    if (far_off_screen(g)) {
        vanish(g);
        return;
    }
    draw_on_screen(g);
    add_obj8(g, SEEKER_FUSE, -1);
    if (obj8(g, SEEKER_FUSE) == 0u) {
        blow_up(g);
        return;
    }
    set_obj8(g, OBJ_WEAKNESS, 0u);
}

ROUTINE(seeker_missile_remove) {
    g->x = obj16(g, SEEKER_OWNER);
    set_ram8(g, (uint32_t)g->x + OWNER_MISSILES, (uint8_t)(peek8(g, (uint32_t)g->x + OWNER_MISSILES) - 1u));
    remove_enemy(g);
}
