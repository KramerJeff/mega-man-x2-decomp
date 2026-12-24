#include "helpers.h"

#define BEAM_ANGLE 0x33u
#define BEAM_PICTURE 0x35u
#define BEAM_SAVED_X 0x36u
#define BEAM_SAVED_X_HIGH 0x38u
#define BEAM_SAVED_Y 0x3Au
#define BEAM_PIECES 0x3Cu
#define BEAM_STANDING 0x3Du
#define BEAM_SHAKE 0x3Eu
#define PIECE_LIST 0x1D400u
#define BEAM_STEP 0x0028u
#define SHOT_COUNT 0x002Cu
#define SHOT_INDEX 0x002Du
#define VEHICLE_OFFSET 0x02F0u
#define VEHICLE_FLAGS 0x0CD8u
#define VEHICLE_TILTED 0x0CF4u
#define CX4 0x7F80u
#define ROOM_LEFT 0x0850u
#define ROOM_RIGHT 0x0B00u

static void put(Game *g, uint32_t offset, uint8_t value) {
    reg_write8(g, CX4 + offset, value);
}

static void put16(Game *g, uint32_t offset, uint16_t value) {
    reg_write16(g, CX4 + offset, value);
}

static uint8_t take(Game *g, uint32_t offset) {
    return reg_read8(g, CX4 + offset);
}

static void run_cx4(Game *g, uint8_t function) {
    set_a8(g, 2u);
    g->y = function;
    cx4_run(g);
}

ROUTINE(update_tipping_beam) {
    set_obj8(g, BEAM_STANDING, 0u);
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: tipping_beam_start(g); break;
    case 2u: tipping_beam_tip(g); break;
    case 4u: tipping_beam_down(g); break;
    default: break;
    }
    draw_tipping_beam(g);
    place_tipping_beam_pieces(g);
    if (ram8(g, WRAM_VEHICLE_ACTIVE) != 0u && (ram8(g, VEHICLE_FLAGS) & 0x40u)) {
        tipping_beam_hold_bike(g);
    } else {
        set_ram8(g, WRAM_PLAYER_TERRAIN_OFF, 0u);
        add_obj8(g, BEAM_STANDING, 1);
        tipping_beam_hold_player(g);
        tipping_beam_hold_vehicle(g);
    }
    draw_on_screen(g);
    tipping_beam_check_leave(g);
}

ROUTINE(set_tipping_beam_look) {
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_GROUP, 0x0Au);
    set_obj8(g, OBJ_SPRITE_SET, 0x84u);
    set_a8(g, 0u);
    set_anim(g);
}

ROUTINE(tipping_beam_start) {
    set_tipping_beam_look(g);
    set_obj8(g, OBJ_TILE_SET, 0xC1u);
    set_obj8(g, OBJ_TILE_SET + 1u, 0xA4u);
    set_ram8(g, 0x0008u, 0u);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    set_ram8(g, 0x0000u, rom8(g, TIPPING_BEAM_START_DATA + g->x));
    set_ram8(g, 0x0001u, rom8(g, TIPPING_BEAM_START_DATA_2 + g->x));
    set_obj8(g, OBJ_HEALTH, 0x0Au);
    set_obj8(g, OBJ_HITBOX, 0xD2u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xD5u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, BEAM_PICTURE, 0u);
    set_obj8(g, BEAM_SHAKE, 0u);
    set_obj8(g, BEAM_ANGLE, 0xA0u);
    set_obj8(g, BEAM_ANGLE + 1u, 1u);
    set_ram8(g, 0x0002u, 0x0Du);
    set_ram8(g, 0x0004u, obj8(g, OBJ_X));
    set_ram8(g, 0x0005u, obj8(g, OBJ_X + 1u));
    set_ram8(g, 0x0006u, 0u);
    set_ram8(g, 0x0007u, 0u);
    set_obj8(g, BEAM_PIECES, 0u);
    do {
        uint16_t piece;
        uint16_t at;
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        piece = g->x;
        add_ram8(g, piece + OBJ_ACTIVE, 1);
        set_ram8(g, piece + OBJ_TYPE, 0x38u);
        set_ram16(g, 0x0004u, (uint16_t)(ram16(g, 0x0004u) + ram16(g, 0x0000u)));
        set_ram16(g, piece + OBJ_X, ram16(g, 0x0004u));
        set_ram16(g, piece + OBJ_Y, obj16(g, OBJ_Y));
        at = ram16(g, 0x0006u);
        set_ram16(g, PIECE_LIST + at, piece);
        add_ram16(g, 0x0006u, 2);
        add_obj8(g, BEAM_PIECES, 1);
        add_ram8(g, 0x0002u, -1);
    } while (ram8(g, 0x0002u) != 0u);
    g->x &= 0xFFu;
    add_obj8(g, OBJ_STATE, 2);
}

