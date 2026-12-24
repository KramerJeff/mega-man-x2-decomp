#include "common.h"

#define WEAPON_GET_PAGE 0x0D18u
#define MODE 0x01u
#define STEP 0x02u
#define LOADED 0x00u
#define ORIGIN_X 0x05u
#define ORIGIN_Y 0x08u
#define ICON_ATTR 0x11u
#define ICON_LAYER 0x12u
#define ICON_TILE_BASE 0x16u
#define ICON_TILE_HIGH 0x18u
#define STREAK_ANGLE 0x1Cu
#define STREAK_ANGLE_HIGH 0x1Du
#define STREAK_TURN 0x1Eu
#define DONE 0x33u
#define TIMER 0x34u
#define COUNTER 0x35u
#define WEAPON 0x36u
#define FLASHING 0x3Au
#define STREAKS 0x3Bu
#define WEAPON_COPY 0x3Fu
#define SPRITE_SLOT 161u
#define WH0_ADDRESS 0x2126u
#define WH1_ADDRESS 0x2127u
#define WOBJSEL_ADDRESS 0x2125u
#define CX4_PAGE_FLAG 0x7F4Cu

static void set_mode(Game *g, uint8_t mode) {
    set_a8(g, mode);
    set_obj8(g, MODE, mode);
}

static void set_step_of_part(Game *g, uint8_t step) {
    set_a8(g, step);
    set_obj8(g, STEP, step);
}

static void set_timer(Game *g, uint8_t frames) {
    set_a8(g, frames);
    set_obj8(g, TIMER, frames);
}

static bool count_down(Game *g, uint32_t field) {
    uint8_t left = (uint8_t)(obj8(g, field) - 1u);
    set_obj8(g, field, left);
    return left == 0u;
}

ROUTINE(run_weapon_get) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    for (;;) {
        bump8(g, WRAM_FRAME_COUNTER, 1);
        g->dp = WEAPON_GET_PAGE;
        g->x = obj8(g, MODE);
        if (g->x != 0u && g->x != 0x0Eu) {
            set_a8(g, ram8(g, WRAM_PAD1_HELD + 1u));
            if ((g->a & 0xD0u) != 0u) {
                g->x = 0x0Eu;
                set_obj8(g, MODE, 0x0Eu);
            }
        }
        g->x = obj8(g, MODE);
        switch (g->x) {
        case 0x0u: weapon_get_load(g); break;
        case 0x2u: weapon_get_brighten(g); break;
        case 0x4u: weapon_get_wipe(g); break;
        case 0x6u: weapon_get_fade_flash(g); break;
        case 0x8u: weapon_get_next(g); break;
        case 0xAu: weapon_get_burst(g); break;
        case 0xCu: weapon_get_demo(g); break;
        case 0xEu: weapon_get_leave(g); break;
        default: break;
        }
        draw_on_screen(g);
        set_a8(g, obj8(g, DONE));
        if ((uint8_t)g->a != 0u) {
            break;
        }
        update_shots(g);
        update_effects(g);
        update_special_objects(g);
        update_shot_effects(g);
        set_ram8(g, WRAM_RIDE_ARMOUR_PUNCHING, 0u);
        g->dp = 0u;
        draw_sprites(g);
        weapon_get_yield(g);
    }
    g->dp = 0u;
}

static void load_graphics_and_yield(Game *g, uint8_t set) {
    load_graphics(g, set);
    yield_task(g);
}

static void palette_at(Game *g, uint16_t to, uint16_t set) {
    g->x = to;
    g->y = set;
    load_palette_set_at(g);
}

