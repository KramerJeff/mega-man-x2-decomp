#include "common.h"

#define OBJ_WEAVE 0x37u
#define OBJ_WEAVE_TIMER 0x38u
#define OBJ_RECORD 0x39u
#define OBJ_RECORD_PLACE 0x3Du
#define RECORD_BANK 0x10000u
#define RECORDS 0xB800u
#define RECORD_END 0xFFFFu
#define PIECE_TYPE 0x1Du
#define TOP_SPEED 0x0800u

static uint32_t record_at(const Game *g, uint8_t place) {
    return RECORD_BANK + obj16(g, OBJ_RECORD) + place;
}

static void spawn_side_shots(Game *g) {
    for (g->y = 2u; g->y != 0u; g->y--) {
        find_shot_slot(g);
        if (!g->z) {
            break;
        }
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, PIECE_TYPE);
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)g->y);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spiral_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_TILE_BASE, 8u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 0x06u));
    move_shot_to_muzzle_long(g);
    set_obj16(g, OBJ_X_SPEED, faces_right(g) ? 0x0200u : 0xFE00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x4000u);
    set_hitbox(g, SPIRAL_SHOT_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)SPIRAL_SHOT_START_TILE_SET);
    spawn_side_shots(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x54u);
    start_anim(g, 0x02u);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(spiral_shot_fly) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    if (!faces_right(g)) {
        move_brake_both(g);
        uint16_t difference = (uint16_t)((uint16_t)(0u - TOP_SPEED) - obj16(g, OBJ_X_SPEED));
        if (difference < 0x8000u) {
            set_obj16(g, OBJ_X_SPEED, (uint16_t)(0u - TOP_SPEED));
        }
    } else {
        move_brake_y_speed_x(g);
        uint16_t difference = (uint16_t)(TOP_SPEED - obj16(g, OBJ_X_SPEED));
        if (difference >= 0x8000u) {
            set_obj16(g, OBJ_X_SPEED, TOP_SPEED);
        }
    }
    step_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(spiral_shot_deflected) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    spiral_shot_fly(g);
}

ROUTINE(spiral_shot_burst) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        start_anim(g, 0x03u);
    }
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    step_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(spiral_shot_hit) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    spawn_hit_spark(g);
}

ROUTINE(spiral_shot_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(spiral_shot_side_clear_record) {
    for (uint32_t block = 0u; block < 0x100u; block += 8u) {
        uint32_t at = RECORD_BANK + obj16(g, OBJ_RECORD) + block;
        set_ram16(g, at + 6u, 0u);
        set_ram16(g, at + 4u, 0u);
        set_ram16(g, at + 2u, 0x7F00u);
        set_ram16(g, at, 0x7F00u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spiral_shot_side_spawn_trail) {
    for (g->y = 2u; g->y < 0x8000u; g->y--) {
        find_shot_effect_slot(g);
        if (!g->z) {
            break;
        }
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x05u);
        set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, g->x + OBJ_PARAM, (uint8_t)g->y);
        set_ram8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        set_ram16(g, g->x + OBJ_X_SPEED, obj16(g, OBJ_RECORD));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spiral_shot_side_next_speed) {
    add_obj8(g, OBJ_WEAVE_TIMER, -1);
    if (obj8(g, OBJ_WEAVE_TIMER) != 0u) {
        return;
    }
    g->x = obj8(g, OBJ_WEAVE);
    if (rom8(g, SPIRAL_SHOT_SIDE_NEXT_SPEED_DATA + g->x) == 0u) {
        set_obj8(g, OBJ_WEAVE, 0u);
        g->x = 0u;
    }
    set_obj8(g, OBJ_WEAVE_TIMER, rom8(g, SPIRAL_SHOT_SIDE_NEXT_SPEED_DATA + g->x));
    set_obj8(g, OBJ_LAYER, rom8(g, SPIRAL_SHOT_SIDE_NEXT_SPEED_LAYER + g->x));
    set_obj16(g, OBJ_X_SPEED, rom16(g, SPIRAL_SHOT_SIDE_NEXT_SPEED_X_SPEED + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, SPIRAL_SHOT_SIDE_NEXT_SPEED_Y_SPEED + g->x));
    set_obj8(g, OBJ_WEAVE, (uint8_t)(obj8(g, OBJ_WEAVE) + 6u));
}

static uint16_t signed_low_byte(const Game *g, uint32_t address) {
    return (uint16_t)(int16_t)(int8_t)rom8(g, address);
}

ROUTINE(spiral_shot_side_check_main) {
    uint16_t main_shot = obj16(g, OBJ_SPAWN_FLAG);
    g->z = ram8(g, main_shot) != 0u && ram8(g, main_shot + OBJ_TYPE) == obj8(g, OBJ_TYPE);
    g->x = main_shot & 0xFFu;
}

ROUTINE(spiral_shot_side_follow_main) {
    uint16_t main_shot = obj16(g, OBJ_SPAWN_FLAG);
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, main_shot + OBJ_X) - ram16(g, main_shot + OBJ_LAST_X) + obj16(g, OBJ_X)));
    g->x = main_shot & 0xFFu;
}

