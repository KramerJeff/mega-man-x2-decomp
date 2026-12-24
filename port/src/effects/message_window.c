#include "common.h"

#define BGMODE_REGISTER 0x2105u
#define W12SEL_REGISTER 0x2123u
#define WH0_REGISTER 0x2126u
#define WH1_REGISTER 0x2127u
#define WBGLOG_REGISTER 0x212Au
#define WOBJLOG_REGISTER 0x212Bu
#define TMW_REGISTER 0x212Eu
#define COLDATA_REGISTER 0x2132u

#define OPEN_WIDTH OBJ_X_SPEED
#define OPEN_HEIGHT (OBJ_X_SPEED + 1u)
#define LINE_TABLE 0x0952u
#define LINE_TABLE_START 0x0902u
#define SAVED_COLOURS 0x1BC00u
#define SAVED_MAIN_LAYERS 0x1CD4Bu
#define CHANGED 0x0000u

static void set_bits(Game *g, uint32_t at, uint8_t bits) {
    set_ram8(g, at, (uint8_t)(ram8(g, at) | bits));
}

static void clear_bits(Game *g, uint32_t at, uint8_t bits) {
    set_ram8(g, at, (uint8_t)(ram8(g, at) & ~bits));
}

ROUTINE(message_window_check_scene) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    g->z = stage == 0u || (stage == 5u && ram8(g, WRAM_CHECKPOINT) == 6u);
}

ROUTINE(message_window_check_stage_5_scene) {
    g->z = ram8(g, WRAM_STAGE) == 5u && ram8(g, WRAM_CHECKPOINT) == 6u;
}

ROUTINE(message_window_split_line) {
    set_ram8(g, LINE_TABLE + g->x, 0x7Fu);
    set_ram8(g, LINE_TABLE + 1u + g->x, ram8(g, CHANGED));
    g->x = (uint8_t)(g->x + 2u);
    set_a8(g, (uint8_t)(g->a - 0x7Fu));
}

static uint8_t split_long(Game *g, uint8_t lines) {
    if (lines < 0x80u) {
        return lines;
    }
    set_a8(g, lines);
    message_window_split_line(g);
    return (uint8_t)g->a;
}

static void put_line(Game *g, uint8_t lines, uint8_t edge) {
    set_ram8(g, LINE_TABLE + g->x, lines);
    set_ram8(g, LINE_TABLE + 1u + g->x, edge);
    g->x = (uint8_t)(g->x + 2u);
}

static void window_side(Game *g, bool right) {
    uint8_t height = obj8(g, OPEN_HEIGHT);
    uint8_t outside = right ? 0x00u : 0xFFu;
    uint8_t lines[3];
    lines[0] = (uint8_t)(obj8(g, OBJ_X) - height);
    lines[1] = (uint8_t)(height * 2u);
    lines[2] = (uint8_t)(0xE0u - obj8(g, OBJ_X) - height);
    for (int part = 0; part < 3; part++) {
        uint8_t count = lines[part];
        if (count >= 0x80u) {
            if (!right) {
                g->y = 0xFFu;
                set_ram8(g, CHANGED, 0xFFu);
            } else {
                set_ram8(g, CHANGED, 0u);
            }
            count = split_long(g, count);
        }
        uint8_t edge = outside;
        if (part == 1 && !right) {
            edge = (uint8_t)(obj8(g, OBJ_X_SUB) - obj8(g, OPEN_WIDTH));
            if (edge & 0x80u) {
                edge = 0u;
            }
        } else if (part == 1) {
            edge = (uint8_t)(obj8(g, OBJ_X_SUB) + obj8(g, OPEN_WIDTH));
            if (!(edge & 0x80u)) {
                edge = 0xFFu;
            }
        }
        put_line(g, count, edge);
    }
    set_ram8(g, LINE_TABLE + g->x, 0u);
}

