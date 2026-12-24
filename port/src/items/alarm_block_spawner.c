#include "common.h"

#define SPAWNER_BLOCKS OBJ_DAMAGE
#define SPAWNER_FALL_SPEED OBJ_FLOOR_SNAP_OFF
#define SPAWNER_LAST_ALARM OBJ_X_ACCEL
#define SPAWNER_COLUMNS OBJ_HEALTH
#define BLOCK_SPAWNER 0x33u
#define BLOCK_FALL_SPEED 0x36u
#define COLUMN_HEIGHTS (WRAM_BOSS_VARS + 64u)
#define COLUMN_BUSY (WRAM_BOSS_VARS + 102u)
#define ALARM_LEVEL (WRAM_SCENE_VARS + 4u)

ROUTINE(update_alarm_block_spawner) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: alarm_block_spawner_start(g); break;
    case 2u: alarm_block_spawner_run(g); break;
    default: break;
    }
}

ROUTINE(alarm_block_spawner_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, SPAWNER_BLOCKS, 0u);
    set_obj8(g, SPAWNER_FALL_SPEED, 0u);
    set_obj8(g, SPAWNER_LAST_ALARM, 0u);
    for (uint32_t i = 0u; i < 0x4Cu; i++) {
        set_ram8(g, COLUMN_HEIGHTS + i, 0u);
    }
    alarm_block_spawner_run(g);
}

static void pick_columns(Game *g) {
    uint8_t count = 0u;
    while (count != 6u) {
        uint8_t column = random8(g) & 0x0Fu;
        bool taken = false;
        for (uint8_t i = 0u; (int8_t)(i - count) < 0 && !taken; i++) {
            taken = obj8(g, SPAWNER_COLUMNS + i) == column;
        }
        if (!taken) {
            set_obj8(g, SPAWNER_COLUMNS + count, column);
            count++;
        }
    }
}

ROUTINE(alarm_block_spawner_run) {
    uint8_t alarm = ram8(g, ALARM_LEVEL);
    if (alarm != 0u && alarm != obj8(g, SPAWNER_LAST_ALARM)) {
        add_obj8(g, SPAWNER_FALL_SPEED, 1);
        if (obj8(g, SPAWNER_FALL_SPEED) == 5u) {
            add_obj8(g, SPAWNER_FALL_SPEED, -1);
        }
    }
    uint16_t player = ram16(g, WRAM_PLAYER_X);
    if (!is_below(player, 0x1018u)) {
        if (!is_below(player, 0x14D8u)) {
            remove_object(g);
            return;
        }
        pick_columns(g);
        spawn_alarm_blocks(g);
    }
    set_obj8(g, SPAWNER_LAST_ALARM, ram8(g, ALARM_LEVEL));
}

static void try_spawn_block(Game *g) {
    find_enemy_slot(g);
    if (!g->z) {
        return;
    }
    uint16_t slot = g->x;
    set_slot16(g, slot, BLOCK_SPAWNER, g->dp);
    uint8_t column = obj8(g, SPAWNER_COLUMNS + obj8(g, SPAWNER_BLOCKS));
    uint16_t x = (uint16_t)(((uint16_t)((column << 5) + ram16(g, WRAM_CAMERA_X)) & 0xFFE0u) - 0x80u);
    if (is_below(x, 0x1040u) || !is_below(x, 0x14C1u)) {
        return;
    }
    x = (uint16_t)(x + 0x10u);
    set_slot16(g, slot, OBJ_X, x);
    set_slot16(g, slot, OBJ_Y, (uint16_t)((ram16(g, WRAM_CAMERA_Y) - 0x40u) & 0xFFE0u));
    uint16_t number = (uint16_t)((uint16_t)(x - 0x1030u) >> 5);
    if (ram8(g, COLUMN_BUSY + number) != 0u) {
        return;
    }
    if ((int8_t)(ram8(g, COLUMN_HEIGHTS + number) - rom8(g, ALARM_BLOCK_LAND_DATA + number)) >= 0) {
        return;
    }
    set_ram8(g, COLUMN_BUSY + number, 1u);
    set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
    set_slot8(g, slot, OBJ_TYPE, 0x41u);
    set_slot8(g, slot, BLOCK_FALL_SPEED, obj8(g, SPAWNER_FALL_SPEED));
    add_obj8(g, SPAWNER_BLOCKS, 1);
}

ROUTINE(spawn_alarm_blocks) {
    uint8_t left = (uint8_t)(6u - obj8(g, SPAWNER_BLOCKS));
    if (left == 0u) {
        return;
    }
    do {
        try_spawn_block(g);
        left--;
    } while (left != 0u);
}