ROUTINE(spiral_shot_side_record) {
    uint8_t place = obj8(g, OBJ_RECORD_PLACE);
    set_ram16(g, record_at(g, place), obj16(g, OBJ_X));
    place = (uint8_t)(place + 2u);
    set_ram16(g, record_at(g, place), obj16(g, OBJ_Y));
    place = (uint8_t)(place + 2u);
    set_ram8(g, record_at(g, place), obj8(g, OBJ_LAYER));
    set_obj8(g, OBJ_RECORD_PLACE, (uint8_t)(place + 4u));
}

ROUTINE(spiral_shot_side_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    g->x = obj8(g, OBJ_PARAM);
    set_obj8(g, OBJ_WEAVE, rom8(g, SPIRAL_SHOT_SIDE_START_DATA_3 + g->x));
    set_obj8(g, OBJ_WEAVE_TIMER, 1u);
    set_obj8(g, OBJ_TILE_BASE, (uint8_t)(obj8(g, OBJ_TILE_BASE) + 4u));
    g->x = (uint16_t)((obj8(g, OBJ_PARAM) - 1u) * 2u);
    add_obj16(g, OBJ_X, signed_low_byte(g, SPIRAL_SHOT_SIDE_START_DATA + g->x));
    add_obj16(g, OBJ_Y, signed_low_byte(g, SPIRAL_SHOT_SIDE_START_DATA_2 + g->x));
    set_hitbox(g, SPIRAL_SHOT_SIDE_START_HITBOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)SPIRAL_SHOT_START_TILE_SET);
    set_obj16(g, OBJ_RECORD, (uint16_t)(((obj8(g, OBJ_PARAM) - 1u) << 8) + RECORDS));
    spiral_shot_side_clear_record(g);
    spiral_shot_side_spawn_trail(g);
    set_obj8(g, OBJ_RECORD_PLACE, 0u);
    spiral_shot_side_next_speed(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x54u);
    start_anim(g, 0x01u);
    if (obj8(g, OBJ_PARAM) == 1u) {
        load_frame_tiles(g);
    }
    draw_on_screen(g);
}

ROUTINE(spiral_shot_side_weave) {
    spiral_shot_side_check_main(g);
    if (!g->z) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_speed_by_facing(g, TOP_SPEED);
        return;
    }
    spiral_shot_side_next_speed(g);
    move_object(g);
    spiral_shot_side_follow_main(g);
}

ROUTINE(spiral_shot_side_straight) {
    move_object_x(g);
}

ROUTINE(spiral_shot_side_fly) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: spiral_shot_side_weave(g); break;
    case 2u: spiral_shot_side_straight(g); break;
    default: break;
    }
    spiral_shot_side_record(g);
    draw_on_screen(g);
}

ROUTINE(spiral_shot_side_deflected) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    spiral_shot_side_fly(g);
}

ROUTINE(spiral_shot_side_burst) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    step_anim(g);
    load_frame_tiles(g);
    spiral_shot_side_record(g);
    draw_on_screen(g);
}

ROUTINE(spiral_shot_side_remove) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_WEAVE_TIMER, 0x1Eu);
        g->y = obj8(g, OBJ_RECORD_PLACE);
        set_ram16(g, record_at(g, (uint8_t)g->y), RECORD_END);
        return;
    }
    set_obj8(g, OBJ_RECORD_PLACE, (uint8_t)(obj8(g, OBJ_RECORD_PLACE) + 8u));
    add_obj8(g, OBJ_WEAVE_TIMER, -1);
    if (obj8(g, OBJ_WEAVE_TIMER) != 0u) {
        return;
    }
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(spiral_shot_side) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: spiral_shot_side_start(g); break;
    case 0x02u: spiral_shot_side_fly(g); break;
    case 0x04u: spiral_shot_side_burst(g); break;
    case 0x06u: spiral_shot_side_deflected(g); break;
    case 0x08u: spiral_shot_hit(g); break;
    case 0x0Au: spiral_shot_side_remove(g); break;
    default: break;
    }
}

ROUTINE(update_spiral_shot) {
    if (obj8(g, OBJ_PARAM) != 0u) {
        spiral_shot_side(g);
        return;
    }
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: spiral_shot_start(g); break;
    case 0x02u: spiral_shot_fly(g); break;
    case 0x04u: spiral_shot_burst(g); break;
    case 0x06u: spiral_shot_deflected(g); break;
    case 0x08u: spiral_shot_hit(g); break;
    case 0x0Au: spiral_shot_remove(g); break;
    default: break;
    }
}
