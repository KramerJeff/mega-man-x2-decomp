#include "common.h"

#define CENTRE_X 0x91u
#define LINE_TOP 0x93u
#define LINE_BOTTOM 0x95u
#define LINE_TABLE 0x97u
#define OUTER_RADIUS 0x99u
#define SAVED_COLOUR 0x9Au
#define STAGE_FLAG 0x1EAAu
#define SPARE_LAYER 0x1FABu
#define MAIN_LAYERS_REGISTER 0x212Cu
#define OBJ_WINDOW_LOGIC 0x212Bu
#define SAVED_WINDOW 0x1CD40u
#define SAVED_HDMA (SAVED_WINDOW + 0x0Cu)
#define INNER_RADII (WRAM_SHOT_BUFFERS + 0x200u)
#define OUTER_RADII 0x1CC40u
#define INNER_LINES 0xB800u
#define INNER_LINES_OTHER 0xC640u
#define OUTER_LINES 0xC840u
#define OUTER_LINES_OTHER 0xCA40u
#define INNER_HDMA 0x0952u
#define OUTER_HDMA 0x095Cu
#define INNER_HEADER 0x08D1u
#define OUTER_HEADER 0x08D8u
#define WIPE_EDGES 0x0953u
#define HDMA_PAUSE_FIRST 0x31u
#define LAST_LINE 0x0200u
#define SOUND_CRUSH 0x56u
#define SOUND_WIPE 0x57u

static void go_to_step(Game *g, uint8_t step) {
    set_obj8(g, PLAYER_STEP, step);
}

static void copy_table(Game *g, uint32_t from, uint16_t to, uint16_t bytes) {
    for (uint16_t i = 0u; i < bytes; i++) {
        set_ram8(g, (uint32_t)to + i, rom8(g, from + i));
    }
}

static void narrow_x(Game *g) {
    g->x &= 0xFFu;
}

static void set_fixed_colour(Game *g, uint8_t red, uint8_t green, uint8_t blue) {
    set_ram8(g, WRAM_FIXED_RED, red);
    set_ram8(g, WRAM_FIXED_GREEN, green);
    set_ram8(g, WRAM_FIXED_BLUE, blue);
}

static void set_grey(Game *g, uint8_t level) {
    set_fixed_colour(g, level, level, level);
}

static void window_backgrounds(Game *g, uint8_t usual, uint8_t other) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    uint8_t mask = usual;
    if (stage != 7u && stage != 8u) {
        g->x = ram8(g, STAGE_FLAG);
        if (g->x != 0u) {
            mask = other;
        }
    } else {
        g->x = stage;
    }
    set_ram8(g, WRAM_WINDOW_BG12, mask);
    set_ram8(g, WRAM_WINDOW_BG34, mask);
}

static void blink_move_flag(Game *g) {
    set_obj8(g, PLAYER_MOVE_FLAGS, (uint8_t)(obj8(g, PLAYER_MOVE_FLAGS) ^ 0x04u));
}

static uint8_t grow(uint8_t value, uint8_t by, uint8_t limit, uint8_t held_at) {
    uint8_t sum = (uint8_t)(value + by);
    return sum < limit ? sum : held_at;
}

ROUTINE(spawn_giga_crush_hit) {
    find_shot_slot(g);
    if (g->z) {
        activate_slot(g);
        set_field8(g, g->x, OBJ_TYPE, 0x0Fu);
    }
    narrow_x(g);
}

ROUTINE(spawn_giga_crush_sparks) {
    for (g->y = 3u; g->y < 4u; g->y--) {
        find_shot_effect_slot(g);
        if (!g->z) {
            break;
        }
        activate_slot(g);
        set_field8(g, g->x, OBJ_TYPE, 0u);
        set_field8(g, g->x, OBJ_PARAM, (uint8_t)g->y);
    }
    narrow_x(g);
}

ROUTINE(spawn_giga_crush_rays) {
    for (g->y = 1u; g->y < 2u; g->y--) {
        uint16_t count = g->y;
        find_shot_effect_slot(g);
        if (!g->z) {
            break;
        }
        set_field8(g, g->x, OBJ_ACTIVE, 0x81u);
        set_field8(g, g->x, OBJ_TYPE, 0u);
        random(g);
        set_field8(g, g->x, OBJ_PARAM, rom8(g, SPAWN_GIGA_CRUSH_RAYS_DATA + (g->a & 3u)));
        g->y = count;
    }
    narrow_x(g);
}

