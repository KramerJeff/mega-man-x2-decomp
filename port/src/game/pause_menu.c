#include "common.h"

#define PAUSE_PAGE 0x1ED8u
#define MODE 0x01u
#define STEP 0x02u
#define SUB_STEP 0x03u
#define SAVED_CAMERA_X 0x05u
#define SAVED_CAMERA_Y 0x08u
#define SELECTED 0x0Au
#define SAVED_BRIGHTNESS 0x14u
#define SAVED_MAIN 0x15u
#define SAVED_SUB 0x16u
#define SAVED_WINDOW_BG12 0x19u
#define SAVED_WINDOW_BG34 0x1Au
#define SAVED_WINDOW_OBJ 0x1Bu
#define SAVED_COLOUR_SELECT 0x1Cu
#define SAVED_COLOUR_MATH 0x1Du
#define SAVED_BG_MODE 0x1Eu
#define SAVED_FIXED_RED 0x1Fu
#define SAVED_FIXED_GREEN 0x20u
#define SAVED_FIXED_BLUE 0x21u
#define SAVED_PLAYER_VISIBLE 0x22u
#define SAVED_VISIBLE_1 0x23u
#define SAVED_VISIBLE_2 0x24u
#define SAVED_VISIBLE_3 0x25u
#define SAVED_NMI_MODE 0x26u
#define EXITING 0x27u
#define LAST_WEAPON_ROW 0x28u
#define FILL_TIMER 0x2Au
#define FILL_LEFT 0x2Bu
#define FILL_TANK 0x2Cu
#define FILL_DOUBLE 0x2Du
#define HIGHLIGHT_FRAME 0x2Eu
#define SAVED_MOSAIC 0x2Fu
#define BUSY 0x34u
#define OLD_WEAPON 0x35u

#define PRESSED (WRAM_PLAYER_PAD_PRESSED + 1u)
#define SAVED_PALETTE 0x1BC00u
#define SAVED_HDMA 0x1B600u
#define SAVED_HDMA_TABLE 0x1B680u
#define SAVED_DRAW_STATE 0x1C840u
#define HIGHLIGHT_1 0x1C640u
#define HIGHLIGHT_2 0x1C740u
#define ROM_BANK 0x060000u

#define INIDISP_ADDRESS 0x2100u
#define VMAIN_ADDRESS 0x2115u
#define VMADDL_ADDRESS 0x2116u
#define VMADDH_ADDRESS 0x2117u
#define VMDATAL_ADDRESS 0x2118u
#define VMDATAH_ADDRESS 0x2119u
#define VMDATAHREAD_ADDRESS 0x213Au
#define MDMAEN_ADDRESS 0x420Bu
#define HDMAEN_ADDRESS 0x420Cu
#define DMAP0_ADDRESS 0x4300u
#define BBAD0_ADDRESS 0x4301u
#define A1T0L_ADDRESS 0x4302u
#define A1B0_ADDRESS 0x4304u
#define DAS0L_ADDRESS 0x4305u

static void copy_ram(Game *g, uint32_t to, uint32_t from, uint32_t size) {
    uint32_t i;
    for (i = 0u; i < size; i++) {
        set_ram8(g, to + i, ram8(g, from + i));
    }
}

static void menu_sound(Game *g, uint8_t number) {
    set_a8(g, number);
    sound_queue_centred_long(g);
}

static void set_field(Game *g, uint32_t field, uint8_t value) {
    set_a8(g, value);
    set_obj8(g, field, value);
}

static void set_bars(Game *g, uint8_t state) {
    set_a8(g, state);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, state);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, state);
}

ROUTINE(open_pause_menu) {
    unsigned i;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    for (i = 1u; i < 4u; i++) {
        set_ram8(g, WRAM_PAUSE_MENU + i, 0u);
    }
}

ROUTINE(run_pause_menu) {
    uint16_t page = g->dp;
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->dp = PAUSE_PAGE;
    g->x = obj8(g, MODE);
    switch (g->x) {
    case 0u: pause_menu_open(g); break;
    case 2u: pause_menu_choose(g); break;
    case 4u: pause_menu_close(g); break;
    default: break;
    }
    g->dp = page;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
    draw_sprites(g);
}

ROUTINE(pause_menu_open) {
    g->x = obj8(g, STEP);
    switch (g->x) {
    case 0u: pause_menu_load(g); break;
    case 2u: pause_menu_fade_in(g); break;
    default: break;
    }
}

ROUTINE(pause_menu_load) {
    unsigned i;
    copy_ram(g, SAVED_PALETTE, WRAM_PALETTE, 0x200u);
    set_obj16(g, EXITING, 0u);
    set_obj16(g, SAVED_CAMERA_X, ram16(g, WRAM_CAMERA_X));
    set_obj16(g, SAVED_CAMERA_Y, ram16(g, WRAM_CAMERA_Y));
    set_ram16(g, WRAM_CAMERA_X, 0u);
    set_ram16(g, WRAM_CAMERA_Y, 0u);
    set_ram16(g, WRAM_BG1_X, 0u);
    set_ram16(g, WRAM_BG2_X, 0u);
    set_ram16(g, WRAM_BG1_Y, 6u);
    set_ram16(g, WRAM_BG2_Y, 6u);
    g->a = 6u;
    g->x = 0xFEu;
    g->y = 0x00u;
    save_hdma(g);
    save_display(g);
    set_bars(g, 4u);
    set_a8(g, 6u);
    set_ram8(g, WRAM_BOSS_BAR_STATE, 6u);
    load_pause_graphics(g);
    set_a8(g, ram8(g, WRAM_PLAYER_WEAPON));
    set_obj8(g, SELECTED, (uint8_t)g->a);
    set_obj8(g, OLD_WEAPON, (uint8_t)g->a);
    set_obj8(g, BUSY, 0u);
    set_obj8(g, HIGHLIGHT_FRAME, 0u);
    start_menu_highlight(g);
    update_menu_highlight(g);
    for (i = 0u; i < 7u; i++) {
        set_ram8(g, 0x08D1u + i, rom8(g, PAUSE_MENU_LOAD_DATA + i));
    }
    copy_ram(g, SAVED_DRAW_STATE, 0x1818u, 0xE0u);
    g->y = 0x14u;
    queue_uploads_long(g);
    for (i = 0u; i < 7u; i++) {
        set_ram8(g, 0x1819u + i * 0x20u, 0u);
    }
    set_field(g, STEP, 2u);
    draw_pause_parts(g);
}

