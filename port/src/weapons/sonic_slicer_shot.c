#include "common.h"

#define OBJ_BOUNCES 0x37u
#define OBJ_SLOT_BIT 0x38u
#define OBJ_RECORD 0x39u
#define OBJ_TRAIL_ALIVE 0x3Bu
#define OBJ_RECORD_PLACE 0x3Du
#define RECORD_BANK 0x10000u
#define RECORDS 0xB800u
#define RECORD_SIZE 0x80u
#define RECORD_END 0xFFFFu
#define ALL_SLOTS 0x0Fu
#define BLADE_TYPE 0x0Bu

static uint32_t record_at(const Game *g, uint32_t place) {
    return RECORD_BANK + obj16(g, OBJ_RECORD) + place;
}

static void step_record_place(Game *g) {
    set_obj8(g, OBJ_RECORD_PLACE, (uint8_t)((obj8(g, OBJ_RECORD_PLACE) + 4u) & 0x7Fu));
}

ROUTINE(sonic_slicer_take_trail) {
    uint8_t bit = 1u;
    uint8_t index = 0u;
    uint8_t used = ram8(g, WRAM_SHOT_SLOTS_USED);
    while ((used & 1u) != 0u) {
        used >>= 1;
        bit = (uint8_t)(bit << 1);
        index++;
        if (index >= 4u) {
            return;
        }
    }
    set_obj8(g, OBJ_SLOT_BIT, bit);
    set_ram8(g, WRAM_SHOT_SLOTS_USED, (uint8_t)(ram8(g, WRAM_SHOT_SLOTS_USED) | bit));
    set_obj16(g, OBJ_RECORD, (uint16_t)(index * RECORD_SIZE + RECORDS));
}

ROUTINE(sonic_slicer_record_trail) {
    uint8_t place = obj8(g, OBJ_RECORD_PLACE);
    set_ram16(g, record_at(g, place), obj16(g, OBJ_X));
    place = (uint8_t)(place + 2u);
    set_ram16(g, record_at(g, place), obj16(g, OBJ_Y));
    set_obj8(g, OBJ_RECORD_PLACE, (uint8_t)((place + 2u) & 0x7Fu));
}

ROUTINE(sonic_slicer_spawn_trail) {
    for (g->y = 1u; g->y < 0x8000u; g->y--) {
        find_shot_effect_slot(g);
        if (!g->z) {
            break;
        }
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 2u);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)g->y);
        set_ram16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        set_ram16(g, g->x + OBJ_X_SPEED, obj16(g, OBJ_RECORD));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sonic_slicer_clear_trail) {
    for (uint32_t place = 0u; place < RECORD_SIZE; place += 2u) {
        set_ram16(g, record_at(g, place), 0x7F00u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sonic_slicer_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_TRAIL_ALIVE, 0xFFu);
    if (ram8(g, WRAM_SHOT_SLOTS_USED) == ALL_SLOTS) {
        remove_enemy(g);
        return;
    }
    sonic_slicer_take_trail(g);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    add_ram8(g, WRAM_PLAYER_SHOT_LIMIT, 1);
    set_obj8(g, OBJ_TILE_BASE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_RECORD_PLACE, 0u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    set_obj8(g, OBJ_BOUNCES, 0u);
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    }
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 4u);
    set_obj16(g, OBJ_Y_ACCEL, rom16(g, SONIC_SLICER_START_Y_ACCEL + g->x));
    set_speed_by_facing(g, rom16(g, SONIC_SLICER_START_DATA + g->x));
    set_obj16(g, OBJ_Y_SPEED, 0xFF80u);
    set_hitbox(g, SONIC_SLICER_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)SONIC_SLICER_START_TILE_SET);
    sonic_slicer_spawn_trail(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x41u);
    sonic_slicer_clear_trail(g);
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        start_anim(g, 0x01u);
    } else {
        move_shot_to_muzzle_long(g);
        start_anim(g, 0x00u);
        load_frame_tiles(g);
    }
    draw_on_screen(g);
}

static void spawn_second_blade(Game *g) {
    for (g->y = 1u; g->y != 0u; g->y--) {
        find_shot_slot(g);
        if (!g->z) {
            break;
        }
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, BLADE_TYPE);
        set_ram8(g, g->x + OBJ_INVULNERABLE, BLADE_TYPE);
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)g->y);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
}

ROUTINE(sonic_slicer_split) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        start_anim(g, 0x01u);
        spawn_second_blade(g);
    }
    step_anim(g);
}

static void spawn_wall_flash(Game *g) {
    find_shot_effect_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x0Au);
        set_ram8(g, g->x + OBJ_PARAM, 0x0Bu);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(sonic_slicer_ricochet) {
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x03u) != 0u) {
        play_sound_here(g, 0x2Au);
        spawn_wall_flash(g);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ FACING_RIGHT);
        negate_obj16(g, OBJ_X_SPEED);
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) != 0u) {
        play_sound_here(g, 0x2Au);
        add_obj8(g, OBJ_BOUNCES, 1);
        if (obj8(g, OBJ_BOUNCES) >= 3u) {
            set_obj8(g, OBJ_STATE, 0x0Au);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        uint16_t speed = (uint16_t)(0u - obj16(g, OBJ_Y_SPEED));
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)((speed >> 1) | (speed & 0x8000u)));
    }
    step_anim(g);
    move_speed_y_brake_x(g);
    uint8_t fall = obj8(g, OBJ_Y_SPEED + 1u);
    if (fall < 0x80u && fall > 0x03u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, 0x03u);
    }
    collide_terrain(g);
    sonic_slicer_record_trail(g);
}

ROUTINE(sonic_slicer_run) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sonic_slicer_split(g); break;
    case 2u: sonic_slicer_ricochet(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(sonic_slicer_break_begin) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    play_sound_here(g, 0x3Du);
    start_anim(g, 0x04u);
    set_obj8(g, OBJ_TRAIL_ALIVE, 0u);
    g->y = obj8(g, OBJ_RECORD_PLACE);
    set_ram16(g, record_at(g, g->y), RECORD_END);
}

ROUTINE(sonic_slicer_break_end) {
    step_record_place(g);
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    step_anim(g);
}

ROUTINE(sonic_slicer_break) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sonic_slicer_break_begin(g); break;
    case 2u: sonic_slicer_break_end(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(sonic_slicer_hit) {
    set_obj8(g, OBJ_STATE, 8u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 8u);
    sonic_slicer_break(g);
}

ROUTINE(sonic_slicer_remove) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_BOUNCES, 0x1Eu);
        g->y = obj8(g, OBJ_RECORD_PLACE);
        set_ram16(g, record_at(g, g->y), RECORD_END);
        return;
    }
    step_record_place(g);
    add_obj8(g, OBJ_BOUNCES, -1);
    if (obj8(g, OBJ_BOUNCES) != 0u) {
        return;
    }
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_SHOT_LIMIT, -1);
    if (obj8(g, OBJ_PARAM) == 0u) {
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    }
    set_ram8(g, WRAM_SHOT_SLOTS_USED, (uint8_t)(ram8(g, WRAM_SHOT_SLOTS_USED) & ~obj8(g, OBJ_SLOT_BIT)));
    remove_enemy(g);
}

ROUTINE(update_sonic_slicer_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: sonic_slicer_start(g); break;
    case 0x02u: sonic_slicer_run(g); break;
    case 0x04u:
    case 0x06u: sonic_slicer_hit(g); break;
    case 0x08u: sonic_slicer_break(g); break;
    case 0x0Au: sonic_slicer_remove(g); break;
    default: break;
    }
}
