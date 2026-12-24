#include "common.h"

#define OBJ_EDGE_TIMER 0x37u
#define OBJ_BUFFER 0x39u
#define OBJ_WAVE_TIMER 0x3Au
#define OBJ_TIMER 0x3Cu
#define SLOW_TIME_TYPE 0x10u
#define SCENE_HELD 0x40u
#define ALL_FROZEN 0x0101u
#define WAVE_BANK 0x10000u
#define WAVE_A 0xC640u
#define WAVE_B 0xC840u
#define WAVE_LINES 0x01C0u
#define BEGIN_TARGET 0x08D1u
#define WAVE_TARGET 0x0952u

ROUTINE(check_slow_time_type) {
    g->z = obj8(g, OBJ_TYPE) == SLOW_TIME_TYPE;
}

ROUTINE(slow_time_reset_wave) {
    uint16_t camera = ram16(g, WRAM_CAMERA_Y);
    for (uint32_t x = 0u; x < WAVE_LINES; x += 2u) {
        set_ram16(g, WAVE_BANK + WAVE_A + x, camera);
        set_ram16(g, WAVE_BANK + WAVE_B + x, camera);
    }
    g->a = camera;
    g->x = 0xFFFEu;
}

ROUTINE(slow_time_start) {
    set_obj8(g, OBJ_ACTIVE, (uint8_t)(obj8(g, OBJ_ACTIVE) | 0x80u));
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_VISIBLE, 0u);
    set_obj8(g, OBJ_STATE, 6u);
    set_obj8(g, OBJ_INVULNERABLE, 6u);
}

static void copy_rom(Game *g, uint32_t from, uint32_t to, uint32_t length) {
    for (uint32_t i = 0u; i < length; i++) {
        set_ram8(g, to + i, rom8(g, from + i));
    }
}

static void copy_up(Game *g, uint32_t from, uint32_t to, uint32_t length) {
    for (uint32_t i = 0u; i < length; i++) {
        set_ram8(g, WAVE_BANK + to + i, ram8(g, WAVE_BANK + from + i));
    }
}

static void copy_down(Game *g, uint32_t from, uint32_t to, uint32_t length) {
    for (uint32_t i = 0u; i < length; i++) {
        set_ram8(g, WAVE_BANK + to - i, ram8(g, WAVE_BANK + from - i));
    }
}

static void build_wave(Game *g, uint32_t data, uint16_t from, uint16_t to) {
    copy_rom(g, data, WAVE_TARGET, 0x000Au);
    copy_up(g, from, to, WAVE_LINES);
    copy_up(g, to + 4u, to, 0x00DCu);
    copy_down(g, to + 0x01BAu, to + 0x01BEu, 0x00DCu);
    uint16_t camera = ram16(g, WRAM_CAMERA_Y);
    for (uint32_t line = 0x00DCu; line <= 0x00E2u; line += 2u) {
        set_ram16(g, WAVE_BANK + to + line, camera);
    }
    set_obj16(g, OBJ_ATTR, to);
}

static uint16_t wave_path(const Game *g, uint16_t distance) {
    uint16_t step = distance < 4u ? (uint16_t)(distance + 1u) : distance;
    return rom16(g, SLOW_TIME_WAVE_DATA_3 + (uint16_t)(step * 2u));
}

static void ripple(Game *g) {
    uint16_t camera = ram16(g, WRAM_CAMERA_Y);
    set_obj16(g, OBJ_ANIM_STEP, camera);
    uint32_t wave = WAVE_BANK + obj16(g, OBJ_ATTR);
    uint16_t line = 0x00DEu;
    while (line < 0x8000u) {
        uint16_t distance = (uint16_t)(ram16(g, wave + line) - camera);
        if (distance == 0u) {
            line = (uint16_t)(line - 2u);
            continue;
        }
        uint16_t path = wave_path(g, distance);
        for (;;) {
            uint16_t offset = rom16(g, SLOW_TIME_WAVE_DATA_3 + path);
            if (offset == 0u) {
                line = (uint16_t)(line - 2u);
                break;
            }
            set_ram16(g, wave + line, (uint16_t)(offset + camera));
            line = (uint16_t)(line - 2u);
            if (line >= 0x8000u) {
                break;
            }
            path = (uint16_t)(path + 2u);
        }
    }
    line = 0x00E0u;
    bool done = false;
    while (!done) {
        uint16_t distance = (uint16_t)(camera - ram16(g, wave + line));
        if (distance != 0u) {
            uint16_t path = wave_path(g, distance);
            for (;;) {
                uint16_t offset = rom16(g, SLOW_TIME_WAVE_DATA_3 + path);
                if (offset == 0u) {
                    break;
                }
                set_ram16(g, wave + line, (uint16_t)(camera - offset));
                line = (uint16_t)(line + 2u);
                if ((uint16_t)(line - WAVE_LINES) < 0x8000u) {
                    done = true;
                    break;
                }
                path = (uint16_t)(path + 2u);
            }
        }
        if (!done) {
            line = (uint16_t)(line + 2u);
            done = (uint16_t)(line - WAVE_LINES) < 0x8000u;
        }
    }
}