ROUTINE(pause_menu_fade_in) {
    uint16_t page = g->dp;
    g->dp = 0u;
    g->x = 1u;
    g->y = 2u;
    fade_in_step(g);
    g->dp = page;
    set_field(g, MODE, 2u);
    set_obj8(g, STEP, 0u);
    set_obj8(g, SUB_STEP, 0u);
    draw_pause_parts(g);
}

ROUTINE(pause_menu_choose) {
    draw_pause_parts(g);
    set_a8(g, obj8(g, BUSY));
    if ((uint8_t)g->a == 0u) {
        set_a8(g, ram8(g, PRESSED));
        if ((g->a & 0x10u) != 0u) {
            set_a8(g, obj8(g, STEP));
            if ((uint8_t)g->a == 4u) {
                uint16_t page;
                check_exit_allowed(g);
                if (g->z) {
                    return;
                }
                set_obj8(g, EXITING, (uint8_t)(obj8(g, EXITING) + 1u));
                menu_sound(g, 0x1Du);
                page = g->dp;
                g->dp = 0u;
                wait_frames(g, 0x3Cu);
                g->dp = page;
            }
            set_field(g, MODE, 4u);
            return;
        }
    }
    g->x = obj8(g, STEP);
    switch (g->x) {
    case 0u: pause_menu_weapons(g); break;
    case 2u: pause_menu_sub_tanks(g); break;
    case 4u: pause_menu_exit(g); break;
    default: break;
    }
}

static void select_row(Game *g, uint8_t row, uint8_t step) {
    set_obj8(g, SELECTED, row);
    set_field(g, STEP, step);
    set_obj8(g, SUB_STEP, 0u);
}

static bool weapon_row(Game *g, uint8_t row) {
    return row == 0u || (ram8(g, WRAM_SUB_TANKS + 3u + row) & 0x40u) != 0u;
}

static void leave_weapons(Game *g, uint8_t row, uint8_t next, uint8_t step) {
    set_obj8(g, LAST_WEAPON_ROW, row);
    g->x = next;
    select_row(g, next, step);
    menu_sound(g, 0x1Cu);
}

ROUTINE(pause_menu_weapons) {
    uint8_t row = obj8(g, SELECTED);
    uint8_t pad = ram8(g, PRESSED);
    g->x = row;
    set_a8(g, pad);
    if ((pad & 0x0Cu) != 0u) {
        bool found = false;
        for (;;) {
            if ((pad & 0x04u) != 0u) {
                row = (uint8_t)(row + 2u);
                if (row == 0x16u) {
                    row = 0u;
                }
            } else {
                row = (uint8_t)(row - 2u);
                if ((row & 0x80u) != 0u) {
                    row = 0x14u;
                }
            }
            if (row == obj8(g, SELECTED)) {
                break;
            }
            if (weapon_row(g, row)) {
                found = true;
                break;
            }
        }
        g->x = row;
        if (found) {
            set_obj8(g, SELECTED, row);
            g->a = (uint16_t)(row + 0x0100u);
            g->y = g->a;
            g->c = false;
            load_palette_set(g);
            g->x &= 0xFFu;
            g->y &= 0xFFu;
            menu_sound(g, 0x1Cu);
        }
    } else if ((pad & 0x01u) != 0u) {
        if ((ram8(g, WRAM_SUB_TANKS) & 0x80u) != 0u) {
            set_obj8(g, LAST_WEAPON_ROW, row);
            g->x = 2u;
            draw_sub_tank_title(g);
            g->x = 0x16u;
            select_row(g, 0x16u, 2u);
            menu_sound(g, 0x1Cu);
        } else {
            leave_weapons(g, row, 0x1Eu, 4u);
        }
    } else if ((pad & 0x02u) != 0u) {
        leave_weapons(g, row, 0x1Eu, 4u);
    }
    update_menu_highlight(g);
}

ROUTINE(pause_menu_sub_tanks) {
    g->x = obj8(g, SUB_STEP);
    switch (g->x) {
    case 0u: pause_menu_pick_sub_tank(g); break;
    case 2u: pause_menu_use_sub_tank(g); break;
    default: break;
    }
    draw_pause_health(g);
    draw_sub_tanks(g);
    update_menu_highlight(g);
}

static void leave_sub_tanks(Game *g, uint8_t row, uint8_t step) {
    set_obj8(g, SELECTED, row);
    set_field(g, STEP, step);
    set_obj8(g, SUB_STEP, 0u);
    g->x = 0u;
    draw_sub_tank_title(g);
    menu_sound(g, 0x1Cu);
}

