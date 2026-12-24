#include "common.h"

#define TRAY_TIMER OBJ_DAMAGE
#define TRAY_STATION_DELAY OBJ_WALL_TILE
#define TRAY_CARRIES OBJ_PROBE_Y
#define TRAY_STOPS OBJ_TERRAIN_TOUCH
#define TRAY_EFFECT OBJ_FLOOR_TILE
#define TRAY_STATION OBJ_HEALTH
#define TRAY_TRACK OBJ_WEAKNESS
#define TRAY_NUMBER OBJ_CONTACT
#define TRAY_OWNER 0x33u
#define ROBOT_TRAY 0x36u
#define TRAY_FLAGS (WRAM_BOSS_VARS + 32u)
#define FLYERS_ALIVE (WRAM_SCENE_VARS + 14u)

ROUTINE(update_assembly_tray) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: assembly_tray_start(g); break;
    case 2u: assembly_tray_delay(g); break;
    case 4u: assembly_tray_run(g); break;
    case 6u: assembly_tray_remove(g); break;
    default: break;
    }
}

ROUTINE(assembly_tray_start) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 30u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 30u));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)ASSEMBLY_TRAY_START_HITBOX);
    set_obj8(g, OBJ_SPRITE_SET, 0x20u);
    start_anim(g, 0u);
    uint8_t delay = (uint8_t)((obj8(g, OBJ_PARAM) + 1u) * 2u);
    set_obj8(g, TRAY_TIMER, delay);
    set_obj8(g, TRAY_STATION_DELAY, delay);
    set_obj8(g, TRAY_CARRIES, 0u);
    set_obj8(g, TRAY_STOPS, 0u);
    set_obj16(g, TRAY_EFFECT, 0u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(assembly_tray_delay) {
    add_obj8(g, TRAY_TIMER, -1);
    if (obj8(g, TRAY_TIMER) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(assembly_tray_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: assembly_tray_load(g); break;
    case 2u: assembly_tray_slow_down(g); break;
    case 4u: assembly_tray_work(g); break;
    case 6u: assembly_tray_speed_up(g); break;
    case 8u: assembly_tray_cruise(g); break;
    case 10u: assembly_tray_leave(g); break;
    default: break;
    }
    if (obj8(g, OBJ_PARAM) == 2u) {
        if ((ram8(g, WRAM_FRAME_COUNTER) & 0x07u) == 0u) {
            play_sound_here(g, 0x72u);
        }
        assembly_tray_carry_player(g);
    }
    assembly_tray_follow_track(g);
    step_anim(g);
    draw_on_screen(g);
}

static void set_up_part(Game *g, uint16_t slot, uint8_t type) {
    set_slot16(g, slot, OBJ_X, obj16(g, OBJ_X));
    set_slot16(g, slot, OBJ_Y, obj16(g, OBJ_Y));
    set_slot8(g, slot, OBJ_ACTIVE, 1u);
    set_slot8(g, slot, OBJ_TYPE, type);
    set_slot8(g, slot, OBJ_PARAM, 0u);
    set_slot8(g, slot, OBJ_STATE, 0u);
    set_slot8(g, slot, OBJ_SUB_STATE, 0u);
    set_slot8(g, slot, OBJ_STEP, 0u);
}

static void start_braking(Game *g) {
    set_obj8(g, OBJ_X_ACCEL, 0x28u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
}

static void head_for_station(Game *g) {
    start_braking(g);
    set_obj8(g, TRAY_TIMER, (uint8_t)(0x0Cu - obj8(g, TRAY_STATION_DELAY)));
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(assembly_tray_load) {
    if (obj8(g, OBJ_PARAM) == 2u && ram8(g, FLYERS_ALIVE) < 3u) {
        find_enemy_slot(g);
        if (!g->z) {
            return;
        }
        set_slot16(g, g->x, TRAY_OWNER, g->dp);
        set_up_part(g, g->x, 0x13u);
        set_slot8(g, g->x, ROBOT_TRAY, obj8(g, TRAY_NUMBER));
        find_effect_slot(g);
        if (g->z) {
            set_slot16(g, g->x, OBJ_X_SPEED, g->dp);
            set_up_part(g, g->x, 0x15u);
        }
    }
    set_obj16(g, OBJ_X_SPEED, 0x0410u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0x28u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_SUB, 0u);
    set_obj8(g, OBJ_Y_SUB, 0u);
    set_obj8(g, TRAY_STATION, 0u);
    set_obj8(g, TRAY_TRACK, 0u);
    set_obj8(g, TRAY_TIMER, (uint8_t)(0x0Cu - obj8(g, TRAY_STATION_DELAY)));
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

static uint8_t tray_flags(Game *g) {
    return ram8(g, TRAY_FLAGS + obj8(g, TRAY_NUMBER));
}

static void show_station_arm(Game *g) {
    uint8_t param = obj8(g, OBJ_PARAM);
    if (obj8(g, TRAY_STOPS) >= 8u || param >= 2u || (tray_flags(g) & 0x02u) == 0u) {
        return;
    }
    uint16_t camera = ram16(g, WRAM_CAMERA_X);
    if (camera >= obj16(g, OBJ_X) || (uint16_t)(camera + 0x0100u) < obj16(g, OBJ_X)) {
        return;
    }
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    uint16_t slot = g->x;
    set_obj16(g, TRAY_EFFECT, slot);
    set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
    set_slot8(g, slot, OBJ_TYPE, 0x33u);
    set_slot8(g, slot, OBJ_PARAM, (uint8_t)(obj8(g, OBJ_PARAM) * 2u + 2u));
    set_slot8(g, slot, OBJ_STATE, 0u);
    set_slot8(g, slot, OBJ_SUB_STATE, 0u);
    set_slot8(g, slot, OBJ_STEP, 0u);
    set_slot16(g, slot, OBJ_X, obj16(g, OBJ_X));
    set_slot16(g, slot, OBJ_Y, obj16(g, OBJ_Y));
}

ROUTINE(assembly_tray_slow_down) {
    if (obj8(g, OBJ_X_SPEED + 1u) != 0u) {
        move_brake_both(g);
        return;
    }
    if (obj8(g, TRAY_TIMER) != 0u) {
        add_obj8(g, TRAY_TIMER, -1);
        return;
    }
    set_obj8(g, TRAY_TIMER, 0x1Eu);
    if ((tray_flags(g) & 0x02u) != 0u) {
        set_obj8(g, TRAY_TIMER, obj8(g, TRAY_STOPS) >= 8u ? 0x3Cu : 0x5Au);
    }
    set_obj8(g, TRAY_CARRIES, 1u);
    add_obj8(g, TRAY_STOPS, 2);
    show_station_arm(g);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

static bool take_effect_back(Game *g) {
    uint16_t effect = obj16(g, TRAY_EFFECT);
    if (effect == 0u) {
        return false;
    }
    set_slot16(g, effect, OBJ_ACTIVE, 0u);
    set_slot16(g, effect, OBJ_SUB_STATE, 0u);
    set_obj16(g, TRAY_EFFECT, 0u);
    return true;
}

static void finish_work(Game *g) {
    uint8_t param = obj8(g, OBJ_PARAM);
    if (param == 0u) {
        if (take_effect_back(g)) {
            for (uint32_t i = 0u; i <= 4u; i += 2u) {
                set_ram16(g, WRAM_PALETTE + 184u + i, rom16(g, ASSEMBLY_TRAY_WORK_PALETTE_2 + i));
            }
            add_ram16(g, WRAM_PALETTE_DIRTY, 1);
        }
    } else if (param == 1u && take_effect_back(g)) {
        set_ram16(g, WRAM_PALETTE + 158u, rom16(g, ASSEMBLY_TRAY_WORK_PALETTE));
        add_ram16(g, WRAM_PALETTE_DIRTY, 1);
    }
}

static bool is_robot_gone(Game *g) {
    uint32_t at = TRAY_FLAGS + obj8(g, TRAY_NUMBER);
    if (obj8(g, TRAY_STATION) != 6u) {
        set_ram8(g, at, ram8(g, at) & 0xFBu);
        return true;
    }
    uint8_t flags = ram8(g, at);
    if ((flags & 0x08u) != 0u) {
        return false;
    }
    return (flags & 0x02u) == 0u || (flags & 0x04u) != 0u;
}

ROUTINE(assembly_tray_work) {
    add_obj8(g, TRAY_TIMER, -1);
    if (obj8(g, TRAY_TIMER) != 0u) {
        return;
    }
    finish_work(g);
    start_braking(g);
    if (obj8(g, TRAY_STATION) != 8u && is_robot_gone(g)) {
        set_obj8(g, TRAY_CARRIES, 0u);
        set_obj8(g, TRAY_TIMER, obj8(g, TRAY_STATION_DELAY));
        set_obj8(g, OBJ_SUB_STATE, 6u);
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, TRAY_CARRIES, 0x40u);
    set_obj8(g, TRAY_TIMER, obj8(g, TRAY_STATION_DELAY));
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
}

ROUTINE(assembly_tray_speed_up) {
    if (obj8(g, TRAY_TIMER) != 0u) {
        add_obj8(g, TRAY_TIMER, -1);
        return;
    }
    assembly_tray_check_station(g);
    if (g->c) {
        head_for_station(g);
        return;
    }
    move_brake_y_speed_x(g);
    if (obj16(g, OBJ_X_SPEED) >= 0x0400u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
}

ROUTINE(assembly_tray_cruise) {
    assembly_tray_check_station(g);
    if (g->c) {
        head_for_station(g);
    } else {
        move_object(g);
    }
}

ROUTINE(assembly_tray_leave) {
    if (obj8(g, TRAY_TIMER) != 0u) {
        add_obj8(g, TRAY_TIMER, -1);
        return;
    }
    move_brake_both(g);
    if (obj16(g, OBJ_Y) >= 0x0400u) {
        set_obj8(g, TRAY_STATION, 0u);
        set_obj8(g, TRAY_TRACK, 0u);
        set_obj8(g, OBJ_STATE, 6u);
    }
}

ROUTINE(assembly_tray_remove) {
    remove_object(g);
}

ROUTINE(assembly_tray_follow_track) {
    uint8_t track = obj8(g, TRAY_TRACK);
    if (obj16(g, OBJ_X) >= rom16(g, ASSEMBLY_TRAY_FOLLOW_TRACK_DATA + track)) {
        set_obj8(g, TRAY_TRACK, (uint8_t)(track + 4u));
        set_obj16(g, OBJ_Y_SPEED, rom16(g, ASSEMBLY_TRAY_FOLLOW_TRACK_Y_SPEED + track));
    }
}

ROUTINE(assembly_tray_check_station) {
    uint8_t station = obj8(g, TRAY_STATION);
    g->c = obj16(g, OBJ_X) >= rom16(g, ASSEMBLY_TRAY_CHECK_STATION_DATA + station);
    if (g->c) {
        set_obj8(g, TRAY_STATION, (uint8_t)(station + 2u));
    }
}

ROUTINE(assembly_tray_carry_player) {
    if ((ram8(g, WRAM_BOSS_BEATEN) | ram8(g, WRAM_PLAYER_INVULNERABLE)) != 0u || ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
        return;
    }
    g->x = 0x09D8u;
    check_overlap(g);
    if (!g->c) {
        return;
    }
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    uint32_t at = TRAY_FLAGS + obj8(g, TRAY_NUMBER);
    set_ram8(g, at, ram8(g, at) | 0x80u);
}
