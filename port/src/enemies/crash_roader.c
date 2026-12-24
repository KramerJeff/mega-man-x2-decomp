#include "helpers.h"

#define ROADER_ATTR 0x33u
#define ROADER_DEBRIS 0x35u
#define ROADER_OLD_Y_SPEED 0x37u
#define ROADER_DUST 0x37u
#define MIRRORED 0x40u

static void stop_vertical(Game *g) {
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
}

static void restore_attr(Game *g) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, ROADER_ATTR)));
}

static void set_destroyed(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, phase);
}

static void kick_up_dust(Game *g, uint8_t kind) {
    set_a8(g, (uint8_t)(kind + ((obj8(g, OBJ_ATTR) & MIRRORED) ? 1u : 0u)));
    crash_roader_spawn_dust(g);
}

ROUTINE(update_crash_roader) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: crash_roader_start(g); break;
    case 2u: crash_roader_run(g); break;
    case 4u: crash_roader_destroyed(g); break;
    case 6u: crash_roader_draw(g); break;
    default: break;
    }
}

ROUTINE(crash_roader_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_HEALTH, 7u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, ROADER_ATTR, obj8(g, OBJ_ATTR));
    start_anim(g, 1u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CRASH_ROADER_START_HITBOX);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0x10u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(crash_roader_run) {
    check_far_off_screen(g);
    if (g->c) {
        set_destroyed(g, 4u);
        return;
    }
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    if ((uint8_t)g->a >= 0x33u) {
        set_destroyed(g, 0u);
        return;
    }
    restore_attr(g);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: crash_roader_drive(g); break;
    case 2u: crash_roader_bounce_off(g); break;
    case 4u: crash_roader_land(g); break;
    case 6u: crash_roader_restart(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_destroyed(g, 0u);
            return;
        }
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
    }
    hurt_player_on_touch(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(crash_roader_drive) {
    if (obj8(g, OBJ_ATTR) & MIRRORED) {
        move_brake_y_speed_x(g);
        if (obj16(g, OBJ_X_SPEED) > 0x0280u) {
            set_obj16(g, OBJ_X_SPEED, 0x0280u);
        }
    } else {
        move_brake_both(g);
        if (obj16(g, OBJ_X_SPEED) <= 0xFD80u) {
            set_obj16(g, OBJ_X_SPEED, 0xFD80u);
        }
    }
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) {
        start_anim(g, 2u);
        kick_up_dust(g, 2u);
        set_obj16(g, OBJ_Y_SPEED, 0x0400u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) {
        stop_vertical(g);
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x03u) == 0u) {
        kick_up_dust(g, 0u);
    }
}

ROUTINE(crash_roader_bounce_off) {
    set_obj8(g, ROADER_OLD_Y_SPEED, obj8(g, OBJ_Y_SPEED + 1u));
    move_fall(g);
    if ((obj8(g, OBJ_Y_SPEED + 1u) ^ obj8(g, ROADER_OLD_Y_SPEED)) & 0x80u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) ^ MIRRORED));
    }
    collide_terrain(g);
    if (!(obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu)) {
        return;
    }
    stop_vertical(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
        start_anim(g, 3u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(crash_roader_land) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        start_anim(g, 4u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(crash_roader_restart) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        start_anim(g, 1u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(crash_roader_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: crash_roader_explode(g); break;
    case 2u: crash_roader_spawn_debris(g); break;
    case 4u: crash_roader_remove(g); break;
    default: break;
    }
}

ROUTINE(crash_roader_explode) {
    set_obj8(g, ROADER_DEBRIS, 3u);
    spawn_explosion(g);
    set_a8(g, 0u);
    drop_random_item(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

static void throw_debris(Game *g) {
    uint16_t piece;
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    piece = g->x;
    add_ram8(g, piece + OBJ_ACTIVE, 1);
    set_ram8(g, piece + OBJ_TYPE, 0x37u);
    set_ram8(g, piece + OBJ_PARAM, (uint8_t)(obj8(g, ROADER_DEBRIS) + 0xA8u));
    set_ram8(g, piece + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    set_ram8(g, piece + OBJ_STATE, 0u);
    set_ram16(g, piece + OBJ_SUB_STATE, 0u);
    set_ram16(g, piece + OBJ_SPAWN_FLAG, 0u);
    set_ram16(g, piece + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, piece + OBJ_Y, obj16(g, OBJ_Y));
}

ROUTINE(crash_roader_spawn_debris) {
    do {
        throw_debris(g);
        add_obj8(g, ROADER_DEBRIS, -1);
    } while (!(obj8(g, ROADER_DEBRIS) & 0x80u));
    g->x &= 0xFFu;
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(crash_roader_remove) {
    remove_and_respawn(g);
}

ROUTINE(crash_roader_draw) {
    restore_attr(g);
    draw_on_screen(g);
}

ROUTINE(crash_roader_spawn_dust) {
    uint16_t dust;
    uint16_t offsets;
    set_obj8(g, ROADER_DUST, (uint8_t)g->a);
    find_effect_slot(g);
    if (g->z) {
        dust = g->x;
        add_ram8(g, dust + OBJ_ACTIVE, 1);
        set_ram8(g, dust + OBJ_TYPE, 0x10u);
        set_ram8(g, dust + OBJ_PARAM, 0x2Bu);
        set_ram8(g, dust + OBJ_ATTR, 0x34u);
        set_ram8(g, dust + OBJ_STATE, 0u);
        set_ram16(g, dust + OBJ_SUB_STATE, 0u);
        offsets = (uint16_t)(obj8(g, ROADER_DUST) * 4u);
        set_ram16(g, dust + OBJ_X, (uint16_t)(rom16(g, CRASH_ROADER_SPAWN_DUST_DATA + offsets) + obj16(g, OBJ_X)));
        set_ram16(g, dust + OBJ_Y, (uint16_t)(rom16(g, CRASH_ROADER_SPAWN_DUST_DATA_2 + offsets) + obj16(g, OBJ_Y)));
        g->y = offsets;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
