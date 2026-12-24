#include "helpers.h"

#define TURRET_ATTR 0x33u
#define TURRET_SHOTS 0x34u
#define TURRET_FIRE_DELAY 0x35u
#define ALARM_RAISED (WRAM_SCENE_VARS + 4u)

ROUTINE(update_alarm_turret) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: alarm_turret_start(g); break;
    case 2u: alarm_turret_run(g); break;
    case 4u: alarm_turret_destroyed(g); break;
    case 6u: alarm_turret_leave(g); break;
    default: break;
    }
}

ROUTINE(alarm_turret_start) {
    init_object(g);
    set_obj8(g, TURRET_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_HEALTH, 0x12u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, TURRET_SHOTS, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)ALARM_TURRET_START_HITBOX);
    start_anim(g, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(alarm_turret_run) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 6u);
        return;
    }
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, TURRET_ATTR)));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: alarm_turret_closed(g); break;
    case 2u: alarm_turret_drop(g); break;
    case 4u: alarm_turret_fire(g); break;
    default: break;
    }
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (!g->z) {
            if (g->n) {
                spawn_explosion(g);
                set_a8(g, 4u);
                drop_random_item(g);
                set_obj8(g, OBJ_STATE, 4u);
                return;
            }
            set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
        }
    }
    draw_on_screen(g);
}

ROUTINE(alarm_turret_closed) {
    if (obj8(g, OBJ_STEP) == 0u) {
        step_anim(g);
        set_obj8(g, OBJ_CONTACT, 0x80u);
        push_player_out(g);
        alarm_turret_push_player(g);
        if (obj8(g, OBJ_CONTACT) & 0x7Fu) {
            carry_player(g);
        }
        if (ram8(g, ALARM_RAISED) != 0u) {
            add_obj8(g, OBJ_STEP, 1);
        }
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0200u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(alarm_turret_drop) {
    if (obj8(g, OBJ_STEP) == 0u) {
        move_fall(g);
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) {
            play_sound_here(g, 0x33u);
            set_obj16(g, OBJ_HITBOX, (uint16_t)ALARM_TURRET_DROP_HITBOX);
            start_anim(g, 1u);
            add_obj8(g, OBJ_STEP, 1);
        }
        return;
    }
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        start_anim(g, 2u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

static void fire_shot(Game *g) {
    uint16_t shot;
    play_sound_here(g, 0x7Cu);
    find_enemy_shot_slot(g);
    if (g->z) {
        shot = g->x;
        add_ram8(g, shot + OBJ_ACTIVE, 1);
        set_ram8(g, shot + OBJ_TYPE, 0x1Bu);
        set_ram8(g, shot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram8(g, shot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_ram8(g, shot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, shot + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, shot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) - 0x14u));
    }
    g->x &= 0xFFu;
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(alarm_turret_fire) {
    uint8_t shots = obj8(g, TURRET_SHOTS);
    if (ram8(g, ALARM_RAISED) != 0u && shots != 3u) {
        set_obj8(g, TURRET_SHOTS, (uint8_t)(shots + 1u));
    }
    if (obj8(g, OBJ_STEP) == 0u) {
        g->x = obj8(g, TURRET_SHOTS);
        set_obj8(g, TURRET_FIRE_DELAY, rom8(g, ALARM_TURRET_FIRE_DATA + g->x));
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    step_anim(g);
    add_obj8(g, TURRET_FIRE_DELAY, -1);
    if (obj8(g, TURRET_FIRE_DELAY) == 0u) {
        fire_shot(g);
    }
}

ROUTINE(alarm_turret_destroyed) {
    remove_object(g);
}

ROUTINE(alarm_turret_leave) {
    remove_and_respawn(g);
}
