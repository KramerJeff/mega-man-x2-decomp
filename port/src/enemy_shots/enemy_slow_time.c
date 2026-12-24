#include "common.h"

#define WAVE_TIMER 0x37u
#define WAVE_SIDE 0x39u
#define WAVE_STEP_TIMER 0x3Au
#define WAVE_TIME 0x3Cu
#define WAVE_HEIGHTS OBJ_ATTR
#define WAVE_BASE OBJ_ANIM_STEP
#define TRAIL_FIRST 0x1D000u
#define TRAIL_SECOND 0x1D200u
#define SETTINGS 0x08DFu
#define WAVE_SETTINGS 0x0962u
#define LINES_SIZE 0x01C0u

static void copy_rom(Game *g, uint32_t from, uint32_t to, uint16_t size) {
    uint16_t i;
    for (i = 0u; i < size; i++) {
        set_ram8(g, to + i, mem8(g, from + i));
    }
}

static void copy_up(Game *g, uint32_t from, uint32_t to, uint16_t size) {
    uint16_t i;
    for (i = 0u; i < size; i++) {
        set_ram8(g, to + i, ram8(g, from + i));
    }
}

static void copy_down(Game *g, uint32_t from, uint32_t to, uint16_t size) {
    uint16_t i;
    for (i = 0u; i < size; i++) {
        set_ram8(g, to - i, ram8(g, from - i));
    }
}

static void settle(Game *g, uint32_t lines, uint32_t data) {
    copy_rom(g, data, WAVE_SETTINGS, 10u);
    copy_up(g, lines ^ 0x200u, lines, LINES_SIZE);
    copy_up(g, lines + 4u, lines, 0xDCu);
    copy_down(g, lines + 0x1BAu, lines + 0x1BEu, 0xDCu);
}

static uint16_t reach_of(Game *g, uint16_t distance) {
    uint16_t level = distance < 4u ? (uint16_t)(distance + 1u) : distance;
    return mem16(g, SLOW_TIME_WAVE_DATA_3 + (uint16_t)(level * 2u));
}

static void ripple_down(Game *g, uint16_t step) {
    int y = 0xDE;
    while (y >= 0) {
        uint32_t heights = 0x10000u + obj16(g, WAVE_HEIGHTS);
        uint16_t distance = (uint16_t)(ram16(g, heights + (uint32_t)y) - step);
        if (distance != 0u) {
            uint16_t at = reach_of(g, distance);
            uint16_t wave;
            while ((wave = mem16(g, SLOW_TIME_WAVE_DATA_3 + at)) != 0u) {
                set_ram16(g, heights + (uint32_t)y, (uint16_t)(wave + step));
                y -= 2;
                if (y < 0) {
                    return;
                }
                at = (uint16_t)(at + 2u);
            }
        }
        y -= 2;
    }
}

static void ripple_up(Game *g, uint16_t step) {
    uint32_t y = 0xE0u;
    while (y < LINES_SIZE) {
        uint32_t heights = 0x10000u + obj16(g, WAVE_HEIGHTS);
        uint16_t distance = (uint16_t)(step - ram16(g, heights + y));
        if (distance != 0u) {
            uint16_t at = reach_of(g, distance);
            uint16_t wave;
            while ((wave = mem16(g, SLOW_TIME_WAVE_DATA_3 + at)) != 0u) {
                set_ram16(g, heights + y, (uint16_t)(step - wave));
                y += 2u;
                if (y >= LINES_SIZE) {
                    return;
                }
                at = (uint16_t)(at + 2u);
            }
        }
        y += 2u;
    }
}

ROUTINE(update_enemy_slow_time) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: enemy_slow_time_start(g); break;
    case 2u: enemy_slow_time_wave(g); break;
    case 4u: enemy_slow_time_end(g); break;
    case 6u: enemy_slow_time_begin(g); break;
    case 8u:
    case 10u:
    case 12u: enemy_slow_time_remove(g); break;
    default: break;
    }
}