ROUTINE(tipping_beam_tip) {
    uint16_t angle;
    tipping_beam_check_shots(g);
    if (g->v) {
        set_obj8(g, BEAM_SHAKE, 3u);
    }
    if (obj8(g, BEAM_SHAKE) == 0u) {
        return;
    }
    add_obj8(g, BEAM_SHAKE, -1);
    angle = (uint16_t)((obj16(g, BEAM_ANGLE) + 2u) & 0x01FFu);
    set_obj16(g, BEAM_ANGLE, angle);
    if (angle >= 0x01E4u) {
        add_obj8(g, OBJ_STATE, 2);
    }
}

ROUTINE(tipping_beam_down) {
    tipping_beam_check_shots(g);
}

ROUTINE(draw_tipping_beam) {
    load_frame_tiles_cx4(g);
    put16(g, 0x00u, (uint16_t)(~obj16(g, BEAM_ANGLE) & 0x01FFu));
    put(g, 0x02u, 0u);
    put(g, 0x03u, 0x10u);
    put(g, 0x04u, 0u);
    put(g, 0x05u, 0u);
    put(g, 0x06u, 0x10u);
    put(g, 0x07u, 0u);
    put(g, 0x08u, 0u);
    put(g, 0x09u, 0x20u);
    put(g, 0x0Au, 0u);
    put(g, 0x0Bu, 0u);
    put(g, 0x0Cu, 0x20u);
    put(g, 0x0Du, 0u);
    put(g, 0x0Eu, 0u);
    put(g, 0x0Fu, 0u);
    put(g, 0x10u, 0x10u);
    put(g, 0x11u, 0u);
    put(g, 0x12u, 0u);
    put(g, 0x13u, 0x10u);
    put(g, 0x14u, 0u);
    g->x = obj8(g, BEAM_PICTURE);
    put(g, 0x15u, rom8(g, DRAW_TIPPING_BEAM_DATA + g->x));
    put(g, 0x16u, 0x08u);
    put(g, 0x17u, 0u);
    set_a8(g, 3u);
    g->x = 1u;
    g->y = 0u;
    cx4_load_and_run(g);
    set_a8(g, (uint8_t)(obj8(g, BEAM_PICTURE) + 0x15u));
    copy_cx4_picture(g);
    add_obj8(g, BEAM_PICTURE, 1);
    set_obj8(g, BEAM_PICTURE, obj8(g, BEAM_PICTURE) & 3u);
    if (obj8(g, BEAM_PICTURE) == 0u) {
        g->x = 0x38u;
        load_boss_tiles(g);
    }
}

