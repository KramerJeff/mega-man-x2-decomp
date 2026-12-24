#include "helpers.h"

#define WALKER_TIMER 0x33u
#define WALKER_ATTR 0x34u

static void anim(Game *g, uint8_t number) {
    set_a8(g, number);
    set_anim(g);
}

static bool timer_ran_out(Game *g) {
    add_obj8(g, WALKER_TIMER, -1);
    return obj8(g, WALKER_TIMER) == 0u;
}

ROUTINE(update_wall_walker) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: wall_walker_start(g); break;
    case 2u: wall_walker_run(g); break;
    case 4u: wall_walker_remove(g); break;
    default: break;
    }
}

ROUTINE(wall_walker_start) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        init_object(g);
        anim(g, 1u);
        set_obj8(g, OBJ_STATE, 0u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_LAYER, 2u);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | (obj8(g, OBJ_PARAM) & 0x40u));
        set_obj8(g, WALKER_ATTR,
                 (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | obj8(g, OBJ_ATTR)));
        set_obj16(g, OBJ_X_SPEED, (obj16(g, OBJ_GROUP) & 0x4000u) ? 0xFF00u : 0x0100u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)WALL_WALKER_START_HITBOX);
        set_obj8(g, OBJ_HEALTH, 4u);
        set_obj8(g, OBJ_DAMAGE, 2u);
        if (obj8(g, OBJ_PARAM) & 0x80u) {
            set_obj8(g, OBJ_STATE, 2u);
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            anim(g, 2u);
            return;
        }
    }
    move_object_x(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        wall_walker_check_stays_still(g);
    }
}

ROUTINE(wall_walker_run) {
    if (!(obj8(g, OBJ_PARAM) & 0x80u)) {
        check_far_off_screen(g);
        if (g->c) {
            remove_and_respawn(g);
            return;
        }
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: wall_walker_turn(g); break;
    case 0x02u: wall_walker_walk(g); break;
    case 0x04u: wall_walker_stop(g); break;
    case 0x06u: wall_walker_shoot(g); break;
    case 0x08u: wall_walker_rest(g); break;
    case 0x0Au: wall_walker_on_platform(g); break;
    default: break;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, WALKER_ATTR));
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            spawn_explosion(g);
            set_a8(g, 2u);
            drop_random_item(g);
            if (obj8(g, OBJ_PARAM) & 0x80u) {
                remove_object(g);
            } else {
                remove_and_respawn(g);
            }
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    collide_terrain(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

ROUTINE(wall_walker_turn) {
    set_obj16(g, OBJ_Y_SPEED,
              ram16(g, WRAM_PLAYER_Y) < obj16(g, OBJ_Y) ? 0x0100u : 0xFF00u);
    g->x = 0u;
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, WALKER_TIMER, 0x18u);
    anim(g, 1u);
}

ROUTINE(wall_walker_walk) {
    wall_walker_probe_ahead(g);
    probe_terrain_long(g);
    if ((uint8_t)g->a >= 0x33u && !timer_ran_out(g)) {
        step_anim(g);
        move_object_y(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, WALKER_TIMER, 0x0Au);
}

ROUTINE(wall_walker_stop) {
    if (timer_ran_out(g)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        anim(g, 3u);
    }
}

static void fire_on_cue(Game *g) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) {
        wall_walker_fire_three(g);
    }
}

ROUTINE(wall_walker_shoot) {
    fire_on_cue(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, WALKER_TIMER, 0x3Cu);
    }
    step_anim(g);
}

ROUTINE(wall_walker_rest) {
    if (timer_ran_out(g)) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        wall_walker_check_stays_still(g);
    }
}

ROUTINE(wall_walker_on_platform) {
    uint16_t platform = obj16(g, OBJ_SPAWN_FLAG);
    g->x = platform;
    if (ram16(g, platform) == 0u || ram8(g, (uint16_t)(platform + 0x0Au)) != 0x2Cu) {
        g->x &= 0xFFu;
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj16(g, OBJ_Y, ram16(g, (uint16_t)(platform + 8u)));
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: wall_walker_on_platform_wait(g); break;
    case 2u: wall_walker_on_platform_shoot(g); break;
    default: break;
    }
}

ROUTINE(wall_walker_on_platform_wait) {
    if (timer_ran_out(g)) {
        set_obj8(g, OBJ_STEP, 2u);
        anim(g, 8u);
    }
}

ROUTINE(wall_walker_on_platform_shoot) {
    fire_on_cue(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, WALKER_TIMER, 0x78u);
    }
    step_anim(g);
}

ROUTINE(wall_walker_remove) {
    remove_object(g);
}

ROUTINE(wall_walker_fire_three) {
    for (int i = 2; i >= 0; i--) {
        uint16_t shot;
        g->y = (uint16_t)i;
        find_enemy_shot_slot(g);
        if (!g->z) {
            break;
        }
        shot = g->x;
        add_ram8(g, shot + OBJ_ACTIVE, 1);
        set_ram8(g, shot + OBJ_TYPE, 0x11u);
        set_ram8(g, shot + OBJ_PARAM, (uint8_t)i);
        set_ram8(g, shot + OBJ_ATTR, obj8(g, WALKER_ATTR));
        set_ram8(g, shot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        copy_position(g);
        g->y = (uint16_t)(i - 1);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(wall_walker_probe_ahead) {
    set_obj8(g, OBJ_PROBE_X, (obj8(g, OBJ_PARAM) & 0x40u) ? 0xF0u : 0x10u);
    set_obj8(g, OBJ_PROBE_Y, (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) ? 0x14u : 0xECu);
}

ROUTINE(wall_walker_check_stays_still) {
    if (obj8(g, OBJ_PARAM) & 1u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, WALKER_TIMER, 0x3Cu);
    }
}