ROUTINE(weapon_get_load) {
    set_ram8(g, WRAM_BG_MODE, 0x09u);
    g->dp = 0u;
    clear_objects(g);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    clear_hdma(g);
    clear_screen(g);
    load_graphics_and_yield(g, 0x20u);
    load_graphics_and_yield(g, 0x58u);
    load_graphics_and_yield(g, 0x34u);
    g->y = 0x000Eu;
    load_palette_set(g);
    palette_at(g, 0x0010u, 0x00AAu);
    palette_at(g, 0x0020u, 0x001Cu);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_ram8(g, 0x0D4Eu, ram8(g, WRAM_STAGE));
    set_a8(g, 0x0Eu);
    set_ram8(g, WRAM_STAGE, 0x0Eu);
    set_ram8(g, WRAM_SECTION_DATA, 0u);
    start_load_section_sprites(g);
    do {
        yield_task(g);
        set_a8(g, ram8(g, 0x0040u));
    } while ((uint8_t)g->a != 0u);
    set_a8(g, 2u);
    g->x = 0u;
    g->y = 0u;
    cx4_load_page(g);
    set_a8(g, 1u);
    reg_write8(g, CX4_PAGE_FLAG, 1u);
    set_a8(g, 0x28u);
    sound_play_song_long(g);
    g->dp = WEAPON_GET_PAGE;
    set_obj8(g, LOADED, (uint8_t)(obj8(g, LOADED) + 1u));
    set_obj16(g, ORIGIN_X, 0x0080u);
    set_obj16(g, ORIGIN_Y, 0x0080u);
    set_obj8(g, ICON_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + SPRITE_SLOT));
    set_obj8(g, ICON_TILE_HIGH, ram8(g, WRAM_SPRITE_SET_TILE + SPRITE_SLOT));
    set_obj8(g, ICON_LAYER, 6u);
    set_obj8(g, ICON_TILE_BASE, 0x9Du);
    set_a8(g, 0u);
    set_anim(g);
    set_obj8(g, TIMER, 1u);
    set_obj8(g, COUNTER, 0u);
    do {
        set_a8(g, ram8(g, WRAM_ARMOUR));
        if ((g->a & obj8(g, TIMER)) != 0u) {
            spawn_weapon_get_armour(g);
        }
        set_obj8(g, COUNTER, (uint8_t)(obj8(g, COUNTER) + 1u));
        set_a8(g, (uint8_t)(obj8(g, TIMER) << 1));
        set_obj8(g, TIMER, (uint8_t)g->a);
    } while ((uint8_t)g->a < 0x10u);
    set_obj8(g, COUNTER, 0u);
    set_obj8(g, STREAK_TURN, 0x10u);
    set_obj8(g, STREAK_ANGLE, 0u);
    set_obj8(g, STREAK_ANGLE_HIGH, 8u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x14u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    set_obj8(g, FLASHING, 0u);
    set_obj8(g, STREAKS, 0u);
    set_mode(g, 2u);
}

static void set_fixed_colour(Game *g, uint8_t level) {
    set_ram8(g, WRAM_FIXED_RED, level);
    set_ram8(g, WRAM_FIXED_GREEN, level);
    set_ram8(g, WRAM_FIXED_BLUE, level);
}

static void window_edges(Game *g, uint8_t left, uint8_t right) {
    reg_write8(g, WH0_ADDRESS, left);
    reg_write8(g, WH1_ADDRESS, right);
}

ROUTINE(weapon_get_brighten) {
    uint8_t level = obj8(g, COUNTER);
    set_a8(g, level);
    if (level < 0x10u) {
        set_ram8(g, WRAM_BRIGHTNESS, level);
        set_a8(g, (uint8_t)(level + 1u));
        set_obj8(g, COUNTER, (uint8_t)g->a);
    } else {
        uint16_t at;
        uint16_t colour;
        g->x = (uint8_t)((uint8_t)(obj8(g, WEAPON) - 1u) * 2u);
        at = (uint16_t)(rom16(g, WEAPON_GET_BRIGHTEN_DATA + g->x) + 0x0Cu);
        colour = rom16(g, WEAPON_GET_BRIGHTEN_PALETTE + at);
        set_ram16(g, 0x0000u, colour & 0x1Fu);
        set_ram16(g, 0x0002u, (colour >> 5) & 0x1Fu);
        set_ram16(g, 0x0004u, (colour >> 10) & 0x1Fu);
        set_ram8(g, WRAM_FIXED_RED, ram8(g, 0x0000u));
        set_ram8(g, WRAM_FIXED_GREEN, ram8(g, 0x0002u));
        set_ram8(g, WRAM_FIXED_BLUE, ram8(g, 0x0004u));
        set_ram8(g, WRAM_WINDOW_BG12, 0u);
        set_ram8(g, WRAM_WINDOW_BG34, 0u);
        set_ram8(g, WRAM_WINDOW_OBJ, 0x30u);
        set_ram8(g, WRAM_COLOUR_SELECT, 0x10u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x30u);
        window_edges(g, 0u, 0xFFu);
        g->x = at & 0xFFu;
        set_obj8(g, COUNTER, 0u);
        set_mode(g, 4u);
    }
    spawn_weapon_get_streak(g);
}