static void thaw(Game *g) {
    set_ram16(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram16(g, WRAM_FREEZE_ENEMIES, 0u);
    set_ram16(g, WRAM_FREEZE_EFFECTS, 0u);
    set_ram16(g, WRAM_FREEZE_SMALL_OBJECTS, 0u);
}

ROUTINE(slow_time_wave) {
    bool second = (obj8(g, OBJ_BUFFER) & 1u) != 0u;
    if (second) {
        build_wave(g, SLOW_TIME_WAVE_DATA_2, WAVE_A, WAVE_B);
    } else {
        build_wave(g, SLOW_TIME_WAVE_DATA, WAVE_B, WAVE_A);
    }
    set_obj16(g, OBJ_WAVE_TIMER, (uint16_t)(obj16(g, OBJ_WAVE_TIMER) - 1u));
    if (obj16(g, OBJ_WAVE_TIMER) == 0u) {
        set_obj16(g, OBJ_WAVE_TIMER, 0x0010u);
        ripple(g);
    }
    set_obj16(g, OBJ_EDGE_TIMER, (uint16_t)(obj16(g, OBJ_EDGE_TIMER) - 1u));
    if (obj16(g, OBJ_EDGE_TIMER) == 0u) {
        set_obj16(g, OBJ_EDGE_TIMER, 0x0010u);
        uint16_t camera = ram16(g, WRAM_CAMERA_Y);
        uint32_t edge = WAVE_BANK + ((obj8(g, OBJ_BUFFER) & 1u) != 0u ? WAVE_B : WAVE_A) + 0x00DEu;
        set_ram16(g, edge, (uint16_t)(camera + 1u));
        set_ram16(g, edge + 2u, (uint16_t)(camera - 1u));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_BUFFER, obj8(g, OBJ_BUFFER) ^ 1u);
    add_obj8(g, OBJ_TIMER, -1);
    if (obj8(g, OBJ_TIMER) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_ram8(g, WRAM_HDMA_CHANNELS, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    check_slow_time_type(g);
    if (!g->z) {
        return;
    }
    set_obj8(g, OBJ_TIMER, 0xF0u);
    set_ram8(g, WRAM_SLOW_TIME, 0x80u);
    set_ram8(g, WRAM_SLOW_TIME_MASK, 1u);
    player_resume(g);
    thaw(g);
}

ROUTINE(slow_time_begin) {
    set_obj8(g, OBJ_STATE, 2u);
    set_ram8(g, WRAM_PAUSE_OFF, 2u);
    check_slow_time_type(g);
    if (g->z) {
        add_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1);
        add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, (uint8_t)(ram8(g, WRAM_PLAYER_SCENE_FLAGS) | SCENE_HELD));
        player_hold_for_scene(g);
        set_ram16(g, WRAM_FREEZE_SHOTS, ALL_FROZEN);
        set_ram16(g, WRAM_FREEZE_ENEMIES, ALL_FROZEN);
        set_ram16(g, WRAM_FREEZE_EFFECTS, ALL_FROZEN);
        set_ram16(g, WRAM_FREEZE_SMALL_OBJECTS, ALL_FROZEN);
    }
    copy_rom(g, SLOW_TIME_BEGIN_DATA, BEGIN_TARGET, 0x0007u);
    slow_time_reset_wave(g);
    set_obj16(g, OBJ_EDGE_TIMER, 0x0010u);
    set_obj16(g, OBJ_WAVE_TIMER, 0x0020u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, OBJ_TIMER, 0xB4u);
    slow_time_wave(g);
}

ROUTINE(slow_time_hold) {
    check_slow_time_type(g);
    if (g->z) {
        if ((obj8(g, OBJ_TIMER) & 0x3Fu) == 0u) {
            play_sound_centred(g, 0x45u);
        }
        add_obj8(g, OBJ_TIMER, -1);
        if (obj8(g, OBJ_TIMER) != 0u) {
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 0x0Cu);
}

ROUTINE(slow_time_end) {
    check_slow_time_type(g);
    if (g->z) {
        set_ram8(g, WRAM_SLOW_TIME, 0u);
        add_ram8(g, WRAM_WEAPON_SWITCH_OFF, -1);
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, (uint8_t)(ram8(g, WRAM_PLAYER_SCENE_FLAGS) & ~SCENE_HELD));
        add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    }
    remove_enemy(g);
}

ROUTINE(update_slow_time) {
    if (ram8(g, WRAM_STAGE_END) != 0u) {
        set_ram8(g, WRAM_SLOW_TIME, 0u);
        remove_enemy(g);
        return;
    }
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: slow_time_start(g); break;
    case 0x02u: slow_time_wave(g); break;
    case 0x04u: slow_time_hold(g); break;
    case 0x06u: slow_time_begin(g); break;
    case 0x08u:
    case 0x0Au:
    case 0x0Cu: slow_time_end(g); break;
    default: break;
    }
}