ROUTINE(pause_menu_pick_sub_tank) {
    uint8_t tank = (uint8_t)((uint8_t)(obj8(g, SELECTED) - 0x16u) >> 1);
    uint8_t pad = ram8(g, PRESSED);
    uint8_t amount;
    g->x = tank;
    set_a8(g, pad);
    if ((pad & 0x0Cu) != 0u) {
        tank = (uint8_t)(tank ^ 2u);
    } else if ((pad & 0x02u) != 0u) {
        tank = (uint8_t)(tank - 1u);
        if ((tank & 1u) != 0u) {
            leave_sub_tanks(g, obj8(g, LAST_WEAPON_ROW), 0u);
            return;
        }
    } else if ((pad & 0x01u) != 0u) {
        tank = (uint8_t)(tank + 1u);
        if ((tank & 1u) == 0u) {
            leave_sub_tanks(g, 0x1Eu, 4u);
            return;
        }
    } else {
        if ((pad & 0x40u) == 0u) {
            return;
        }
        set_a8(g, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
        if ((uint8_t)g->a == ram8(g, WRAM_MAX_HEALTH)) {
            return;
        }
        set_obj8(g, FILL_DOUBLE, 0u);
        set_a8(g, ram8(g, WRAM_SUB_TANKS + g->x) & 0x1Fu);
        amount = (uint8_t)g->a;
        if (amount == 0u) {
            return;
        }
        set_obj8(g, FILL_TANK, (uint8_t)g->x);
        if (amount == 0x0Eu) {
            set_obj8(g, FILL_DOUBLE, (uint8_t)(obj8(g, FILL_DOUBLE) + 1u));
            amount = (uint8_t)(amount << 1);
        }
        set_obj8(g, FILL_LEFT, amount);
        set_obj8(g, FILL_TIMER, 2u);
        set_obj8(g, BUSY, 2u);
        set_field(g, SUB_STEP, 2u);
        return;
    }
    g->x = tank;
    set_a8(g, ram8(g, WRAM_SUB_TANKS + tank));
    if ((g->a & 0x80u) == 0u) {
        leave_sub_tanks(g, 0x1Eu, 4u);
        return;
    }
    set_field(g, SELECTED, (uint8_t)((uint8_t)(tank << 1) + 0x16u));
    menu_sound(g, 0x1Cu);
}

ROUTINE(pause_menu_use_sub_tank) {
    uint8_t left = (uint8_t)(obj8(g, FILL_TIMER) - 1u);
    set_obj8(g, FILL_TIMER, left);
    if (left != 0u) {
        return;
    }
    set_obj8(g, FILL_TIMER, 2u);
    menu_sound(g, 0x15u);
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH));
    if ((uint8_t)g->a != ram8(g, WRAM_MAX_HEALTH)) {
        set_a8(g, (uint8_t)(g->a + 1u));
        set_ram8(g, WRAM_PLAYER_HEALTH, (uint8_t)g->a);
    }
    set_obj8(g, FILL_LEFT, (uint8_t)(obj8(g, FILL_LEFT) - 1u));
    if (obj8(g, FILL_DOUBLE) == 0u || (obj8(g, FILL_LEFT) & 1u) != 0u) {
        g->x = obj8(g, FILL_TANK);
        bump8(g, WRAM_SUB_TANKS + g->x, -1);
    }
    set_a8(g, obj8(g, FILL_LEFT));
    if ((uint8_t)g->a == 0u) {
        level_sub_tanks(g);
        set_obj8(g, BUSY, 0u);
        set_obj8(g, SUB_STEP, 0u);
    }
}

ROUTINE(pause_menu_exit) {
    uint8_t pad = ram8(g, PRESSED);
    bool back = false;
    set_a8(g, pad);
    if ((pad & 0x01u) != 0u) {
        back = true;
    } else if ((pad & 0x02u) != 0u) {
        set_a8(g, ram8(g, WRAM_SUB_TANKS));
        if ((g->a & 0x80u) == 0u) {
            back = true;
        } else {
            set_obj8(g, SELECTED, 0x16u);
            g->x = 2u;
            draw_sub_tank_title(g);
            set_field(g, STEP, 2u);
            set_obj8(g, SUB_STEP, 0u);
            menu_sound(g, 0x1Cu);
        }
    }
    if (back) {
        set_obj8(g, SELECTED, obj8(g, LAST_WEAPON_ROW));
        set_field(g, STEP, 0u);
        set_obj8(g, SUB_STEP, 0u);
        menu_sound(g, 0x1Cu);
    }
    update_menu_highlight(g);
}

ROUTINE(pause_menu_close) {
    uint16_t page = g->dp;
    unsigned i;
    g->y = 0xFFu;
    set_a8(g, 0xFEu);
    sound_queue_long(g);
    set_a8(g, obj8(g, EXITING));
    if ((uint8_t)g->a != 0u) {
        g->dp = 0u;
        fade_out(g);
    } else {
        g->dp = 0u;
        g->x = 1u;
        g->y = 2u;
        fade_out_step(g);
    }
    g->dp = page;
    set_ram16(g, WRAM_CAMERA_X, obj16(g, SAVED_CAMERA_X));
    set_ram16(g, WRAM_BG1_X, obj16(g, SAVED_CAMERA_X));
    set_ram16(g, WRAM_CAMERA_Y, obj16(g, SAVED_CAMERA_Y));
    set_ram16(g, WRAM_BG1_Y, obj16(g, SAVED_CAMERA_Y));
    set_ram16(g, WRAM_BG2_X, ram16(g, WRAM_BACK_LAYER_X));
    g->a = ram16(g, WRAM_BACK_LAYER_Y);
    set_ram16(g, WRAM_BG2_Y, g->a);
    set_bars(g, 4u);
    page = g->dp;
    g->dp = 0u;
    draw_sprites(g);
    g->dp = page;
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 0u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 0u);
    set_ram8(g, WRAM_BOSS_BAR_STATE, 0u);
    restore_stage_graphics(g);
    set_a8(g, (uint8_t)(obj8(g, EXITING) | 0x80u));
    set_ram8(g, WRAM_PAUSE_REQUEST, (uint8_t)g->a);
    for (i = 1u; i < 4u; i++) {
        set_obj8(g, i, 0u);
    }
    load_hdma(g);
    load_display(g);
    apply_menu_weapon(g);
    set_a8(g, 1u);
    set_ram8(g, WRAM_PALETTE_DIRTY, ram8(g, WRAM_PALETTE_DIRTY) | 1u);
    copy_ram(g, 0x1818u, SAVED_DRAW_STATE, 0xE0u);
    g->a = 0x00FFu;
    g->a = 0xFFFFu;
    g->x = 0x20u;
    g->y = 0xF8u;
}