static void load_weapon_colours(Game *g, uint32_t table, uint32_t to, uint8_t row) {
    uint16_t at = rom16(g, table + row);
    uint32_t i;
    for (i = 0u; i < 0x20u; i += 2u) {
        set_ram16(g, to + i, rom16(g, WEAPON_GET_BRIGHTEN_PALETTE + (uint16_t)(at + i)));
    }
    g->x = (uint16_t)(at + 0x20u);
    g->y = 0x20u;
}

ROUTINE(weapon_get_wipe) {
    uint8_t edge = obj8(g, COUNTER);
    reg_write8(g, WH1_ADDRESS, (uint8_t)(0xFFu - edge));
    reg_write8(g, WH0_ADDRESS, edge);
    edge = (uint8_t)(edge + 2u);
    set_obj8(g, COUNTER, edge);
    if ((edge & 1u) == 0u) {
        set_obj16(g, ORIGIN_Y, (uint16_t)(obj16(g, ORIGIN_Y) - 1u));
    }
    set_a8(g, edge);
    if (edge >= 0x81u) {
        uint8_t row = (uint8_t)((uint8_t)(obj8(g, WEAPON) - 1u) * 2u);
        load_weapon_colours(g, WEAPON_GET_BRIGHTEN_DATA, WRAM_PALETTE + 384u, row);
        load_weapon_colours(g, WEAPON_GET_WIPE_DATA, WRAM_PALETTE + 416u, row);
        g->x &= 0xFFu;
        bump8(g, WRAM_PALETTE_DIRTY, 1);
        set_fixed_colour(g, 0x1Fu);
        set_ram8(g, WRAM_WINDOW_OBJ, 0u);
        reg_write8(g, WOBJSEL_ADDRESS, 0u);
        window_edges(g, 0u, 0xFFu);
        set_ram8(g, WRAM_COLOUR_SELECT, 0u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
        set_obj8(g, FLASHING, 1u);
        set_obj8(g, COUNTER, 0x1Fu);
        set_mode(g, 6u);
    }
    spawn_weapon_get_streak(g);
}

ROUTINE(weapon_get_fade_flash) {
    uint8_t level = obj8(g, COUNTER);
    set_a8(g, level);
    if ((level & 0x80u) == 0u) {
        set_fixed_colour(g, level);
        set_a8(g, (uint8_t)(level - 1u));
        set_obj8(g, COUNTER, (uint8_t)g->a);
        spawn_weapon_get_streak(g);
    } else {
        set_obj8(g, TIMER, 0x1Eu);
        set_mode(g, 8u);
    }
}

ROUTINE(weapon_get_next) {
    set_mode(g, 0x0Au);
    set_obj8(g, STEP, 0u);
}

ROUTINE(weapon_get_burst) {
    g->x = obj8(g, STEP);
    switch (g->x) {
    case 0u: weapon_get_burst_start(g); break;
    case 2u: weapon_get_burst_sound(g); break;
    case 4u: weapon_get_burst_wait(g); break;
    default: break;
    }
}

ROUTINE(weapon_get_burst_start) {
    set_a8(g, (ram8(g, WRAM_ARMOUR) & 2u) != 0u ? 0x33u : 0x32u);
    spawn_weapon_get_burst(g);
    set_step_of_part(g, 2u);
}

ROUTINE(weapon_get_burst_sound) {
    set_a8(g, 0x34u);
    spawn_weapon_get_burst(g);
    set_a8(g, 0x1Du);
    sound_queue_at_object_long(g);
    set_timer(g, 0x1Eu);
    set_step_of_part(g, 4u);
}

ROUTINE(weapon_get_burst_wait) {
    if (count_down(g, TIMER)) {
        set_mode(g, 0x0Cu);
        set_obj8(g, STEP, 0u);
    }
}

static uint16_t new_effect(Game *g, uint8_t type) {
    uint16_t slot = g->x;
    set_ram8(g, slot + OBJ_ACTIVE, (uint8_t)(ram8(g, slot + OBJ_ACTIVE) + 1u));
    set_ram8(g, slot + OBJ_TYPE, type);
    return slot;
}

static void place_effect(Game *g, uint16_t slot) {
    set_ram16(g, slot + OBJ_X, obj16(g, ORIGIN_X));
    g->a = obj16(g, ORIGIN_Y);
    set_ram16(g, slot + OBJ_Y, g->a);
}

ROUTINE(spawn_weapon_get_burst) {
    uint8_t param = (uint8_t)g->a;
    uint16_t slot;
    find_effect_slot(g);
    slot = new_effect(g, 0x10u);
    set_ram8(g, slot + OBJ_PARAM, param);
    set_ram8(g, slot + OBJ_ATTR, 0x3Du);
    set_ram8(g, slot + OBJ_TILE_BASE, 0u);
    set_ram8(g, slot + OBJ_STATE, 0u);
    set_ram16(g, slot + OBJ_SUB_STATE, 0u);
    place_effect(g, slot);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(weapon_get_demo) {
    g->x = obj8(g, STEP);
    switch (g->x) {
    case 0x0u: weapon_get_demo_start(g); break;
    case 0x2u: weapon_get_demo_flash(g); break;
    case 0x4u: weapon_get_demo_land(g); break;
    case 0x6u: weapon_get_demo_press_shoot(g); break;
    case 0x8u: weapon_get_demo_watch_shot(g); break;
    case 0xAu: weapon_get_demo_wait(g); break;
    default: break;
    }
}

ROUTINE(weapon_get_demo_start) {
    set_obj8(g, TIMER, 0x1Fu);
    set_fixed_colour(g, 0x1Fu);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x81u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x15u);
    set_step_of_part(g, 2u);
}

ROUTINE(weapon_get_demo_flash) {
    uint8_t level = obj8(g, TIMER);
    set_a8(g, level);
    if ((level & 0x80u) == 0u) {
        set_fixed_colour(g, level);
        set_timer(g, (uint8_t)(level - 1u));
        return;
    }
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    start_weapon_demo_player(g);
    set_ram8(g, WRAM_PLAYER_ATTR, 0x72u);
    set_a8(g, 0xC2u);
    start_message(g);
    set_step_of_part(g, 4u);
}

ROUTINE(weapon_get_demo_land) {
    update_weapon_demo_player(g);
    g->a = 0x00A0u;
    if (0x00A0u >= ram16(g, WRAM_PLAYER_Y)) {
        return;
    }
    set_ram16(g, WRAM_PLAYER_Y, 0x00A0u);
    g->a = ram16(g, WRAM_PLAYER_X);
    set_ram16(g, WRAM_PLAYER_LAST_X, g->a);
    set_ram8(g, WRAM_PLAYER_TERRAIN_TOUCH, 4u);
    set_obj8(g, TIMER, 0x3Cu);
    set_obj8(g, COUNTER, 2u);
    set_step_of_part(g, 6u);
}

static void hold_buttons(Game *g, uint8_t buttons) {
    set_ram8(g, WRAM_PLAYER_PAD_HELD + 1u, (uint8_t)(ram8(g, WRAM_PLAYER_PAD_HELD + 1u) | buttons));
    set_ram8(g, WRAM_PLAYER_PAD_LAST + 1u, (uint8_t)(ram8(g, WRAM_PLAYER_PAD_LAST + 1u) | buttons));
}

static void set_buttons(Game *g, uint8_t buttons) {
    set_a8(g, buttons);
    set_ram8(g, WRAM_PLAYER_PAD_HELD + 1u, buttons);
    set_ram8(g, WRAM_PLAYER_PAD_LAST + 1u, buttons);
}

ROUTINE(weapon_get_demo_press_shoot) {
    if (count_down(g, TIMER)) {
        set_ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u, 0x40u);
        set_a8(g, ram8(g, WRAM_PLAYER_WEAPON));
        if ((uint8_t)g->a == 2u) {
            set_a8(g, 0x08u);
            hold_buttons(g, 0x08u);
        }
        set_timer(g, 0x96u);
        set_step_of_part(g, 8u);
    }
    update_weapon_demo_player(g);
}

