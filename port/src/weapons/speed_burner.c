#include "common.h"

#define OBJ_LIFE 0x37u
#define OBJ_HIT_STARTED 0x38u
#define ON_FLOOR 0x04u
#define ON_WALL 0x03u
#define SOLID_TILE 0x33u
#define WATER_TILE_A 0x0Du
#define WATER_TILE_B 0x0Eu
#define DOUSED_STATE 0x0Eu
#define DOUSED_TYPE 0x23u

static void send_off(Game *g, uint16_t speed) {
    g->a = speed;
    speed_burner_set_x_speed(g);
}

ROUTINE(speed_burner_set_x_speed) {
    if (!faces_right(g)) {
        g->a = (uint16_t)(0u - g->a);
    }
    set_obj16(g, OBJ_X_SPEED, g->a);
}

ROUTINE(speed_burner_copy_position) {
    set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
}

static void become_doused(Game *g) {
    set_obj8(g, OBJ_STATE, DOUSED_STATE);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_PARAM, DOUSED_STATE);
    set_obj8(g, OBJ_TYPE, DOUSED_TYPE);
    set_a8(g, DOUSED_TYPE);
    g->z = false;
}

ROUTINE(speed_burner_check_water) {
    set_obj8(g, OBJ_PROBE_X, 0u);
    probe_terrain_long(g);
    uint8_t tile = (uint8_t)g->a & 0x3Fu;
    if (tile == WATER_TILE_B || tile == WATER_TILE_A) {
        become_doused(g);
        return;
    }
    uint16_t water = ram16(g, WRAM_WATER_LEVEL);
    if (water != 0u && water < obj16(g, OBJ_Y)) {
        become_doused(g);
        return;
    }
    set_a8(g, 0u);
    g->z = true;
}

ROUTINE(speed_burner_check_player_water) {
    if (ram8(g, WRAM_PLAYER_UNDERWATER) != 0u) {
        become_doused(g);
    } else {
        speed_burner_check_water(g);
    }
}

ROUTINE(spawn_speed_burner_ground_flame) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x03u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_PROBE_Y, 0x18u);
    probe_terrain_long(g);
    if ((uint8_t)g->a < SOLID_TILE) {
        return;
    }
    find_shot_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x0Eu);
        set_ram8(g, g->x + OBJ_PARAM, 1u);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        speed_burner_copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_speed_burner_trail) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x03u) != 0u) {
        return;
    }
    find_shot_effect_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 6u);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, g->x + OBJ_PARAM, 0u);
        speed_burner_copy_position(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_speed_burner_twin_effects) {
    for (g->y = 1u; g->y < 0x8000u; g->y--) {
        find_shot_effect_slot(g);
        if (!g->z) {
            break;
        }
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 6u);
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)(g->y | 0x80u));
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        speed_burner_copy_position(g);
        set_ram16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void fit_hitbox_to_frame(Game *g) {
    set_hitbox(g, SPEED_BURNER_START_HITBOX + (obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) * 4u);
}

static void start_ground_flame(Game *g) {
    set_obj8(g, OBJ_STATE, 0x0Cu);
    set_obj8(g, OBJ_INVULNERABLE, 0x0Cu);
    set_obj8(g, OBJ_LIFE, 0x3Cu);
    set_obj8(g, OBJ_TILE_BASE, 0x0Au);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    send_off(g, 0x0100u);
    set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
    set_hitbox(g, SPEED_BURNER_START_HITBOX_2);
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    start_anim(g, 0x01u);
}

ROUTINE(speed_burner_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_HIT_STARTED, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x25u);
    if (obj8(g, OBJ_PARAM) != 0u) {
        start_ground_flame(g);
        return;
    }
    set_obj8(g, OBJ_TILE_BASE, 2u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    move_shot_to_muzzle_long(g);
    set_obj8(g, OBJ_PROBE_X, 0u);
    send_off(g, 0x0500u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_hitbox(g, SPEED_BURNER_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)SPEED_BURNER_START_TILE_SET);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    speed_burner_check_player_water(g);
    play_sound_centred(g, g->z ? 0x38u : 0x39u);
    start_anim(g, 0x06u);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(speed_burner_light) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        start_anim(g, 0x07u);
    }
    step_anim(g);
    spawn_speed_burner_ground_flame(g);
    fit_hitbox_to_frame(g);
}

ROUTINE(speed_burner_fly) {
    step_anim(g);
    spawn_speed_burner_trail(g);
    spawn_speed_burner_ground_flame(g);
}

ROUTINE(speed_burner_run) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: speed_burner_light(g); break;
    case 2u: speed_burner_fly(g); break;
    default: break;
    }
    set_obj8(g, OBJ_PROBE_Y, 0u);
    speed_burner_check_water(g);
    load_frame_tiles(g);
    move_object_x(g);
    draw_on_screen(g);
}

ROUTINE(speed_burner_ground_flame_fall) {
    add_obj8(g, OBJ_LIFE, -1);
    if (obj8(g, OBJ_LIFE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & ON_FLOOR) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_obj8(g, OBJ_LIFE, 0x3Cu);
        send_off(g, 0x0200u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    }
    move_object(g);
}

static void die_out(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 4u);
    start_anim(g, 0x02u);
}

ROUTINE(speed_burner_ground_flame_slide) {
    add_obj8(g, OBJ_LIFE, -1);
    uint8_t touch = obj8(g, OBJ_TERRAIN_TOUCH);
    if (obj8(g, OBJ_LIFE) == 0u || (touch & ON_FLOOR) == 0u || (touch & ON_WALL) != 0u) {
        die_out(g);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        die_out(g);
        return;
    }
    move_object_x(g);
}

ROUTINE(speed_burner_ground_flame_die_out) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    step_anim(g);
    draw_on_screen(g);
    move_object_x(g);
}

ROUTINE(speed_burner_ground_flame) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: speed_burner_ground_flame_fall(g); break;
    case 2u: speed_burner_ground_flame_slide(g); break;
    case 4u: speed_burner_ground_flame_die_out(g); break;
    default: break;
    }
    collide_terrain(g);
}

ROUTINE(speed_burner_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(speed_burner_hit) {
    if (obj8(g, OBJ_PARAM) != 0u) {
        speed_burner_remove(g);
        return;
    }
    g->x = obj8(g, OBJ_HIT_STARTED);
    if (g->x == 0u) {
        add_obj8(g, OBJ_HIT_STARTED, 1);
        start_anim(g, 0x08u);
    }
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    step_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(speed_burner_underwater_begin) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    spawn_speed_burner_twin_effects(g);
    start_anim(g, 0x05u);
    load_frame_tiles(g);
}

ROUTINE(speed_burner_underwater_move) {
    move_object_x(g);
}

ROUTINE(speed_burner_underwater) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: speed_burner_underwater_begin(g); break;
    case 2u: speed_burner_underwater_move(g); break;
    default: break;
    }
}

ROUTINE(update_speed_burner) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: speed_burner_start(g); break;
    case 0x02u: speed_burner_run(g); break;
    case 0x04u:
    case 0x06u:
    case 0x08u: speed_burner_hit(g); break;
    case 0x0Au: speed_burner_remove(g); break;
    case 0x0Cu: speed_burner_ground_flame(g); break;
    case 0x0Eu: speed_burner_underwater(g); break;
    default: break;
    }
}