ROUTINE(load_pause_graphics) {
    uint16_t page = g->dp;
    uint8_t bank = g->db;
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    uint16_t at;
    g->dp = 0u;
    set_a8(g, 0x80u);
    reg_write8(g, INIDISP_ADDRESS, 0x80u);
    set_obj8(g, WRAM_BRIGHTNESS, 0x80u);
    save_front_tilemap(g);
    set_a8(g, 3u);
    set_ram8(g, WRAM_TILEMAP_DIRTY, ram8(g, WRAM_TILEMAP_DIRTY) | 3u);
    set_obj8(g, WRAM_BRIGHTNESS, 0u);
    yield_task(g);
    load_graphics(g, 0x7Cu);
    yield_task(g);
    load_graphics(g, 0x7Eu);
    yield_task(g);
    load_graphics(g, 0x5Au);
    yield_task(g);
    at = (uint16_t)(((ram16(g, WRAM_STAGE) & 0xFFu) << 1) + 4u);
    g->y = at;
    set_obj16(g, 0x10u, rom16(g, GRAPHICS_SETS + at));
    g->a = mem16(g, ROM_BANK + obj16(g, 0x10u));
    set_obj8(g, 0x98u, (uint8_t)g->a);
    set_obj16(g, 0xF9u, 0u);
    g->c = false;
    start_unpack_graphics(g);
    g->x &= 0xFFu;
    load_palettes(g, 0xF8u);
    set_ram16(g, WRAM_PALETTE, ram16(g, WRAM_PALETTE + 36u));
    g->a = (uint16_t)((ram16(g, WRAM_PLAYER_WEAPON) & 0xFFu) + 0x0100u);
    g->y = g->a;
    g->c = false;
    load_palette_set(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    yield_task(g);
    set_a8(g, 0x80u);
    reg_write8(g, INIDISP_ADDRESS, 0x80u);
    nmi_off(g);
    reg_write8(g, HDMAEN_ADDRESS, 0u);
    draw_weapon_energy(g);
    draw_weapon_names(g);
    draw_lives(g);
    draw_exit_name(g);
    nmi_on(g);
    draw_sub_tanks(g);
    yield_task(g);
    draw_pause_health(g);
    yield_task(g);
    g->x = 0u;
    draw_sub_tank_title(g);
    yield_task(g);
    g->db = bank;
    g->dp = page;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(restore_stage_graphics) {
    uint16_t page = g->dp;
    uint8_t bank = g->db;
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    g->dp = 0u;
    set_a8(g, 0x80u);
    reg_write8(g, INIDISP_ADDRESS, 0x80u);
    load_front_tilemap(g);
    set_ram8(g, WRAM_BRIGHTNESS, 0u);
    yield_task(g);
    draw_front_screen(g);
    do {
        yield_task(g);
        set_a8(g, obj8(g, 0xF5u));
    } while ((uint8_t)g->a != 0u);
    g->y = 0u;
    queue_uploads(g);
    yield_task(g);
    load_palettes(g, (uint8_t)((uint8_t)(ram8(g, WRAM_STAGE) << 1) + 0x60u));
    start_load_section_sprites(g);
    do {
        yield_task(g);
        set_a8(g, ram8(g, 0x0040u));
    } while ((uint8_t)g->a != 0u);
    start_load_section_tiles(g);
    do {
        yield_task(g);
        set_a8(g, ram8(g, 0x0050u));
    } while ((uint8_t)g->a != 0u);
    copy_ram(g, WRAM_PALETTE, SAVED_PALETTE, 0x200u);
    g->x = 0x10u;
    set_a8(g, (uint8_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x40u));
    g->y = (uint8_t)g->a;
    load_palette_set_at(g);
    g->x = 0x20u;
    g->y = 0x1Cu;
    load_palette_set_at(g);
    load_palettes(g, 0xA0u);
    g->db = bank;
    g->dp = page;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

static void armour_part(Game *g, uint16_t page, uint8_t mask, uint8_t index) {
    g->dp = page;
    g->x = index;
    set_a8(g, ram8(g, WRAM_ARMOUR) & mask);
    if ((uint8_t)g->a != 0u) {
        set_obj8(g, 0x0Bu, index);
        draw_pause_armour_part(g);
    }
}

static void hunter_part(Game *g, uint16_t page, uint8_t hunter, uint8_t index) {
    set_a8(g, ram8(g, WRAM_HUNTER_STATE + hunter));
    if ((g->a & 0x80u) != 0u) {
        g->dp = page;
        set_a8(g, index);
        set_obj8(g, 0x0Bu, index);
        draw_pause_hunter_part(g);
    }
}

ROUTINE(draw_pause_parts) {
    uint16_t page = g->dp;
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    uint8_t beaten;
    bool draw = true;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    armour_part(g, 0x1818u, 8u, 4u);
    armour_part(g, 0x1838u, 4u, 3u);
    armour_part(g, 0x1858u, 2u, 2u);
    g->dp = 0x1878u;
    set_a8(g, ram8(g, WRAM_ARMOUR) & 1u);
    set_obj8(g, 0x0Bu, (uint8_t)g->a);
    draw_pause_armour_part(g);
    beaten = ram8(g, WRAM_HUNTER_STATE + 1u) & ram8(g, WRAM_HUNTER_STATE + 2u) & ram8(g, WRAM_HUNTER_STATE);
    set_a8(g, beaten);
    if ((beaten & 0x80u) == 0u) {
        count_weapons_long(g);
        set_a8(g, ram8(g, 0x0000u));
        draw = (uint8_t)g->a != 0xFFu;
    }
    if (draw) {
        hunter_part(g, 0x1898u, 1u, 0u);
        hunter_part(g, 0x18B8u, 2u, 1u);
        hunter_part(g, 0x18D8u, 0u, 2u);
    }
    g->dp = page;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(draw_pause_armour_part) {
    if (obj8(g, MODE) == 0u) {
        set_obj8(g, 0x06u, 0u);
        set_obj8(g, 0x09u, 0u);
        set_obj8(g, 0x05u, 0xD0u);
        set_obj8(g, 0x08u, 0x21u);
        g->x = obj8(g, 0x0Bu);
        set_obj8(g, 0x16u, rom8(g, DRAW_PAUSE_ARMOUR_PART_DATA + g->x));
        set_obj8(g, 0x11u, 0x33u);
        set_obj8(g, 0x12u, 0u);
        set_obj8(g, 0x18u, 0xE0u);
        set_obj8(g, MODE, (uint8_t)(obj8(g, MODE) + 1u));
        set_a8(g, 0x49u);
        set_anim(g);
    }
    draw_on_screen(g);
}

ROUTINE(draw_pause_hunter_part) {
    if (obj8(g, MODE) == 0u) {
        set_obj8(g, 0x16u, 0x9Cu);
        set_obj8(g, 0x11u, 0x35u);
        set_obj8(g, 0x12u, 0u);
        set_obj8(g, 0x18u, 0x80u);
        set_obj8(g, 0x06u, 0u);
        set_obj8(g, 0x09u, 0u);
        g->x = obj8(g, 0x0Bu);
        set_obj8(g, 0x05u, rom8(g, DRAW_PAUSE_HUNTER_PART_DATA + g->x));
        set_obj8(g, 0x08u, rom8(g, DRAW_PAUSE_HUNTER_PART_DATA_2 + g->x));
        set_obj8(g, MODE, (uint8_t)(obj8(g, MODE) + 1u));
        set_a8(g, obj8(g, 0x0Bu));
        set_anim(g);
    }
    draw_on_screen(g);
}

ROUTINE(level_sub_tanks) {
    uint8_t at;
    uint8_t total;
    set_ram8(g, 0x0000u, 0u);
    for (at = 0u; at < 4u; at++) {
        uint8_t tank = ram8(g, WRAM_SUB_TANKS + at);
        if ((tank & 0x80u) == 0u) {
            break;
        }
        set_ram8(g, 0x0000u, (uint8_t)((tank & 0x1Fu) + ram8(g, 0x0000u)));
    }
    for (at = 0u; at < 4u; at++) {
        set_ram8(g, WRAM_SUB_TANKS + at, ram8(g, WRAM_SUB_TANKS + at) & 0x80u);
    }
    at = 0u;
    for (;;) {
        total = ram8(g, 0x0000u);
        set_a8(g, total);
        if (total == 0u) {
            break;
        }
        if (total < 0x0Eu) {
            set_a8(g, total | 0x80u);
            set_ram8(g, WRAM_SUB_TANKS + at, (uint8_t)g->a);
            break;
        }
        set_ram8(g, 0x0000u, (uint8_t)(total - 0x0Eu));
        set_a8(g, 0x8Eu);
        set_ram8(g, WRAM_SUB_TANKS + at, 0x8Eu);
        at++;
    }
    g->x = at;
}

ROUTINE(check_exit_allowed) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    g->x = stage;
    if (stage != 0u && stage < 9u) {
        bool last = false;
        if (stage == 5u) {
            set_a8(g, ram8(g, WRAM_FINAL_STAGE));
            last = (uint8_t)g->a == 4u;
        }
        if (!last) {
            g->x = rom8(g, CHECK_EXIT_ALLOWED_DATA + g->x);
            set_a8(g, ram8(g, WRAM_WEAPON_ENERGY + g->x) & 0x40u);
            if ((uint8_t)g->a != 0u) {
                g->z = false;
                return;
            }
        }
    }
    menu_sound(g, 0x5Au);
    set_a8(g, 0u);
    g->z = true;
}

ROUTINE(start_menu_highlight) {
    g->a = 0xC640u;
    build_menu_highlight(g);
    g->a = 0xC740u;
    build_menu_highlight(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(update_menu_highlight) {
    bool second = obj8(g, HIGHLIGHT_FRAME) != 0u;
    copy_ram(g, 0x0952u, second ? HIGHLIGHT_2 : HIGHLIGHT_1, 13u);
    g->a = second ? 0xC640u : 0xC740u;
    build_menu_highlight(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_a8(g, (uint8_t)(obj8(g, HIGHLIGHT_FRAME) ^ 1u));
    set_obj8(g, HIGHLIGHT_FRAME, (uint8_t)g->a);
}

ROUTINE(build_menu_highlight) {
    uint16_t page = g->dp;
    int at;
    set_ram16(g, 0x0014u, g->a);
    set_ram16(g, 0x0000u, obj16(g, SELECTED) & 0xFFu);
    g->dp = 0u;
    g->x = obj16(g, 0x00u);
    set_obj16(g, 0x10u, rom16(g, MENU_HIGHLIGHT_BOXES + g->x));
    set_obj16(g, 0x16u, 0x007Fu);
    for (at = 0x0C; at >= 0; at--) {
        g->a = mem16(g, ROM_BANK + (uint32_t)obj16(g, 0x10u) + (uint32_t)at);
        set_ram16(g, 0x10000u + (uint16_t)(obj16(g, 0x14u) + at), g->a);
    }
    g->y = 0xFFFFu;
    g->dp = page;
}

ROUTINE(save_hdma) {
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    unsigned i;
    copy_ram(g, SAVED_HDMA, 0x08D1u, 0x31u);
    copy_ram(g, SAVED_HDMA_TABLE, 0x0952u, 0x50u);
    for (i = 0u; i < 7u; i++) {
        set_ram16(g, WRAM_HDMA_CHANNELS + i * 7u, 0u);
    }
    reg_write8(g, HDMAEN_ADDRESS, 0u);
    set_a8(g, 0x4Fu);
    g->a = 0xFFFFu;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(load_hdma) {
    copy_ram(g, 0x08D1u, SAVED_HDMA, 0x31u);
    copy_ram(g, 0x0952u, SAVED_HDMA_TABLE, 0x50u);
    g->a = 0xFFFFu;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

typedef struct {
    uint32_t ram;
    uint32_t field;
} Kept;

static const Kept KEPT_DISPLAY[] = {
    {WRAM_MAIN_LAYERS, SAVED_MAIN},
    {WRAM_SUB_LAYERS, SAVED_SUB},
    {WRAM_WINDOW_BG12, SAVED_WINDOW_BG12},
    {WRAM_WINDOW_BG34, SAVED_WINDOW_BG34},
    {WRAM_WINDOW_OBJ, SAVED_WINDOW_OBJ},
    {WRAM_MOSAIC, SAVED_MOSAIC},
    {WRAM_COLOUR_SELECT, SAVED_COLOUR_SELECT},
    {WRAM_COLOUR_MATH, SAVED_COLOUR_MATH},
    {WRAM_BG_MODE, SAVED_BG_MODE},
    {WRAM_FIXED_RED, SAVED_FIXED_RED},
    {WRAM_FIXED_GREEN, SAVED_FIXED_GREEN},
    {WRAM_FIXED_BLUE, SAVED_FIXED_BLUE},
    {WRAM_NMI_MODE, SAVED_NMI_MODE},
    {WRAM_PLAYER_VISIBLE, SAVED_PLAYER_VISIBLE},
    {0x0AF6u, SAVED_VISIBLE_1},
    {0x0B16u, SAVED_VISIBLE_2},
    {0x0B36u, SAVED_VISIBLE_3},
};

ROUTINE(save_display) {
    static const uint32_t cleared_registers[] = {0x212Eu, 0x212Fu};
    unsigned i;
    set_obj8(g, SAVED_BRIGHTNESS, ram8(g, WRAM_BRIGHTNESS));
    for (i = 0u; i < sizeof KEPT_DISPLAY / sizeof KEPT_DISPLAY[0]; i++) {
        set_obj8(g, KEPT_DISPLAY[i].field, ram8(g, KEPT_DISPLAY[i].ram));
    }
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    set_ram8(g, WRAM_BG_MODE, 0x09u);
    set_ram8(g, WRAM_FIXED_RED, 0x0Cu);
    set_ram8(g, WRAM_FIXED_GREEN, 0x0Cu);
    set_ram8(g, WRAM_FIXED_BLUE, 0x0Cu);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    for (i = 0u; i < 2u; i++) {
        reg_write8(g, cleared_registers[i], 0u);
    }
    set_ram8(g, WRAM_MOSAIC, 0u);
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0x20u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0x20u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x81u);
    reg_write8(g, 0x2126u, 0u);
    reg_write8(g, 0x2128u, 0u);
    reg_write8(g, 0x2127u, 0xFFu);
    reg_write8(g, 0x2129u, 0xFFu);
    reg_write8(g, 0x212Au, 0u);
    reg_write8(g, 0x212Bu, 0u);
    set_a8(g, obj8(g, SAVED_VISIBLE_3));
    set_ram8(g, WRAM_PLAYER_VISIBLE, 0u);
    set_ram8(g, 0x0AF6u, 0u);
    set_ram8(g, 0x0B16u, 0u);
    set_ram8(g, 0x0B36u, 0u);
}

ROUTINE(load_display) {
    unsigned i;
    reg_write8(g, 0x212Eu, ram8(g, WRAM_WINDOW_MAIN));
    reg_write8(g, 0x212Fu, ram8(g, WRAM_WINDOW_SUB));
    reg_write8(g, 0x212Au, ram8(g, 0x1FAAu));
    reg_write8(g, 0x212Bu, ram8(g, 0x1FABu));
    for (i = 0u; i < sizeof KEPT_DISPLAY / sizeof KEPT_DISPLAY[0]; i++) {
        set_a8(g, obj8(g, KEPT_DISPLAY[i].field));
        set_ram8(g, KEPT_DISPLAY[i].ram, (uint8_t)g->a);
    }
}

static void video_data(Game *g, uint8_t low) {
    reg_write8(g, VMDATAL_ADDRESS, low);
    reg_write8(g, VMDATAH_ADDRESS, ram8(g, 0x0004u));
}

ROUTINE(draw_weapon_energy) {
    int at;
    reg_write8(g, VMAIN_ADDRESS, 0x80u);
    set_ram8(g, 0x0004u, 0x28u);
    set_a8(g, 0x1Cu);
    g->x = 0x14u;
    draw_energy_bar(g);
    for (at = 0x12; at >= 0; at -= 2) {
        uint8_t energy;
        g->x = (uint16_t)at;
        energy = ram8(g, WRAM_WEAPON_ENERGY + (uint32_t)at);
        set_a8(g, energy);
        if ((energy & 0x40u) != 0u) {
            g->y = at >= 0x10 ? 0x3Cu : 0x28u;
            set_ram8(g, 0x0004u, (uint8_t)g->y);
            energy &= 0x1Fu;
            if (energy >= 0x1Du) {
                energy = 0x1Cu;
            }
            set_a8(g, energy);
            draw_energy_bar(g);
        }
    }
    g->x = 0xFEu;
}

ROUTINE(draw_energy_bar) {
    uint8_t left;
    uint8_t tile = 0x11u;
    set_obj8(g, 0x00u, (uint8_t)g->a);
    reg_write8(g, VMADDL_ADDRESS, rom8(g, DRAW_ENERGY_BAR_DATA + g->x));
    reg_write8(g, VMADDH_ADDRESS, rom8(g, DRAW_ENERGY_BAR_DATA_2 + g->x));
    video_data(g, 0x10u);
    left = obj8(g, 0x00u);
    set_obj8(g, 0x02u, 7u);
    for (;;) {
        uint8_t count;
        tile = 0x11u;
        for (count = 4u; count != 0u; count--) {
            left--;
            if ((left & 0x80u) != 0u) {
                break;
            }
            tile++;
        }
        g->y = count;
        video_data(g, tile);
        set_obj8(g, 0x02u, (uint8_t)(obj8(g, 0x02u) - 1u));
        if (obj8(g, 0x02u) == 0u) {
            break;
        }
        if (left == 0xFFu) {
            left = obj8(g, 0x02u);
            do {
                video_data(g, 0x11u);
                left--;
            } while (left != 0u);
            break;
        }
    }
    video_data(g, 0x16u);
    g->x = left;
    set_a8(g, ram8(g, 0x0004u));
}

ROUTINE(draw_weapon_names) {
    int at;
    reg_write8(g, VMAIN_ADDRESS, 0x80u);
    g->x = 0x14u;
    draw_menu_name(g);
    draw_menu_icon(g);
    for (at = 0x12; at >= 0; at -= 2) {
        g->x = (uint16_t)at;
        if ((ram8(g, WRAM_WEAPON_ENERGY + (uint32_t)at) & 0x40u) != 0u) {
            draw_menu_name(g);
            draw_menu_icon(g);
        }
    }
    g->x = 0xFEu;
}

static void two_tiles(Game *g, uint16_t first) {
    reg_write16(g, VMDATAL_ADDRESS, first);
    reg_write16(g, VMDATAL_ADDRESS, (uint16_t)(first + 1u));
    set_obj16(g, 0x00u, (uint16_t)(first + 1u));
    reg_write16(g, VMADDL_ADDRESS, (uint16_t)(obj16(g, 0x10u) + 0x20u));
}

static void lower_tiles(Game *g, uint16_t first) {
    reg_write16(g, VMDATAL_ADDRESS, first);
    g->a = (uint16_t)(first + 1u);
    reg_write16(g, VMDATAL_ADDRESS, g->a);
}

static void icon_address(Game *g) {
    uint16_t at = rom16(g, DRAW_EXIT_NAME_DATA + g->x);
    reg_write16(g, VMADDL_ADDRESS, at);
    set_obj16(g, 0x10u, at);
}

ROUTINE(draw_exit_name) {
    reg_write8(g, VMAIN_ADDRESS, 0x80u);
    g->x = 0x16u;
    draw_menu_name(g);
    icon_address(g);
    two_tiles(g, 0x381Au);
    lower_tiles(g, (uint16_t)(obj16(g, 0x00u) + 1u));
}

ROUTINE(draw_menu_name) {
    uint8_t at = 0u;
    uint8_t letter;
    reg_write16(g, VMADDL_ADDRESS, rom16(g, DRAW_MENU_NAME_DATA + g->x));
    set_obj16(g, 0x10u, rom16(g, DRAW_MENU_NAME_DATA_2 + g->x));
    for (;;) {
        letter = mem8(g, ROM_BANK + obj16(g, 0x10u) + at);
        if (letter == 0u) {
            break;
        }
        reg_write8(g, VMDATAL_ADDRESS, letter);
        reg_write8(g, VMDATAH_ADDRESS, 0x28u);
        at++;
    }
    set_a8(g, 0u);
    g->y = at;
}

ROUTINE(draw_menu_icon) {
    icon_address(g);
    two_tiles(g, rom16(g, DRAW_MENU_ICON_DATA + g->x));
    g->c = obj16(g, 0x00u) > 0xFFF0u;
    lower_tiles(g, (uint16_t)(obj16(g, 0x00u) + 0x0Fu));
}

ROUTINE(draw_sub_tank_title) {
    uint8_t at = obj8(g, WRAM_TILEMAP_QUEUE_SIZE);
    uint8_t i;
    at = ram8(g, WRAM_TILEMAP_QUEUE_SIZE);
    set_ram8(g, WRAM_TILEMAP_QUEUE + at, 0x80u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 14u + at, 0x80u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + at, rom16(g, DRAW_SUB_TANK_TITLE_TILEMAP_QUEUE + g->x));
    set_ram16(g, WRAM_TILEMAP_QUEUE + 15u + at, rom16(g, DRAW_SUB_TANK_TITLE_TILEMAP_QUEUE_2 + g->x));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + at, 0x0Au);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 17u + at, 0x0Au);
    at = (uint8_t)(at + 4u);
    for (i = 0u;; i++) {
        uint8_t letter = rom8(g, DRAW_SUB_TANK_TITLE_DATA + i);
        if (letter == 0u) {
            break;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + at, letter);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + at, 0x28u);
        at = (uint8_t)(at + 2u);
    }
    at = (uint8_t)(at + 4u);
    for (i = 0u; i < 5u; i++) {
        set_ram16(g, WRAM_TILEMAP_QUEUE + at, 0u);
        at = (uint8_t)(at + 2u);
    }
    set_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, at);
    g->a = 0u;
    g->x = 0xFFu;
    g->y = at;
}

ROUTINE(draw_lives) {
    uint8_t digit = (uint8_t)(ram8(g, WRAM_LIVES) + 0x56u + (g->c ? 1u : 0u));
    reg_write8(g, VMAIN_ADDRESS, 0x80u);
    reg_write16(g, VMADDL_ADDRESS, 0x58B5u);
    reg_write8(g, VMDATAL_ADDRESS, digit);
    reg_write8(g, VMDATAH_ADDRESS, 0x28u);
    reg_write16(g, VMADDL_ADDRESS, 0x58D5u);
    g->c = digit >= 0xF0u;
    set_a8(g, (uint8_t)(digit + 0x10u));
    reg_write8(g, VMDATAL_ADDRESS, (uint8_t)g->a);
    reg_write8(g, VMDATAH_ADDRESS, 0x28u);
}

ROUTINE(draw_sub_tanks) {
    uint8_t at;
    for (at = 0u; at < 4u; at++) {
        uint8_t tank = ram8(g, WRAM_SUB_TANKS + at);
        g->x = at;
        set_a8(g, tank);
        if ((tank & 0x80u) == 0u) {
            return;
        }
        tank &= 0x0Fu;
        if (tank >= 0x0Fu) {
            tank = 0x0Eu;
        }
        set_a8(g, tank);
        draw_sub_tank(g);
        g->x = at;
    }
    g->x = 4u;
}

ROUTINE(draw_sub_tank) {
    uint8_t at;
    uint8_t amount;
    uint16_t address;
    set_ram8(g, 0x0000u, (uint8_t)g->a);
    g->x = (uint8_t)(g->x << 1);
    at = ram8(g, WRAM_TILEMAP_QUEUE_SIZE);
    set_ram8(g, WRAM_TILEMAP_QUEUE + at, 0x80u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 8u + at, 0x80u);
    address = rom16(g, DRAW_SUB_TANK_TILEMAP_QUEUE + g->x);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + at, address);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 9u + at, (uint16_t)(address + 0x20u));
    g->a = (uint16_t)(address + 0x20u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + at, 4u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 11u + at, 4u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + at, 0x2Cu);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 13u + at, 0x2Cu);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 7u + at, 0x6Cu);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 15u + at, 0x6Cu);
    amount = ram8(g, 0x0000u);
    amount = (uint8_t)(amount >= 6u ? 0x26u : amount + 0x20u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 12u + at, amount);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 14u + at, amount);
    amount = (uint8_t)(ram8(g, 0x0000u) - 6u);
    amount = (uint8_t)((amount & 0x80u) != 0u ? 0x27u : amount + 0x27u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + at, amount);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 6u + at, amount);
    set_a8(g, (uint8_t)(at + 0x10u));
    set_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, (uint8_t)(at + 0x10u));
    g->y = at;
}