ROUTINE(message_window_build_lines) {
    g->x = 0u;
    window_side(g, false);
    g->x = (uint8_t)(g->x + 1u);
    set_ram16(g, WRAM_HDMA_CHANNELS + 10u, (uint16_t)(g->x + LINE_TABLE_START));
    window_side(g, true);
}

ROUTINE(message_window_start_upload) {
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    g->y = 0x0Eu;
    queue_uploads_long(g);
}

ROUTINE(message_window_start_save_palette) {
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_bits(g, WRAM_TILEMAP_DIRTY, 4u);
    for (uint32_t i = 0; i < 0x20u; i++) {
        set_ram8(g, SAVED_COLOURS + i, ram8(g, WRAM_PALETTE + i));
    }
    g->x = 0x20u;
    g->y = 0x20u;
}

ROUTINE(message_window_start_show) {
    add_obj8(g, OBJ_STATE, 1);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    if (ram8(g, WRAM_MESSAGE_STATE) & 1u) {
        for (int i = 6; i >= 0; i -= 2) {
            uint16_t colour = mem16(g, MESSAGE_WINDOW_START_SHOW_PALETTE + (uint32_t)i);
            set_ram16(g, WRAM_PALETTE + (uint32_t)i, colour);
        }
        g->x = 0xFEu;
        add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    } else {
        g->y = 0x011Cu;
        load_palette_set(g);
        narrow_index(g);
    }
    reg_write8(g, BGMODE_REGISTER, 1u);
    save_window_settings(g);
    set_bits(g, WRAM_MAIN_LAYERS, 4u);
    set_ram8(g, WRAM_WINDOW_BG12, 0x22u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 2u);
    reg_write8(g, WBGLOG_REGISTER, 0u);
    set_ram8(g, 0x1FAAu, 0u);
    reg_write8(g, WOBJLOG_REGISTER, 0u);
    set_ram8(g, 0x1FABu, 0u);
    reg_write8(g, WH0_REGISTER, 0xFFu);
    reg_write8(g, WH1_REGISTER, 0u);
    reg_write8(g, TMW_REGISTER, 0x13u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0x13u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0x80u);
    set_ram8(g, WRAM_COLOUR_MATH, 0xA0u);
    set_ram8(g, WRAM_FIXED_RED, 0x3Fu);
    set_ram8(g, WRAM_FIXED_GREEN, 0x5Fu);
    set_ram8(g, WRAM_FIXED_BLUE, 0x9Fu);
    message_window_check_scene(g);
    if (g->z) {
        set_obj8(g, OPEN_WIDTH, obj8(g, OBJ_Y_SUB));
        set_obj8(g, OPEN_HEIGHT, obj8(g, OBJ_Y));
    } else {
        set_obj8(g, OPEN_WIDTH, 0u);
        set_obj8(g, OPEN_HEIGHT, 0u);
    }
    clear_shots(g);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0x7Fu);
    for (uint32_t i = 0; i < 0x0Eu; i++) {
        set_ram8(g, 0x08D1u + i, table8(g, MESSAGE_WINDOW_START_SHOW_DATA, (uint16_t)i));
    }
    g->x = (uint8_t)(MESSAGE_WINDOW_START_SHOW_DATA + 0x0Eu);
    g->y = 0xDFu;
    message_window_build_lines(g);
}

static void open_side(Game *g, uint32_t target, uint32_t size) {
    if (obj8(g, target) != obj8(g, size)) {
        add_ram8(g, CHANGED, 1);
        add_obj8(g, size, 1);
    }
}