ROUTINE_RETURNS(tipping_beam_check_shots, OUT_OVERFLOW) {
    set_obj8(g, OBJ_VISIBLE, 1u);
    set_ram8(g, SHOT_COUNT, obj8(g, BEAM_PIECES));
    set_ram8(g, SHOT_INDEX, 0u);
    set_obj16(g, BEAM_SAVED_X, obj16(g, OBJ_X_SUB));
    set_obj16(g, BEAM_SAVED_X_HIGH, obj16(g, OBJ_X + 1u));
    set_obj16(g, BEAM_SAVED_Y, obj16(g, OBJ_Y));
    for (;;) {
        uint16_t piece;
        g->x = ram8(g, SHOT_INDEX);
        piece = ram16(g, PIECE_LIST + g->x);
        g->y = piece;
        set_obj16(g, OBJ_X, ram16(g, (uint16_t)(piece + OBJ_X)));
        set_obj16(g, OBJ_Y, ram16(g, (uint16_t)(piece + OBJ_Y)));
        g->y &= 0xFFu;
        take_shot_hits(g);
        if (g->v) {
            break;
        }
        add_ram8(g, SHOT_INDEX, 1);
        add_ram8(g, SHOT_INDEX, 1);
        add_ram8(g, SHOT_COUNT, -1);
        if (ram8(g, SHOT_COUNT) == 0u) {
            break;
        }
    }
    set_obj16(g, OBJ_X_SUB, obj16(g, BEAM_SAVED_X));
    set_obj16(g, OBJ_X + 1u, obj16(g, BEAM_SAVED_X_HIGH));
    set_obj16(g, OBJ_Y, obj16(g, BEAM_SAVED_Y));
}

ROUTINE(tipping_beam_hold_player) {
    g->x = 0u;
    tipping_beam_stand_on(g);
}

ROUTINE(tipping_beam_hold_vehicle) {
    if (ram8(g, WRAM_VEHICLE_ACTIVE) != 0u) {
        tipping_beam_hold_bike(g);
    }
}

ROUTINE(tipping_beam_hold_bike) {
    if (ram8(g, WRAM_VEHICLE_STATE) == 4u) {
        return;
    }
    g->x = VEHICLE_OFFSET;
    tipping_beam_stand_on(g);
    if (g->c && obj16(g, BEAM_ANGLE) < 0x01C0u) {
        set_ram8(g, VEHICLE_TILTED, 1u);
    }
}

static bool stand(Game *g, uint16_t who) {
    uint16_t along;
    uint16_t top;
    uint16_t feet;
    if (ram16(g, WRAM_PLAYER_X + who) < obj16(g, OBJ_X)) {
        return false;
    }
    along = (uint16_t)(ram16(g, WRAM_PLAYER_X + who) - obj16(g, OBJ_X));
    set_ram16(g, 0x0000u, along);
    put16(g, 0x00u, ram16(g, BEAM_STEP));
    put16(g, 0x03u, 0x00C3u);
    put(g, 0x02u, 0u);
    put(g, 0x05u, 0u);
    run_cx4(g, 0x25u);
    if (take(g, 0x01u) < ram16(g, 0x0000u)) {
        return false;
    }
    put16(g, 0x01u, (uint16_t)-ram16(g, SHOT_COUNT));
    put16(g, 0x03u, ram16(g, BEAM_STEP));
    put(g, 0x00u, 0u);
    put(g, 0x05u, 0u);
    run_cx4(g, 0x05u);
    put(g, 0x03u, ram8(g, 0x0000u));
    put(g, 0x04u, 0u);
    put(g, 0x05u, 0u);
    run_cx4(g, 0x25u);
    top = (uint16_t)(obj16(g, OBJ_Y) - reg_read16(g, CX4 + 0x01u));
    set_ram16(g, 0x0002u, top);
    set_ram16(g, 0x0004u, (uint16_t)(top + 0x0018u));
    feet = ram8(g, WRAM_PLAYER_FLOOR_SNAP_OFF + who) == 0u ? 0x001Fu : 0x001Au;
    feet = (uint16_t)(feet + ram16(g, WRAM_PLAYER_Y + who));
    if (feet < ram16(g, 0x0002u) || feet >= ram16(g, 0x0004u)) {
        return false;
    }
    set_ram16(g, WRAM_PLAYER_Y + who, (uint16_t)(ram16(g, 0x0002u) - 0x001Au));
    set_ram8(g, WRAM_PLAYER_CONTACT + who, 4u);
    if ((uint8_t)who == 0u && obj8(g, BEAM_STANDING) != 0u) {
        add_ram8(g, WRAM_PLAYER_TERRAIN_OFF, 1);
        set_ram8(g, WRAM_PLAYER_TERRAIN_TOUCH, 0u);
    }
    return true;
}