ROUTINE(draw_pause_health) {
    uint8_t at = ram8(g, WRAM_TILEMAP_QUEUE_SIZE);
    uint8_t tile;
    set_ram8(g, WRAM_TILEMAP_QUEUE + at, 0x80u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + at, 0x5912u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 4u + at, 0x2810u);
    set_ram8(g, 0x0000u, ram8(g, WRAM_MAX_HEALTH) & 2u);
    set_ram8(g, 0x0002u, ram8(g, WRAM_MAX_HEALTH) >> 2);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + at, (uint8_t)((uint8_t)(ram8(g, 0x0002u) << 1) + 4u));
    at = (uint8_t)(at + 6u);
    set_ram8(g, 0x0004u, ram8(g, WRAM_PLAYER_HEALTH));
    do {
        tile = ram8(g, 0x0004u);
        if (tile == 0u) {
            tile = 0x11u;
        } else if (tile >= 4u) {
            set_ram8(g, 0x0004u, (uint8_t)(tile - 4u));
            tile = 0x15u;
        } else {
            set_ram8(g, 0x0004u, 0u);
            tile = (uint8_t)(tile + 0x11u);
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + at, tile);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + at, 0x28u);
        at = (uint8_t)(at + 2u);
        set_ram8(g, 0x0002u, (uint8_t)(ram8(g, 0x0002u) - 1u));
    } while (ram8(g, 0x0002u) != 0u);
    tile = (uint8_t)(ram8(g, 0x0000u) == 0u ? 0x16u : 0x17u + ram8(g, 0x0004u));
    set_ram8(g, WRAM_TILEMAP_QUEUE + at, tile);
    set_a8(g, 0x28u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + at, 0x28u);
    at = (uint8_t)(at + 2u);
    set_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, at);
    g->x = at;
}