ROUTINE(giga_crush_begin) {
    go_to_step(g, 0x18u);
    add_ram8(g, WRAM_PAUSE_OFF, 1);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_bits(g, PLAYER_MOVE_FLAGS, 0x10u);
    set_obj16(g, PLAYER_X_SPEED, facing_right(g) ? 0x0040u : 0xFFC0u);
    set_obj16(g, PLAYER_Y_SPEED, 0x0080u);
    set_obj16(g, PLAYER_SLOPE_PUSH, 0u);
    set_obj8(g, PLAYER_SCENE_TIMER, 0x1Eu);
    set_anim_here(g, 0x79u);
    spawn_giga_crush_sparks(g);
}

ROUTINE(giga_crush_float) {
    if (count_down(g, PLAYER_SCENE_TIMER) == 0u) {
        go_to_step(g, 0x1Au);
    }
    player_move(g);
}

ROUTINE(giga_crush_darken) {
    uint8_t layers;
    go_to_step(g, 2u);
    set_obj8(g, PLAYER_TIMER, 0x7Eu);
    set_ram8(g, SAVED_WINDOW + 0x0Bu, ram8(g, WRAM_MAIN_LAYERS));
    save_window_settings(g);
    set_ram8(g, WRAM_WINDOW_OBJ, 0x20u);
    window_backgrounds(g, 0x33u, 0x03u);
    layers = (uint8_t)(ram8(g, WRAM_MAIN_LAYERS) & ~0x04u);
    set_ram8(g, WRAM_MAIN_LAYERS, layers);
    set_ram8(g, WRAM_WINDOW_MAIN, layers);
    reg_write8(g, MAIN_LAYERS_REGISTER, layers);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0x12u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x7Fu);
    set_grey(g, 0x08u);
    set_obj8(g, PLAYER_SCENE_TIMER, 0x08u);
    hdma_pause(g);
    set_ram16(g, WRAM_FREEZE_SHOTS, 0x0101u);
    set_ram16(g, WRAM_FREEZE_ENEMIES, 0x0101u);
    set_ram16(g, WRAM_FREEZE_EFFECTS, 0x0101u);
    set_ram16(g, WRAM_FREEZE_SMALL_OBJECTS, 0x0101u);
    set_obj16(g, SAVED_COLOUR, ram16(g, WRAM_PALETTE));
    set_ram16(g, WRAM_PALETTE, 0u);
    add_ram16(g, WRAM_PALETTE_DIRTY, 1);
    copy_table(g, GIGA_CRUSH_DARKEN_DATA, INNER_HEADER, 7u);
    copy_table(g, GIGA_CRUSH_DARKEN_DATA_2, INNER_HDMA, 10u);
    clear_inner_windows(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_bits(g, PLAYER_MOVE_FLAGS, 0x04u);
    play_sound_centred(g, SOUND_CRUSH);
    spawn_giga_crush_hit(g);
}

static void redraw_inner(Game *g) {
    clear_inner_circle(g);
    build_inner_circle(g);
    draw_inner_circle(g);
    blink_move_flag(g);
}

ROUTINE(giga_crush_shrink) {
    uint8_t level;
    uint8_t radius;
    redraw_inner(g);
    level = grow(obj8(g, PLAYER_SCENE_TIMER), 2u, 0x1Fu, 0x1Fu);
    set_obj8(g, PLAYER_SCENE_TIMER, level);
    set_grey(g, level);
    radius = (uint8_t)(obj8(g, PLAYER_TIMER) - 0x10u);
    set_obj8(g, PLAYER_TIMER, radius);
    if (radius < 0x30u) {
        go_to_step(g, 4u);
    }
    player_step_anim(g);
}

static uint16_t screen_line(const Game *g) {
    uint16_t line = (uint16_t)(obj16(g, PLAYER_Y) - ram16(g, WRAM_CAMERA_Y));
    return (line & 0x8000u) ? 0u : line;
}