ROUTINE(weapon_get_demo_watch_shot) {
    uint8_t weapon = ram8(g, WRAM_PLAYER_WEAPON);
    bool next = true;
    set_a8(g, weapon);
    if (weapon == 0x0Cu || weapon == 0x04u) {
        set_buttons(g, 0x40u);
    }
    set_ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u, 0u);
    set_a8(g, ram8(g, WRAM_PLAYER_WEAPON));
    if ((uint8_t)g->a == 2u) {
        set_a8(g, 0x08u);
        hold_buttons(g, 0x08u);
    }
    set_a8(g, ram8(g, WRAM_PLAYER_SHOT_COUNT));
    if ((uint8_t)g->a != 0u) {
        next = count_down(g, TIMER);
    }
    if (next) {
        set_ram8(g, WRAM_PLAYER_PAD_HELD + 1u, 0u);
        set_ram8(g, WRAM_PLAYER_PAD_LAST + 1u, 0u);
        if (count_down(g, COUNTER)) {
            set_obj8(g, TIMER, 0x78u);
            set_step_of_part(g, 0x0Au);
        } else {
            set_a8(g, (uint8_t)(obj8(g, WEAPON) + 0xC2u));
            g->dp = 0u;
            start_message(g);
            g->dp = WEAPON_GET_PAGE;
            set_timer(g, ram8(g, WRAM_PLAYER_WEAPON) == 0x04u ? 0x78u : 0x3Cu);
            set_step_of_part(g, 6u);
        }
    }
    update_weapon_demo_player(g);
}