static void tilemap_transfer(Game *g, uint8_t mode, uint8_t target) {
    nmi_off(g);
    reg_write8(g, HDMAEN_ADDRESS, 0u);
    reg_write8(g, VMAIN_ADDRESS, 0x80u);
    reg_write8(g, BBAD0_ADDRESS, target);
    reg_write8(g, A1B0_ADDRESS, 0x7Fu);
    reg_write8(g, DMAP0_ADDRESS, mode);
    reg_write16(g, A1T0L_ADDRESS, 0xA400u);
    reg_write16(g, DAS0L_ADDRESS, 0x1000u);
    reg_write16(g, VMADDL_ADDRESS, 0x5800u);
    g->a = 0x5800u;
}

static void run_transfer(Game *g) {
    set_a8(g, 1u);
    reg_write8(g, MDMAEN_ADDRESS, 1u);
    nmi_on(g);
}

ROUTINE(save_front_tilemap) {
    tilemap_transfer(g, 0x81u, 0x39u);
    set_a8(g, reg_read8(g, VMDATAHREAD_ADDRESS));
    run_transfer(g);
}

ROUTINE(load_front_tilemap) {
    tilemap_transfer(g, 0x01u, 0x18u);
    run_transfer(g);
}

ROUTINE(apply_menu_weapon) {
    set_a8(g, ram8(g, WRAM_PLAYER_WEAPON));
    if ((uint8_t)g->a != obj8(g, SELECTED)) {
        release_held_items(g);
        set_a8(g, obj8(g, SELECTED));
        if ((uint8_t)g->a < 0x16u) {
            set_ram8(g, WRAM_PLAYER_WEAPON, (uint8_t)g->a);
            if ((uint8_t)g->a != 0u) {
                g->y = (uint8_t)(g->a + 0x3Eu);
                set_a8(g, (uint8_t)g->y);
                queue_uploads_long(g);
            }
            g->x = 0x30u;
            set_a8(g, (uint8_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x40u));
            g->y = (uint8_t)g->a;
            load_palette_set_at(g);
            remove_frozen_enemies(g);
            clear_shots(g);
            g->x = (uint8_t)(obj8(g, SELECTED) >> 1);
            set_ram8(g, WRAM_PLAYER_SHOT_LIMIT, rom8(g, START_WEAPON_DEMO_PLAYER_SHOT_LIMIT + g->x));
            set_ram8(g, WRAM_PLAYER_SHOT_COUNT, 0u);
            set_ram8(g, WRAM_PLAYER_DASH_SHOT_COUNT, 0u);
            set_a8(g, 0x40u);
            set_ram8(g, WRAM_PAUSE_REQUEST, ram8(g, WRAM_PAUSE_REQUEST) | 0x40u);
        }
    }
    g->a = (uint16_t)((ram16(g, WRAM_PLAYER_WEAPON) & 0xFFu) + 0x0100u);
    g->y = g->a;
    g->c = false;
    load_palette_set(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(release_held_items) {
    int at;
    list_pickup_items(g);
    if ((uint8_t)g->y == 0u) {
        return;
    }
    at = (int)(g->y & 0xFFu);
    for (;;) {
        at -= 2;
        if (at < 0) {
            break;
        }
        g->x = ram16(g, (uint32_t)at);
        set_ram8(g, (uint16_t)(0x0028u + g->x), 0u);
    }
    g->x &= 0xFFu;
    g->y = (uint8_t)at;
}

ROUTINE(remove_frozen_enemies) {
    uint16_t slot;
    set_a8(g, obj8(g, OLD_WEAPON));
    if ((uint8_t)g->a != 2u) {
        return;
    }
    for (slot = 0x10D8u; slot < 0x1318u; slot = (uint16_t)(slot + 0x40u)) {
        uint16_t ice;
        uint16_t shape;
        if (ram16(g, slot + OBJ_ACTIVE) == 0u || (ram16(g, slot + OBJ_TYPE) & 0xFFu) != 7u
            || (ram16(g, slot + OBJ_STATE) & 0xFFu) != 8u) {
            continue;
        }
        ice = ram16(g, slot + 0x38u);
        set_ram16(g, ice, 0u);
        set_ram16(g, (uint16_t)(ice + 2u), 0u);
        set_ram16(g, (uint16_t)(ice + 5u), (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0180u));
        shape = ram16(g, (uint16_t)(ice + 0x0Cu));
        g->y = shape;
        if (shape != 0u) {
            set_ram8(g, shape, 0u);
            g->db = 0x06u;
        }
    }
    g->x = slot & 0xFFu;
    g->y &= 0xFFu;
}