ROUTINE(giga_crush_gather) {
    uint8_t level;
    uint8_t radius;
    redraw_inner(g);
    level = grow(obj8(g, PLAYER_SCENE_TIMER), 1u, 0x1Fu, 0x1Fu);
    set_obj8(g, PLAYER_SCENE_TIMER, level);
    set_fixed_colour(g, level, (uint8_t)((ram8(g, WRAM_FIXED_GREEN) + 3u) & 0x1Fu),
                     (uint8_t)((ram8(g, WRAM_FIXED_BLUE) + 4u) & 0x1Fu));
    radius = obj8(g, PLAYER_TIMER);
    set_obj8(g, PLAYER_TIMER, (uint8_t)(radius - 1u));
    if (radius == 0u) {
        go_to_step(g, 6u);
        set_obj8(g, PLAYER_TIMER, 0x0Au);
        set_obj16(g, LINE_TOP, (uint16_t)(screen_line(g) << 1));
        copy_table(g, GIGA_CRUSH_DARKEN_DATA_2, INNER_HDMA, 10u);
    }
    player_step_anim(g);
}

ROUTINE(giga_crush_wait) {
    if (count_down(g, PLAYER_TIMER) == 0u) {
        go_to_step(g, 8u);
        set_obj8(g, PLAYER_TIMER, 0x10u);
    }
    player_step_anim(g);
}