ROUTINE(weapon_get_demo_wait) {
    if (count_down(g, TIMER)) {
        set_mode(g, 0x0Eu);
        set_obj8(g, STEP, 0u);
    }
    update_weapon_demo_player(g);
}

ROUTINE(weapon_get_leave) {
    g->y = 2u;
    sound_fade_out(g);
    g->dp = 0u;
    fade_out(g);
    g->dp = 0u;
    set_a8(g, 8u);
    task_stop_mask(g);
    g->dp = WEAPON_GET_PAGE;
    set_ram8(g, WRAM_STAGE, obj8(g, WEAPON));
    set_ram8(g, WRAM_PLAYER_CHARGE_OFF, 0u);
    set_a8(g, 1u);
    set_obj8(g, DONE, 1u);
}

ROUTINE(weapon_get_yield) {
    uint16_t page = g->dp;
    g->dp = 0u;
    yield_task(g);
    g->dp = page;
}

ROUTINE(spawn_weapon_get_armour) {
    uint16_t slot;
    find_effect_slot(g);
    slot = new_effect(g, 0x10u);
    set_ram8(g, slot + OBJ_PARAM, (uint8_t)(obj8(g, COUNTER) + 0x2Eu));
    set_ram8(g, slot + OBJ_ATTR, 0x3Bu);
    set_ram8(g, slot + OBJ_TILE_BASE, obj8(g, ICON_TILE_HIGH));
    set_ram8(g, slot + OBJ_STATE, 0u);
    set_ram8(g, slot + OBJ_SUB_STATE, 0x16u);
    set_ram8(g, slot + OBJ_STEP, 0u);
    set_ram16(g, slot + OBJ_SPAWN_FLAG, g->dp);
    place_effect(g, slot);
}