ROUTINE(message_window_open) {
    set_ram8(g, CHANGED, 0u);
    open_side(g, OBJ_Y_SUB, OPEN_WIDTH);
    open_side(g, OBJ_Y, OPEN_HEIGHT);
    if (ram8(g, CHANGED) == 0u) {
        set_a8(g, obj8(g, OBJ_X + 1u));
        start_message(g);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    message_window_build_lines(g);
}

ROUTINE(message_window_wait) {
    if (ram8(g, WRAM_MESSAGE_RUNNING) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

static void close_side(Game *g, uint32_t size) {
    if (obj8(g, size) != 0u) {
        add_ram8(g, CHANGED, 1);
        add_obj8(g, size, -1);
    }
}

static void finish_closing(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 6u);
    clear_bits(g, WRAM_MESSAGE_STATE, 0x80u);
    reg_write8(g, BGMODE_REGISTER, 9u);
    message_window_check_stage_5_scene(g);
    if (g->z) {
        return;
    }
    set_bits(g, WRAM_TILEMAP_DIRTY, 4u);
    message_window_check_scene(g);
    if (g->z) {
        return;
    }
    reg_write8(g, W12SEL_REGISTER, 0u);
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    reg_write8(g, COLDATA_REGISTER, 0xE0u);
    set_ram8(g, WRAM_FIXED_RED, 0x20u);
    set_ram8(g, WRAM_FIXED_GREEN, 0x40u);
    set_ram8(g, WRAM_FIXED_BLUE, 0x80u);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 7u, 0u);
}

ROUTINE(message_window_close) {
    message_window_check_scene(g);
    if (!g->z) {
        set_ram8(g, CHANGED, 0u);
        close_side(g, OPEN_WIDTH);
        close_side(g, OPEN_HEIGHT);
        if (ram8(g, CHANGED) != 1u) {
            message_window_build_lines(g);
            return;
        }
    }
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) == 0u) {
        finish_closing(g);
    }
}

ROUTINE(message_window_remove) {
    message_window_check_scene(g);
    if (!g->z) {
        clear_bits(g, WRAM_MAIN_LAYERS, 4u);
        set_ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS, 0u);
        for (uint32_t i = 0; i < 0x20u; i++) {
            set_ram8(g, WRAM_PALETTE + i, ram8(g, SAVED_COLOURS + i));
        }
        g->x = 0x20u;
        g->y = 0x20u;
        add_ram8(g, WRAM_PALETTE_DIRTY, 1);
        load_window_settings(g);
    }
    remove_object(g);
}

ROUTINE(update_message_window) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        g->x = obj8(g, OBJ_SUB_STATE);
        switch (g->x) {
        case 0u: message_window_start_upload(g); break;
        case 2u: message_window_start_save_palette(g); break;
        case 4u: message_window_start_show(g); break;
        default: break;
        }
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: message_window_open(g); break;
    case 2u: message_window_wait(g); break;
    case 4u: message_window_close(g); break;
    case 6u: message_window_remove(g); break;
    default: break;
    }
}

ROUTINE(open_message_window_at) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        count_slot(g, slot, 0x2Au);
        set_ram8(g, WRAM_PAUSE_OFF, 0x2Au);
        set_ram8(g, SAVED_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS));
        clear_bits(g, WRAM_MAIN_LAYERS, 4u);
        set_bits(g, WRAM_MESSAGE_STATE, 0x80u);
        set_slot8(g, slot, OBJ_X_SUB, ram8(g, 0x0000u));
        set_slot8(g, slot, OBJ_X, ram8(g, 0x0002u));
        set_slot8(g, slot, OBJ_Y_SUB, ram8(g, 0x0004u));
        set_slot8(g, slot, OBJ_Y, ram8(g, 0x0006u));
        set_slot8(g, slot, OBJ_X + 1u, ram8(g, 0x0008u));
    }
    narrow_index(g);
    clear_bits(g, WRAM_MESSAGE_STATE, 1u);
}

ROUTINE(open_message_window) {
    set_ram8(g, 0x0008u, (uint8_t)g->a);
    set_ram8(g, 0x0000u, 0x80u);
    set_ram8(g, 0x0002u, 0x50u);
    set_ram8(g, 0x0004u, 0x58u);
    set_ram8(g, 0x0006u, 0x30u);
    open_message_window_at(g);
}