static void open_outer_windows(Game *g) {
    go_to_step(g, 0x0Au);
    set_grey(g, 0x1Fu);
    set_ram8(g, WRAM_WINDOW_OBJ, 0xA0u);
    window_backgrounds(g, 0xBBu, 0x0Bu);
    reg_write8(g, OBJ_WINDOW_LOGIC, 0x08u);
    set_ram8(g, SPARE_LAYER, 0x08u);
    set_obj8(g, PLAYER_TIMER, 0x08u);
    copy_table(g, GIGA_CRUSH_WIDEN_LINE_DATA, OUTER_HEADER, 7u);
    copy_table(g, GIGA_CRUSH_WIDEN_LINE_DATA_2, OUTER_HDMA, 10u);
    clear_outer_windows(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(giga_crush_widen_line) {
    uint16_t line = obj16(g, LINE_TOP);
    uint8_t centre = obj8(g, CENTRE_X);
    uint8_t width = obj8(g, PLAYER_TIMER);
    unsigned right = (unsigned)centre + width;
    set_ram8(g, WRAM_SHOT_BUFFERS + 1u + line, (uint8_t)(right > 0xFFu ? 0xFFu : right));
    set_ram8(g, WRAM_SHOT_BUFFERS + line, (uint8_t)(centre >= width ? centre - width : 0u));
    g->x = line & 0xFFu;
    set_obj8(g, PLAYER_TIMER, (uint8_t)(width + 0x10u));
    if ((unsigned)width + 0x10u > 0xFFu) {
        open_outer_windows(g);
    }
    player_step_anim(g);
}

ROUTINE(giga_crush_hold) {
    if (count_down(g, PLAYER_TIMER) == 0u) {
        go_to_step(g, 0x0Cu);
        set_obj8(g, PLAYER_TIMER, 0x20u);
        set_obj8(g, OUTER_RADIUS, 0x10u);
        set_anim_here(g, 0x7Au);
    }
    player_step_anim(g);
}

ROUTINE(giga_crush_grow) {
    uint8_t outer;
    clear_inner_circle(g);
    clear_outer_circle(g);
    build_inner_circle(g);
    build_outer_circle(g);
    draw_inner_circle(g);
    draw_outer_circle(g);
    blink_move_flag(g);
    set_obj8(g, PLAYER_TIMER, grow(obj8(g, PLAYER_TIMER), 0x16u, 0x7Fu, 0x7Fu));
    outer = grow(obj8(g, OUTER_RADIUS), 0x18u, 0x7Fu, 0x7Eu);
    set_obj8(g, OUTER_RADIUS, outer);
    if (outer == 0x7Eu) {
        go_to_step(g, 0x0Eu);
    }
    player_step_anim(g);
    spawn_giga_crush_rays(g);
}

ROUTINE(giga_crush_start_wipe) {
    go_to_step(g, 0x10u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0x20u);
    window_backgrounds(g, 0x33u, 0x03u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 7u, 0u);
    set_obj8(g, PLAYER_TIMER, 0u);
    set_obj8(g, OUTER_RADIUS, 1u);
    set_obj16(g, CENTRE_X, (uint16_t)(obj16(g, PLAYER_X) - ram16(g, WRAM_CAMERA_X)));
    copy_table(g, GIGA_CRUSH_START_WIPE_DATA, INNER_HEADER, 7u);
    copy_table(g, GIGA_CRUSH_START_WIPE_DATA_2, INNER_HDMA, 10u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    play_sound_centred(g, SOUND_WIPE);
}

static void end_wipe(Game *g) {
    go_to_step(g, 0x12u);
    set_obj8(g, PLAYER_TIMER, 0x3Cu);
    set_ram16(g, WRAM_PALETTE, obj16(g, SAVED_COLOUR));
    set_ram16(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram16(g, WRAM_FREEZE_ENEMIES, 0u);
    set_ram16(g, WRAM_FREEZE_EFFECTS, 0u);
    set_ram8(g, WRAM_FREEZE_CAMERA, 0u);
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    hdma_resume(g);
    giga_crush_restore(g);
}

ROUTINE(giga_crush_wipe) {
    uint8_t centre;
    uint8_t reach;
    uint8_t speed;
    unsigned right;
    unsigned edges = 0u;
    uint8_t high;
    uint8_t low;
    reg_write8(g, OBJ_WINDOW_LOGIC, 0u);
    centre = obj8(g, CENTRE_X);
    reach = obj8(g, PLAYER_TIMER);
    right = (unsigned)centre + reach;
    if (right > 0xFFu) {
        edges++;
    }
    high = (uint8_t)(right > 0xFFu ? 0xFFu : right);
    set_ram8(g, WIPE_EDGES + 1u, high);
    set_ram8(g, WIPE_EDGES + 4u, high);
    if (centre < reach) {
        edges++;
    }
    low = (uint8_t)(centre < reach ? 0u : centre - reach);
    set_ram8(g, WIPE_EDGES, low);
    set_ram8(g, WIPE_EDGES + 3u, low);
    set_ram8(g, 0u, (uint8_t)edges);
    if (edges == 2u) {
        end_wipe(g);
        return;
    }
    speed = obj8(g, OUTER_RADIUS);
    set_obj8(g, PLAYER_TIMER, (uint8_t)((unsigned)reach + speed > 0xFFu ? 0xFFu : reach + speed));
    set_obj8(g, OUTER_RADIUS, grow(speed, 2u, 0x10u, 0x10u));
    player_step_anim(g);
    spawn_giga_crush_rays(g);
}

ROUTINE(giga_crush_after_wipe) {
    if (count_down(g, PLAYER_TIMER) == 0u) {
        go_to_step(g, 0x14u);
    }
    player_step_anim(g);
}

ROUTINE(giga_crush_fade) {
    uint8_t level = count_down(g, PLAYER_SCENE_TIMER);
    if (level == 0u) {
        go_to_step(g, 0x16u);
        return;
    }
    set_grey(g, level);
    player_step_anim(g);
}

ROUTINE(giga_crush_end) {
    add_ram8(g, WRAM_BOSS_BEATEN, -2);
    add_ram8(g, WRAM_PAUSE_OFF, -1);
    player_to_fall(g);
}

static void fill_words(Game *g, uint32_t at, uint32_t bytes, uint16_t value) {
    for (uint32_t i = 0u; i < bytes; i += 2u) {
        set_ram16(g, at + i, value);
    }
}

ROUTINE(clear_inner_circle) {
    fill_words(g, INNER_RADII, 0xFEu, 0u);
    g->x = 0xFEu;
    g->y &= 0xFFu;
}

ROUTINE(clear_outer_circle) {
    fill_words(g, OUTER_RADII, 0xFEu, 0u);
    g->x = 0xFEu;
    g->y &= 0xFFu;
}

ROUTINE(clear_inner_windows) {
    fill_words(g, WRAM_SHOT_BUFFERS, 0x200u, 0xFF00u);
    fill_words(g, 0x10000u + INNER_LINES_OTHER, 0x200u, 0xFF00u);
    g->x = 0xFFFEu;
    g->a = 0xFF00u;
    g->db = 6u;
}

ROUTINE(clear_outer_windows) {
    fill_words(g, 0x10000u + OUTER_LINES, 0x200u, 0x00FFu);
    fill_words(g, 0x10000u + OUTER_LINES_OTHER, 0x200u, 0x00FFu);
    g->x = 0xFFFEu;
    g->a = 0x00FFu;
    g->db = 6u;
}

static void trace_circle(Game *g, uint8_t radius, uint32_t radii) {
    uint16_t across = 0u;
    uint16_t down = radius;
    uint8_t top = (uint8_t)(0x7Fu - radius);
    uint8_t bottom = 0x7Fu;
    uint16_t error = (uint16_t)(3u - 2u * radius);
    while ((uint8_t)down >= (uint8_t)across) {
        set_ram8(g, radii + 1u + top, (uint8_t)across);
        set_ram8(g, radii + 1u + bottom, (uint8_t)down);
        if (error & 0x8000u) {
            uint32_t sum = (uint32_t)(uint16_t)(across << 2) + error;
            error = (uint16_t)((sum & 0xFFFFu) + 6u + (sum >> 16));
        } else {
            uint32_t sum = (uint32_t)(uint16_t)((uint16_t)(across - down) << 2) + error;
            error = (uint16_t)((sum & 0xFFFFu) + 0x0Au + (sum >> 16));
            down--;
            top++;
        }
        across = (uint8_t)(across + 1u);
        bottom--;
    }
    g->x = bottom;
}

ROUTINE(build_inner_circle) {
    uint8_t radius = obj8(g, PLAYER_TIMER);
    if (radius == 0u) {
        draw_inner_circle(g);
        return;
    }
    trace_circle(g, radius, INNER_RADII);
}

ROUTINE(build_outer_circle) {
    uint8_t radius = obj8(g, OUTER_RADIUS);
    if (radius == 0u) {
        draw_outer_circle(g);
        return;
    }
    trace_circle(g, radius, OUTER_RADII);
}

static void set_lines(Game *g, uint16_t offset, uint8_t value) {
    set_ram8(g, 0x10000u + (uint16_t)(obj16(g, LINE_TABLE) + obj16(g, LINE_TOP) + offset), value);
    set_ram8(g, 0x10000u + (uint16_t)(obj16(g, LINE_TABLE) + obj16(g, LINE_BOTTOM) + offset), value);
}

static void draw_circle(Game *g, uint32_t radii, uint16_t table) {
    uint16_t index;
    set_obj16(g, LINE_TABLE, table);
    for (index = 0x7Fu; ram8(g, radii + index) != 0u; index--) {
        uint8_t radius = ram8(g, radii + index);
        unsigned right = (unsigned)radius + obj8(g, CENTRE_X);
        uint8_t centre = obj8(g, CENTRE_X);
        set_lines(g, 1u, (uint8_t)(right > 0xFFu ? 0xFFu : right));
        set_lines(g, 0u, (uint8_t)(centre >= radius ? centre - radius : 0u));
        circle_next_line(g);
    }
    do {
        set_lines(g, 0u, 0xFFu);
        set_lines(g, 1u, 0u);
        circle_next_line(g);
    } while (!g->z);
    g->x = index & 0xFFu;
    g->y &= 0xFFu;
}

static void place_centre(Game *g) {
    uint16_t line = screen_line(g);
    set_obj16(g, CENTRE_X, (uint16_t)(obj16(g, PLAYER_X) - ram16(g, WRAM_CAMERA_X)));
    if (line >= 0x00E0u) {
        line = 0x00E0u;
    }
    set_obj16(g, LINE_TOP, (uint16_t)(line << 1));
    set_obj16(g, LINE_BOTTOM, (uint16_t)(line << 1));
}

ROUTINE(draw_inner_circle) {
    place_centre(g);
    if (obj8(g, PLAYER_MOVE_FLAGS) & 0x04u) {
        copy_table(g, DRAW_INNER_CIRCLE_DATA, INNER_HDMA, 10u);
        draw_circle(g, INNER_RADII, INNER_LINES_OTHER);
    } else {
        copy_table(g, GIGA_CRUSH_DARKEN_DATA_2, INNER_HDMA, 10u);
        draw_circle(g, INNER_RADII, INNER_LINES);
    }
}

ROUTINE(draw_outer_circle) {
    place_centre(g);
    if (obj8(g, PLAYER_MOVE_FLAGS) & 0x04u) {
        copy_table(g, DRAW_OUTER_CIRCLE_DATA, OUTER_HDMA, 10u);
        draw_circle(g, OUTER_RADII, OUTER_LINES_OTHER);
    } else {
        copy_table(g, GIGA_CRUSH_WIDEN_LINE_DATA_2, OUTER_HDMA, 10u);
        draw_circle(g, OUTER_RADII, OUTER_LINES);
    }
}

ROUTINE(giga_crush_restore) {
    load_window_settings(g);
    set_ram8(g, WRAM_HDMA_CHANNELS, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 7u, 0u);
    clear_bits(g, PLAYER_MOVE_FLAGS, 0x10u);
}

typedef struct {
    uint32_t at;
    uint8_t saved;
} Setting;

static const Setting SETTINGS[] = {
    {WRAM_WINDOW_OBJ, 0x00u}, {WRAM_WINDOW_BG12, 0x01u}, {WRAM_WINDOW_BG34, 0x0Au}, {WRAM_SUB_LAYERS, 0x09u},
    {WRAM_WINDOW_MAIN, 0x02u}, {WRAM_COLOUR_SELECT, 0x03u}, {WRAM_COLOUR_MATH, 0x04u}, {WRAM_FIXED_RED, 0x05u},
    {WRAM_FIXED_GREEN, 0x06u}, {WRAM_FIXED_BLUE, 0x07u}, {SPARE_LAYER, 0x08u},
};

ROUTINE(save_window_settings) {
    for (uint32_t i = 0u; i < sizeof(SETTINGS) / sizeof(SETTINGS[0]); i++) {
        set_ram8(g, SAVED_WINDOW + SETTINGS[i].saved, ram8(g, SETTINGS[i].at));
    }
}

static void restore_setting(Game *g, uint32_t at, uint8_t saved) {
    set_ram8(g, at, ram8(g, SAVED_WINDOW + saved));
}

ROUTINE(load_window_settings) {
    restore_setting(g, WRAM_WINDOW_OBJ, 0x00u);
    restore_setting(g, WRAM_WINDOW_BG12, 0x01u);
    restore_setting(g, WRAM_WINDOW_BG34, 0x0Au);
    restore_setting(g, WRAM_COLOUR_SELECT, 0x03u);
    restore_setting(g, WRAM_COLOUR_MATH, 0x04u);
    restore_setting(g, WRAM_FIXED_RED, 0x05u);
    restore_setting(g, WRAM_FIXED_GREEN, 0x06u);
    restore_setting(g, WRAM_FIXED_BLUE, 0x07u);
    restore_setting(g, WRAM_MAIN_LAYERS, 0x0Bu);
    restore_setting(g, WRAM_SUB_LAYERS, 0x09u);
    restore_setting(g, WRAM_WINDOW_MAIN, 0x02u);
    reg_write8(g, MAIN_LAYERS_REGISTER, ram8(g, WRAM_WINDOW_MAIN));
    restore_setting(g, SPARE_LAYER, 0x08u);
    reg_write8(g, OBJ_WINDOW_LOGIC, ram8(g, SPARE_LAYER));
}

ROUTINE(circle_next_line) {
    uint16_t top = obj16(g, LINE_TOP);
    uint16_t bottom = obj16(g, LINE_BOTTOM);
    if (top != 0u) {
        set_obj16(g, LINE_TOP, (uint16_t)(top - 2u));
    }
    if (bottom != LAST_LINE) {
        set_obj16(g, LINE_BOTTOM, (uint16_t)(bottom + 2u));
        g->z = (uint16_t)(bottom + 2u) == 0u;
    } else {
        g->z = obj16(g, LINE_TOP) == 0u;
    }
}

ROUTINE(hdma_pause) {
    uint8_t were_on = 0u;
    for (uint8_t channel = HDMA_PAUSE_FIRST; channel != 0u; channel = (uint8_t)(channel - 7u)) {
        uint8_t on = ram8(g, WRAM_HDMA_CHANNELS + channel);
        set_ram8(g, WRAM_HDMA_CHANNELS + channel, 0u);
        were_on = (uint8_t)((were_on << 1) | (on != 0u ? 1u : 0u));
    }
    set_ram8(g, SAVED_HDMA, (uint8_t)(were_on << 1));
}

ROUTINE(hdma_resume) {
    uint8_t were_on = ram8(g, SAVED_HDMA);
    for (uint8_t channel = HDMA_PAUSE_FIRST; channel != 0u; channel = (uint8_t)(channel - 7u)) {
        if (were_on & 0x80u) {
            add_ram8(g, WRAM_HDMA_CHANNELS + channel, 1);
        }
        were_on = (uint8_t)(were_on << 1);
    }
}