ROUTINE(spawn_weapon_get_streak) {
    uint16_t angle = (uint16_t)((obj16(g, STREAK_TURN) & 0xFFu) + obj16(g, STREAK_ANGLE));
    uint16_t slot;
    g->a = angle;
    set_obj16(g, STREAK_ANGLE, angle);
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER) & 1u);
    if ((uint8_t)g->a != 0u) {
        return;
    }
    set_a8(g, obj8(g, STREAKS));
    if ((uint8_t)g->a < 0x10u) {
        find_effect_slot(g);
        if (g->z) {
            slot = new_effect(g, 0x42u);
            set_ram8(g, slot + OBJ_PARAM, 0u);
            set_ram8(g, slot + OBJ_STATE, 0u);
            set_ram16(g, slot + OBJ_SUB_STATE, 0u);
            random(g);
            g->a = (uint16_t)((g->a & 0x03FFu) - 0x0200u + obj16(g, STREAK_ANGLE));
            set_ram16(g, slot + 0x1Cu, g->a);
            set_obj16(g, STREAKS, (uint16_t)(obj16(g, STREAKS) + 1u));
        }
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(start_weapon_demo_player) {
    uint8_t weapon;
    set_obj8(g, WEAPON_COPY, obj8(g, WEAPON));
    set_ram8(g, WRAM_STAGE, 1u);
    set_ram8(g, WRAM_CHECKPOINT, 0u);
    g->dp = PLAYER_PAGE;
    set_obj8(g, PLAYER_STATE, 0u);
    set_obj8(g, PLAYER_SUB_STATE, 0u);
    set_obj8(g, PLAYER_STEP, 0u);
    set_a8(g, 0x10u);
    set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) | 0x10u);
    update_player(g);
    g->dp = PLAYER_PAGE;
    set_obj8(g, PLAYER_FACING, 0x40u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 1u);
    set_obj8(g, PLAYER_HEALTH, 0x10u);
    g->x = ram8(g, 0x0D57u);
    weapon = (uint8_t)(rom8(g, START_WEAPON_DEMO_PLAYER_DATA + g->x) + 2u);
    set_obj8(g, PLAYER_WEAPON, weapon);
    g->x = weapon;
    set_ram8(g, WRAM_SUB_TANKS + 3u + weapon, 0xFFu);
    g->y = (uint8_t)(weapon + 0x3Eu);
    set_a8(g, (uint8_t)g->y);
    queue_uploads_long(g);
    g->dp = PLAYER_PAGE;
    g->x = (uint8_t)(obj8(g, PLAYER_WEAPON) >> 1);
    set_obj8(g, PLAYER_SHOT_LIMIT, rom8(g, START_WEAPON_DEMO_PLAYER_SHOT_LIMIT + g->x));
    g->y = (uint8_t)(obj8(g, PLAYER_WEAPON) + 0x40u);
    set_a8(g, (uint8_t)g->y);
    g->x = 0x30u;
    load_palette_set_at(g);
    g->dp = PLAYER_PAGE;
    g->a = (uint16_t)(obj8(g, PLAYER_WEAPON) + 0x0100u);
    g->y = g->a;
    g->c = false;
    load_palette_set(g);
    g->dp = PLAYER_PAGE;
    set_obj16(g, PLAYER_X, 0x0040u);
    set_obj16(g, PLAYER_Y, 0u);
    set_obj16(g, PLAYER_PAD_HELD, 0u);
    set_obj16(g, PLAYER_PAD_LAST, 0u);
    set_obj16(g, PLAYER_PAD_PRESSED, 0u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, PLAYER_CHARGE_OFF, 1u);
    g->dp = WEAPON_GET_PAGE;
    set_a8(g, 0x0Eu);
    set_ram8(g, WRAM_STAGE, 0x0Eu);
}

ROUTINE(update_weapon_demo_player) {
    uint16_t page = g->dp;
    set_ram8(g, WRAM_STAGE, 1u);
    set_ram8(g, WRAM_CHECKPOINT, 0u);
    update_player(g);
    set_ram8(g, WRAM_PLAYER_ATTR, 0x72u);
    set_a8(g, 0x0Eu);
    set_ram8(g, WRAM_STAGE, 0x0Eu);
    g->dp = page;
}