ROUTINE(enemy_slow_time_start) {
    set_obj8(g, OBJ_ACTIVE, (uint8_t)(obj8(g, OBJ_ACTIVE) | 0x80u));
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_STATE, 6u);
}

ROUTINE(enemy_slow_time_begin) {
    set_obj8(g, OBJ_STATE, 2u);
    set_ram8(g, WRAM_PAUSE_OFF, (uint8_t)(ram8(g, WRAM_PAUSE_OFF) + 1u));
    copy_rom(g, ENEMY_SLOW_TIME_BEGIN_DATA, SETTINGS, 7u);
    enemy_slow_time_reset_wave(g);
    set_obj16(g, WAVE_TIMER, 0x0010u);
    set_obj16(g, WAVE_STEP_TIMER, 0x0020u);
    set_obj8(g, WAVE_TIME, 0xB4u);
    enemy_slow_time_wave(g);
}

ROUTINE(enemy_slow_time_wave) {
    uint16_t camera;
    uint32_t mark;
    bool second = (obj8(g, WAVE_SIDE) & 1u) != 0u;
    if (!second) {
        settle(g, TRAIL_FIRST, ENEMY_SLOW_TIME_WAVE_DATA);
    } else {
        settle(g, TRAIL_SECOND, ENEMY_SLOW_TIME_WAVE_DATA_2);
    }
    camera = ram16(g, WRAM_CAMERA_Y);
    mark = second ? TRAIL_SECOND + 0xDCu : TRAIL_FIRST + 0xDCu;
    set_ram16(g, mark, camera);
    set_ram16(g, mark + 2u, camera);
    set_ram16(g, mark + 4u, camera);
    set_ram16(g, mark + 6u, camera);
    set_obj16(g, WAVE_HEIGHTS, second ? 0xD200u : 0xD000u);
    set_obj16(g, WAVE_STEP_TIMER, (uint16_t)(obj16(g, WAVE_STEP_TIMER) - 1u));
    if (obj16(g, WAVE_STEP_TIMER) == 0u) {
        uint16_t step = ram16(g, WRAM_CAMERA_Y);
        set_obj16(g, WAVE_STEP_TIMER, 0x0010u);
        set_obj16(g, WAVE_BASE, step);
        ripple_down(g, step);
        ripple_up(g, step);
    }
    set_obj16(g, WAVE_TIMER, (uint16_t)(obj16(g, WAVE_TIMER) - 1u));
    if (obj16(g, WAVE_TIMER) == 0u) {
        set_obj16(g, WAVE_TIMER, 0x0010u);
        camera = ram16(g, WRAM_CAMERA_Y);
        mark = (obj8(g, WAVE_SIDE) & 1u) != 0u ? TRAIL_SECOND : TRAIL_FIRST;
        set_ram16(g, mark + 0xDEu, (uint16_t)(camera + 1u));
        set_ram16(g, mark + 0xE0u, (uint16_t)(camera - 1u));
    }
    set_obj8(g, WAVE_SIDE, obj8(g, WAVE_SIDE) ^ 1u);
    add_obj8(g, WAVE_TIME, -1);
    if (obj8(g, WAVE_TIME) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_ram8(g, WRAM_HDMA_CHANNELS + 14u, 0u);
        set_ram8(g, WRAM_PAUSE_OFF, (uint8_t)(ram8(g, WRAM_PAUSE_OFF) - 1u));
    }
}

ROUTINE(enemy_slow_time_end) {
    set_obj8(g, OBJ_STATE, 0x0Cu);
}

ROUTINE(enemy_slow_time_remove) {
    remove_enemy(g);
}

ROUTINE(enemy_slow_time_reset_wave) {
    uint16_t camera = ram16(g, WRAM_CAMERA_Y);
    int x;
    for (x = 0x1BE; x >= 0; x -= 2) {
        set_ram16(g, TRAIL_FIRST + (uint32_t)x, camera);
        set_ram16(g, TRAIL_SECOND + (uint32_t)x, camera);
    }
    g->a = camera;
    g->x = 0xFFFEu;
}
