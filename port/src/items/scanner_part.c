#include "common.h"

#define SCANNER_HOME_X OBJ_PROBE_X
#define SCANNER_HOME_Y OBJ_TERRAIN_TOUCH
#define SCANNER_OWNER OBJ_WALL_TILE
#define SCANNER_PARTS_LEFT 0x35u

ROUTINE(update_scanner_part) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: scanner_part_start(g); break;
    case 2u: scanner_part_run(g); break;
    case 4u: scanner_part_remove(g); break;
    default: break;
    }
}

ROUTINE(scanner_part_start) {
    uint8_t param = obj8(g, OBJ_PARAM);
    uint8_t index = (uint8_t)(param * 4u);
    if (param < 0x80u) {
        set_obj16(g, OBJ_X, (uint16_t)(obj16(g, SCANNER_HOME_X) + rom16(g, SCANNER_PART_START_DATA + index)));
        set_obj16(g, OBJ_Y, (uint16_t)(obj16(g, SCANNER_HOME_Y) + rom16(g, SCANNER_PART_START_DATA_2 + index)));
        set_obj16(g, OBJ_X_SPEED, rom16(g, SCANNER_PART_START_X_SPEED + index));
        set_obj16(g, OBJ_Y_SPEED, rom16(g, SCANNER_PART_START_Y_SPEED + index));
    } else {
        set_obj16(g, OBJ_X, obj16(g, SCANNER_HOME_X));
        set_obj16(g, OBJ_Y, obj16(g, SCANNER_HOME_Y));
        set_obj16(g, OBJ_X_SPEED, rom16(g, SCANNER_PART_START_X_SPEED_2 + index));
        set_obj16(g, OBJ_Y_SPEED, rom16(g, SCANNER_PART_START_Y_SPEED_2 + index));
    }
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    start_anim(g, (uint8_t)((obj8(g, OBJ_PARAM) & 0x7Fu) + 0x0Bu));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    draw_on_screen(g);
}

static void report_part_done(Game *g) {
    uint16_t owner = obj16(g, SCANNER_OWNER);
    set_slot8(g, owner, SCANNER_PARTS_LEFT, (uint8_t)(slot8(g, owner, SCANNER_PARTS_LEFT) - 1u));
}

static bool is_owner_done(Game *g) {
    return (slot8(g, obj16(g, SCANNER_OWNER), SCANNER_PARTS_LEFT) & 0x80u) != 0u;
}

static void fly_until_off_screen(Game *g) {
    move_object(g);
    uint16_t across = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X) + 0x20u);
    bool gone = across >= 0x140u;
    if (!gone) {
        uint16_t down = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y) + 0x10u);
        gone = down >= 0x100u;
    }
    if (gone) {
        report_part_done(g);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    draw_on_screen(g);
}

ROUTINE(scanner_part_run) {
    uint8_t param = obj8(g, OBJ_PARAM);
    if (param >= 0x80u) {
        if (param >= 0x84u && obj8(g, OBJ_SUB_STATE) == 0u) {
            if (is_owner_done(g)) {
                add_obj8(g, OBJ_SUB_STATE, 1);
            }
            draw_on_screen(g);
        } else {
            fly_until_off_screen(g);
        }
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: scanner_part_gather(g); break;
    case 2u: scanner_part_wait(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(scanner_part_gather) {
    if (obj16(g, OBJ_X) != obj16(g, SCANNER_HOME_X) || obj16(g, OBJ_Y) != obj16(g, SCANNER_HOME_Y)) {
        move_object(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    report_part_done(g);
}

ROUTINE(scanner_part_wait) {
    if (is_owner_done(g)) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(scanner_part_remove) {
    remove_object(g);
}