ROUTINE_RETURNS(tipping_beam_stand_on, OUT_CARRY) {
    g->c = stand(g, g->x);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static void copy_long(Game *g, uint32_t to, uint32_t from) {
    for (uint32_t i = 0u; i < 3u; i++) {
        put(g, to + i, take(g, from + i));
    }
}

static void shorten(Game *g) {
    put(g, 0x03u, 0x0Fu);
    put(g, 0x04u, 0u);
    put(g, 0x05u, 0u);
    run_cx4(g, 0x25u);
}

static void accumulate(Game *g, uint32_t total, uint32_t step) {
    uint32_t sum = (uint32_t)ram16(g, total) + reg_read16(g, CX4 + step);
    uint16_t high;
    set_ram16(g, total, (uint16_t)sum);
    high = (uint16_t)(ram16(g, total + 2u) + reg_read16(g, CX4 + step + 2u) + (sum >> 16));
    set_ram16(g, total + 2u, high);
}

ROUTINE(place_tipping_beam_pieces) {
    uint16_t at = 0u;
    set_ram8(g, 0x000Eu, (uint8_t)(obj8(g, BEAM_PIECES) * 2u));
    set_ram8(g, 0x000Fu, 0u);
    put(g, 0x00u, obj8(g, BEAM_ANGLE));
    put(g, 0x01u, obj8(g, BEAM_ANGLE + 1u));
    put(g, 0x02u, 0u);
    put(g, 0x03u, 1u);
    put(g, 0x04u, 0u);
    put(g, 0x05u, 0u);
    run_cx4(g, 0x13u);
    for (uint32_t i = 0u; i < 3u; i++) {
        uint8_t part = take(g, 0x06u + i);
        set_ram8(g, BEAM_STEP + i, part);
        put(g, i, part);
    }
    shorten(g);
    copy_long(g, 0x06u, 0x00u);
    for (uint32_t i = 0u; i < 3u; i++) {
        uint8_t part = take(g, 0x09u + i);
        set_ram8(g, SHOT_COUNT + i, part);
        put(g, i, part);
    }
    shorten(g);
    copy_long(g, 0x09u, 0x00u);
    set_ram16(g, 0x0011u, obj16(g, OBJ_X));
    set_ram16(g, 0x0015u, obj16(g, OBJ_Y));
    set_ram8(g, 0x0010u, 0u);
    set_ram8(g, 0x0014u, 0u);
    do {
        uint16_t piece = ram16(g, PIECE_LIST + at);
        g->y = piece;
        accumulate(g, 0x0010u, 0x06u);
        set_ram16(g, (uint16_t)(piece + OBJ_X), ram16(g, 0x0011u));
        accumulate(g, 0x0014u, 0x09u);
        set_ram16(g, (uint16_t)(piece + OBJ_Y), ram16(g, 0x0015u));
        at = (uint16_t)(at + 2u);
    } while (at != ram16(g, 0x000Eu));
    g->x = (uint8_t)at;
    g->y &= 0xFFu;
}

ROUTINE(tipping_beam_check_leave) {
    uint16_t at = 0u;
    uint16_t player = ram16(g, WRAM_PLAYER_X);
    if (player >= ROOM_LEFT && player < ROOM_RIGHT) {
        return;
    }
    set_ram8(g, 0x0000u, obj8(g, BEAM_PIECES));
    do {
        uint16_t piece = ram16(g, PIECE_LIST + at);
        g->y = piece;
        for (uint16_t i = 0u; i < 4u; i++) {
            set_ram8(g, (uint16_t)(piece + i), 0u);
        }
        set_ram8(g, (uint16_t)(piece + 0x0Eu), 0u);
        at = (uint16_t)(at + 2u);
        add_ram8(g, 0x0000u, -1);
    } while (ram8(g, 0x0000u) != 0u);
    g->x = (uint8_t)at;
    remove_and_respawn(g);
}
