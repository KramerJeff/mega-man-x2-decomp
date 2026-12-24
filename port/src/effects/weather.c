#include "common.h"

#define WEATHER_DRIFT_SPEED OBJ_X_SPEED
#define WEATHER_FALL_SPEED OBJ_Y_SPEED
#define WEATHER_HOLD OBJ_X_ACCEL
#define WEATHER_STEPS_LEFT OBJ_Y_ACCEL
#define WEATHER_DELAY OBJ_VISIBLE
#define WEATHER_WAVE_PHASE OBJ_SPAWN_FLAG
#define WEATHER_WAVE_TIME OBJ_ANIM_STEP
#define WEATHER_WAVE_FRAME OBJ_FRAME_FLAGS
#define WEATHER_RED OBJ_Y_SUB
#define WEATHER_GREEN OBJ_Y
#define WEATHER_BLUE (OBJ_Y + 1u)
#define WEATHER_PLACE OBJ_GROUP
#define WEATHER_CLOUD OBJ_SPAWN_FLAG

#define SCENE_KIND WRAM_SCENE_VARS
#define SCENE_RAINING (WRAM_SCENE_VARS + 2u)
#define QUEUE (WRAM_BOSS_VARS + 64u)
#define QUEUE_HEAD (WRAM_BOSS_VARS + 80u)
#define QUEUE_TAIL (WRAM_BOSS_VARS + 81u)
#define CHANGING (WRAM_BOSS_VARS + 82u)
#define CURRENT (WRAM_BOSS_VARS + 83u)
#define COLOURS (WRAM_BOSS_VARS + 84u)
#define NEXT_WAIT (WRAM_BOSS_VARS + 96u)
#define WANTED 0x0000u

#define MIST_TRAIL (WRAM_AGILE_TRAIL_HEIGHTS + 68u)
#define TRAIL_END (WRAM_AGILE_TRAIL_HEIGHTS + 134u)
#define BACK_TRAIL (WRAM_AGILE_TRAIL_HEIGHTS + 204u)
#define TRAIL_END_BACK 0x1D10Eu

static void set_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
    set_obj8(g, OBJ_PARAM, step);
}

static void change_bits(Game *g, uint32_t at, uint8_t clear, uint8_t set) {
    set_ram8(g, at, (uint8_t)((ram8(g, at) & ~clear) | set));
}

static void set_layers(Game *g, uint8_t main_layers, uint8_t sub_layers) {
    change_bits(g, WRAM_MAIN_LAYERS, 0x1Du, 0u);
    change_bits(g, WRAM_SUB_LAYERS, 0x1Du, 0u);
    change_bits(g, WRAM_MAIN_LAYERS, 0u, main_layers);
    change_bits(g, WRAM_SUB_LAYERS, 0u, sub_layers);
}

static void set_blend(Game *g, uint8_t select, uint8_t math) {
    set_ram8(g, WRAM_COLOUR_SELECT, select);
    set_ram8(g, WRAM_COLOUR_MATH, math);
}

static void count_down_hold(Game *g) {
    if (obj8(g, WEATHER_HOLD) != 0u) {
        add_obj8(g, WEATHER_HOLD, -1);
    }
}

static void copy_table(Game *g, uint32_t table, uint16_t target) {
    for (uint32_t i = 0; i < 7u; i++) {
        set_ram8(g, target + i, table8(g, table, (uint16_t)i));
    }
    g->y = (uint16_t)((target + 7u) & 0xFFu);
}

ROUTINE(weather_remove) {
    narrow_index(g);
    remove_object(g);
}

ROUTINE(queue_weather) {
    uint8_t tail = ram8(g, QUEUE_TAIL);
    if ((uint8_t)((tail + 1u) & 0x0Fu) != ram8(g, QUEUE_HEAD)) {
        uint8_t last = ram8(g, QUEUE + tail);
        uint8_t wanted = ram8(g, WANTED);
        uint8_t at = (uint8_t)(tail + 1u);
        bool add = last != wanted;
        if (add) {
            bool low = (uint8_t)(last - 4u) & 0x80u;
            bool high_wanted = !((uint8_t)(wanted - 8u) & 0x80u);
            bool between = (low && high_wanted) || (!low && !((uint8_t)(last - 8u) & 0x80u));
            if (!low && !between) {
                add = false;
            } else if (between) {
                if ((uint8_t)((at + 1u) & 0x0Fu) == ram8(g, QUEUE_HEAD)) {
                    add = false;
                } else {
                    set_ram8(g, QUEUE + (at & 0x0Fu), low ? 4u : 6u);
                    at = (uint8_t)((at & 0x0Fu) + 1u);
                    if (!low && high_wanted) {
                        at--;
                    }
                }
            }
        }
        if (add) {
            at &= 0x0Fu;
            set_ram8(g, QUEUE + at, wanted);
            set_ram8(g, QUEUE_TAIL, at);
        }
    }
    set_ram16(g, NEXT_WAIT, 0x0258u);
}

ROUTINE(set_weather_palette) {
    for (uint32_t i = 0; i < 0x0Cu; i += 3u) {
        uint16_t blue = (uint16_t)((uint8_t)(ram8(g, COLOURS + 2u + i) << 2) << 8);
        set_ram16(g, 0x0000u, blue);
        uint16_t green = (uint16_t)((ram8(g, COLOURS + 1u + i) << 8) >> 3);
        set_ram16(g, 0x0000u, (uint16_t)(green | blue));
        uint16_t colour = (uint16_t)(ram8(g, COLOURS + i) | green | blue);
        set_ram16(g, WRAM_PALETTE + g->y, colour);
        g->y = (uint16_t)((g->y + 2u) & 0xFFu);
    }
    g->x = 0x0Cu;
}

ROUTINE(clear_weather_palette) {
    for (uint32_t i = 0; i < 0x0Cu; i++) {
        set_ram8(g, COLOURS + i, 0u);
    }
}

static void put_hdma_line(Game *g, uint16_t lines) {
    set_ram16(g, 0x0952u + g->x, lines);
    set_ram16(g, 0x0972u + g->x, lines);
}

static void put_hdma_source(Game *g) {
    uint16_t source = (uint16_t)(0xD044u + ram16(g, 0x0000u));
    set_ram16(g, 0x0953u + g->x, source);
    set_ram16(g, 0x0973u + g->x, (uint16_t)(source + 0x0088u));
    g->x = (uint16_t)(g->x + 3u);
}

ROUTINE(set_weather_hdma) {
    set_ram16(g, 0x0000u, (obj8(g, WEATHER_WAVE_FRAME) & 1u) ? 0x0044u : 0u);
    g->x = 0x14u;
    uint16_t left = 0x00E0u;
    while (left >= 0x21u) {
        if (left >= 0x00E0u) {
            left = 0x00E0u;
        }
        g->y = left;
        put_hdma_line(g, 0x00A0u);
        put_hdma_source(g);
        left = (uint16_t)(g->y - 0x20u);
    }
    put_hdma_line(g, left | 0x0080u);
    put_hdma_source(g);
    put_hdma_line(g, 0u);
}

static uint16_t wave_half(const Game *g) {
    return (obj8(g, WEATHER_WAVE_FRAME) & 1u) ? 0x0044u : 0u;
}

static void start_wave(Game *g) {
    g->x = wave_half(g);
    set_ram16(g, TRAIL_END + g->x, 0u);
    set_ram16(g, TRAIL_END_BACK + g->x, 0u);
    set_ram16(g, 0x0000u, 0x0020u);
    g->y = obj16(g, WEATHER_WAVE_PHASE) & 0x1Fu;
}

static bool next_wave_point(Game *g) {
    g->y = (uint16_t)((g->y + 1u) & 0x1Fu);
    g->x = (uint16_t)(g->x + 2u);
    set_ram16(g, 0x0000u, (uint16_t)(ram16(g, 0x0000u) - 1u));
    return !(ram16(g, 0x0000u) & 0x8000u);
}

static void advance_wave(Game *g, uint16_t period) {
    set_obj16(g, WEATHER_WAVE_TIME, (uint16_t)(obj16(g, WEATHER_WAVE_TIME) - 1u));
    if (obj16(g, WEATHER_WAVE_TIME) == 0u) {
        set_obj16(g, WEATHER_WAVE_TIME, period);
        set_obj16(g, WEATHER_WAVE_PHASE, (uint16_t)(obj16(g, WEATHER_WAVE_PHASE) + 1u));
    }
}

ROUTINE(build_mist_wave) {
    start_wave(g);
    do {
        uint16_t x = (uint16_t)((ram16(g, WRAM_CAMERA_X) >> 1) + table16(g, BUILD_MIST_WAVE_DATA, g->y)
                                + obj16(g, OBJ_X));
        set_ram16(g, MIST_TRAIL + g->x, x & 0xFFu);
    } while (next_wave_point(g));
    advance_wave(g, 3u);
}

ROUTINE(build_heat_wave) {
    start_wave(g);
    do {
        set_ram16(g, MIST_TRAIL + g->x,
                  (uint16_t)((table16(g, BUILD_HEAT_WAVE_DATA_2, g->y) & 0x0Fu) + ram16(g, WRAM_CAMERA_X)));
        uint16_t depth = table16(g, BUILD_HEAT_WAVE_DATA, g->y) & 0x0Fu;
        set_ram16(g, 0x0004u, depth);
        set_ram16(g, 0x0002u, obj16(g, WEATHER_STEPS_LEFT) & 0x0Fu);
        for (;;) {
            set_ram16(g, 0x0002u, (uint16_t)(ram16(g, 0x0002u) - 1u));
            if (ram16(g, 0x0002u) & 0x8000u) {
                break;
            }
            depth >>= 1;
        }
        set_ram16(g, BACK_TRAIL + g->x, (uint16_t)(depth + ram16(g, WRAM_BACK_LAYER_X)));
    } while (next_wave_point(g));
    advance_wave(g, 5u);
}

ROUTINE(choose_weather_for_place) {
    if (!((uint16_t)(ram16(g, WRAM_PLAYER_Y) - 0x0400u) & 0x8000u)) {
        set_ram8(g, WANTED, 0u);
        return;
    }
    g->x = 0u;
    g->y = table8(g, CHOOSE_WEATHER_FOR_PLACE_DATA_2, 0u);
    for (;;) {
        uint16_t edge = table16(g, CHOOSE_WEATHER_FOR_PLACE_DATA, g->x);
        if (edge & 0x8000u) {
            return;
        }
        if (!((uint16_t)(edge - ram16(g, WRAM_PLAYER_X)) & 0x8000u)) {
            break;
        }
        g->y = table8(g, CHOOSE_WEATHER_FOR_PLACE_DATA_2, g->x);
        g->x = (uint8_t)(g->x + 3u);
    }
    set_ram8(g, WANTED, (uint8_t)g->y);
    g->y = (uint8_t)((random8(g) & 3u) + ram8(g, WANTED));
    set_ram8(g, WANTED, table8(g, CHOOSE_WEATHER_FOR_PLACE_DATA_3, g->y));
}

ROUTINE(weather_plain_hold) {
    count_down_hold(g);
}

ROUTINE(weather_plain_ready) {
    set_step(g, 4u);
    weather_plain_hold(g);
}

ROUTINE(weather_plain_begin) {
    set_ram8(g, SCENE_KIND, 1u);
    set_step(g, 2u);
    set_obj8(g, WEATHER_WAVE_FRAME, 0u);
    set_obj8(g, WEATHER_DELAY, 1u);
    set_layers(g, 0x11u, 0u);
    set_blend(g, 0u, 0u);
    set_obj8(g, WEATHER_HOLD, 0x14u);
    weather_plain_ready(g);
}

ROUTINE(weather_plain_end) {
    set_step(g, 0u);
}

ROUTINE(weather_plain_nothing) {
    (void)g;
}

ROUTINE(weather_plain) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: weather_plain_begin(g); break;
    case 2u: weather_plain_ready(g); break;
    case 4u: weather_plain_hold(g); break;
    case 6u: weather_plain_end(g); break;
    case 8u: weather_plain_nothing(g); break;
    default: break;
    }
}

static void show_sun(Game *g) {
    set_ram8(g, WRAM_FIXED_RED, obj8(g, WEATHER_RED));
    set_ram8(g, WRAM_FIXED_GREEN, obj8(g, WEATHER_GREEN));
    set_ram8(g, WRAM_FIXED_BLUE, (uint8_t)(obj8(g, WEATHER_BLUE) >> 1));
}

static void change_sun(Game *g, int amount) {
    add_obj8(g, WEATHER_RED, amount);
    add_obj8(g, WEATHER_GREEN, amount);
    add_obj8(g, WEATHER_BLUE, amount);
    show_sun(g);
}

static void drift(Game *g) {
    set_obj16(g, OBJ_X_SUB, (uint16_t)(obj16(g, WEATHER_DRIFT_SPEED) + obj16(g, OBJ_X_SUB)));
}

static void show_wave(Game *g) {
    set_weather_hdma(g);
    set_obj16(g, WEATHER_WAVE_FRAME, obj16(g, WEATHER_WAVE_FRAME) ^ 1u);
    narrow_index(g);
}

ROUTINE(weather_sun_shimmer) {
    drift(g);
    build_heat_wave(g);
    show_wave(g);
}

ROUTINE(weather_sun_hold) {
    show_sun(g);
    count_down_hold(g);
    weather_sun_shimmer(g);
}

ROUTINE(weather_sun_brighten) {
    if (obj8(g, WEATHER_STEPS_LEFT) == 0u) {
        set_ram8(g, CHANGING, 0u);
        set_step(g, 4u);
        weather_sun_hold(g);
        return;
    }
    if (!(ram8(g, WRAM_FRAME_COUNTER) & 3u)) {
        change_sun(g, 1);
        add_obj8(g, WEATHER_STEPS_LEFT, -1);
    }
    weather_sun_shimmer(g);
}

ROUTINE(weather_sun_begin) {
    set_ram8(g, SCENE_KIND, 0u);
    set_step(g, 2u);
    set_ram8(g, CHANGING, 2u);
    set_obj8(g, WEATHER_WAVE_FRAME, 0u);
    set_obj8(g, WEATHER_DELAY, 1u);
    set_layers(g, 0x11u, 0u);
    set_blend(g, 0u, 0x13u);
    set_obj8(g, WEATHER_RED, 0u);
    set_obj8(g, WEATHER_GREEN, 0u);
    set_obj8(g, WEATHER_BLUE, 0u);
    set_obj16(g, WEATHER_WAVE_PHASE, 0u);
    set_obj16(g, WEATHER_WAVE_TIME, 3u);
    copy_table(g, WEATHER_SUN_BEGIN_DATA, 0x08DFu);
    copy_table(g, WEATHER_SUN_BEGIN_DATA_2, 0x08E6u);
    set_obj8(g, WEATHER_STEPS_LEFT, 0x0Cu);
    set_obj8(g, WEATHER_HOLD, 0x14u);
    weather_sun_brighten(g);
}

ROUTINE(weather_sun_fade) {
    set_ram8(g, CHANGING, 1u);
    if (obj8(g, WEATHER_STEPS_LEFT) == 0x0Cu) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_step(g, 0u);
        set_ram8(g, CHANGING, 0u);
        set_ram8(g, WRAM_HDMA_CHANNELS + 14u, 0u);
        set_ram8(g, WRAM_HDMA_CHANNELS + 21u, 0u);
        return;
    }
    if (!(ram8(g, WRAM_FRAME_COUNTER) & 3u)) {
        add_obj8(g, WEATHER_STEPS_LEFT, 1);
        change_sun(g, -1);
    }
    weather_sun_shimmer(g);
}

ROUTINE(weather_sun) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: weather_sun_begin(g); break;
    case 2u: weather_sun_brighten(g); break;
    case 4u: weather_sun_hold(g); break;
    case 6u: weather_sun_fade(g); break;
    case 8u: weather_sun_shimmer(g); break;
    default: break;
    }
}

static void begin_shade(Game *g, uint8_t brightness) {
    set_obj8(g, WEATHER_WAVE_FRAME, 0u);
    set_obj8(g, WEATHER_DELAY, 1u);
    set_layers(g, 0x11u, 0u);
    set_blend(g, 0u, 0x13u);
    set_ram8(g, WRAM_BRIGHTNESS, brightness);
    set_obj8(g, WEATHER_STEPS_LEFT, 6u);
    set_obj8(g, WEATHER_HOLD, 0x3Cu);
}

ROUTINE(weather_darken_hold) {
    set_ram8(g, CHANGING, 0u);
    count_down_hold(g);
}

ROUTINE(weather_darken_step) {
    if (obj8(g, WEATHER_STEPS_LEFT) == 0u) {
        set_step(g, 4u);
        weather_darken_hold(g);
        return;
    }
    if (!(ram8(g, WRAM_FRAME_COUNTER) & 3u)) {
        add_ram8(g, WRAM_BRIGHTNESS, -1);
        add_obj8(g, WEATHER_STEPS_LEFT, -1);
    }
}

ROUTINE(weather_darken_begin) {
    set_ram8(g, SCENE_KIND, 1u);
    set_step(g, 2u);
    set_ram8(g, CHANGING, 2u);
    begin_shade(g, 0x0Fu);
    weather_darken_step(g);
}

ROUTINE(weather_darken_end) {
    set_step(g, 0u);
}

ROUTINE(weather_darken_nothing) {
    (void)g;
}

ROUTINE(weather_darken) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: weather_darken_begin(g); break;
    case 2u: weather_darken_step(g); break;
    case 4u: weather_darken_hold(g); break;
    case 6u: weather_darken_end(g); break;
    case 8u: weather_darken_nothing(g); break;
    default: break;
    }
}

ROUTINE(weather_lighten_hold) {
    set_ram8(g, CHANGING, 0u);
    count_down_hold(g);
}

ROUTINE(weather_lighten_ready) {
    set_step(g, 4u);
    weather_lighten_hold(g);
}

ROUTINE(weather_lighten_begin) {
    set_ram8(g, SCENE_KIND, 1u);
    set_step(g, 2u);
    begin_shade(g, 9u);
    weather_lighten_ready(g);
}

ROUTINE(weather_lighten_step) {
    uint8_t left = obj8(g, WEATHER_STEPS_LEFT);
    set_ram8(g, CHANGING, left);
    if (left == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_step(g, 0u);
    } else if (!(ram8(g, WRAM_FRAME_COUNTER) & 3u)) {
        add_obj8(g, WEATHER_STEPS_LEFT, -1);
        add_ram8(g, WRAM_BRIGHTNESS, 1);
    }
}

ROUTINE(weather_lighten) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: weather_lighten_begin(g); break;
    case 2u: weather_lighten_ready(g); break;
    case 4u: weather_lighten_hold(g); break;
    case 6u: weather_lighten_step(g); break;
    case 8u: weather_darken_nothing(g); break;
    default: break;
    }
}

static void scroll_rain(Game *g) {
    set_obj16(g, OBJ_Y_SUB, (uint16_t)(obj16(g, WEATHER_FALL_SPEED) + obj16(g, OBJ_Y_SUB)));
    set_ram16(g, WRAM_BG3_Y, obj16(g, OBJ_Y) & 0xFFu);
    drift(g);
    set_ram16(g, WRAM_BG3_X, (uint16_t)((ram16(g, WRAM_CAMERA_X) >> 1) + obj16(g, OBJ_X)) & 0xFFu);
}

ROUTINE(weather_rain_hold) {
    set_ram8(g, CHANGING, 0u);
    count_down_hold(g);
    scroll_rain(g);
}

ROUTINE(weather_rain_nothing) {
    (void)g;
}

static bool delay_over(Game *g) {
    add_obj8(g, WEATHER_DELAY, -1);
    if (obj8(g, WEATHER_DELAY) != 0u) {
        return false;
    }
    set_obj8(g, WEATHER_DELAY, 2u);
    return true;
}

static bool fade_colours(Game *g, uint8_t target, bool in) {
    g->y = target;
    set_weather_palette(g);
    set_ram8(g, 0x0000u, 0u);
    for (g->x = 0u; g->x != 0x0Cu; g->x++) {
        uint8_t level = ram8(g, COLOURS + g->x);
        uint8_t goal = in ? table8(g, WEATHER_RAIN_FADE_IN_DATA, g->x) : 0u;
        if (level != goal) {
            if (in) {
                set_ram8(g, CHANGING, 1u);
            }
            set_ram8(g, COLOURS + g->x, (uint8_t)(in ? level + 1u : level - 1u));
            add_ram8(g, 0x0000u, 1);
        }
    }
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    return ram8(g, 0x0000u) == 0u;
}

ROUTINE(weather_rain_fade_in) {
    set_ram8(g, SCENE_RAINING, 1u);
    if (!delay_over(g) || !fade_colours(g, 0x1Au, true)) {
        scroll_rain(g);
        return;
    }
    set_step(g, 4u);
    set_ram8(g, SCENE_RAINING, 0u);
    weather_rain_hold(g);
}

ROUTINE(weather_rain_begin) {
    set_ram8(g, SCENE_KIND, 3u);
    set_step(g, 2u);
    set_ram8(g, CHANGING, 2u);
    set_obj8(g, WEATHER_WAVE_FRAME, 0u);
    set_layers(g, 0x19u, 0x04u);
    set_blend(g, 2u, 0x13u);
    set_ram8(g, WRAM_BG3_MAP, 0x0Cu);
    set_obj8(g, WEATHER_DELAY, 1u);
    clear_weather_palette(g);
    set_ram16(g, WRAM_BG3_Y, 0x0100u);
    set_obj16(g, WEATHER_DRIFT_SPEED, 0x0100u);
    set_obj16(g, WEATHER_FALL_SPEED, 0xFF00u);
    set_obj16(g, OBJ_X_SUB, 0u);
    set_obj16(g, WEATHER_STEPS_LEFT, 0u);
    find_enemy_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        count_slot(g, slot, 0x02u);
        set_slot8(g, slot, OBJ_PARAM, 3u);
        set_obj16(g, WEATHER_CLOUD, slot);
        set_obj8(g, WEATHER_HOLD, 0x14u);
        slot = obj16(g, WEATHER_CLOUD);
        set_slot8(g, slot, OBJ_PARAM, 2u);
        set_slot8(g, slot, 1u, 0u);
        set_slot8(g, slot, 2u, 0u);
        set_slot8(g, slot, 3u, 0u);
        set_obj16(g, WEATHER_DRIFT_SPEED, 0x0100u);
        set_obj16(g, WEATHER_FALL_SPEED, 0xFF00u);
        add_obj8(g, WEATHER_STEPS_LEFT, 1);
        g->x = 0xFF00u;
    }
    narrow_index(g);
    weather_rain_fade_in(g);
}

static void end_rain(Game *g) {
    set_ram8(g, CHANGING, 1u);
    if (obj8(g, WEATHER_STEPS_LEFT) != 0u) {
        uint16_t cloud = obj16(g, WEATHER_CLOUD);
        set_slot16(g, cloud, 0u, 0u);
        set_slot16(g, cloud, 2u, 0u);
        set_slot16(g, cloud, 3u, 0u);
        g->x = cloud & 0xFFu;
        g->y &= 0xFFu;
        set_ram8(g, SCENE_RAINING, 0u);
    }
    set_layers(g, 0x11u, 0u);
    set_blend(g, 0u, 0u);
    set_ram8(g, WRAM_BG3_MAP, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_step(g, 0u);
    set_ram8(g, CHANGING, 0u);
}

ROUTINE(weather_rain_fade_out) {
    set_ram8(g, CHANGING, 1u);
    set_ram8(g, SCENE_RAINING, 1u);
    if (!delay_over(g) || !fade_colours(g, 0x1Au, false)) {
        scroll_rain(g);
        return;
    }
    end_rain(g);
}

ROUTINE(weather_rain) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: weather_rain_begin(g); break;
    case 2u: weather_rain_fade_in(g); break;
    case 4u: weather_rain_hold(g); break;
    case 6u: weather_rain_fade_out(g); break;
    case 8u: weather_rain_nothing(g); break;
    default: break;
    }
}

static void wave_mist(Game *g) {
    drift(g);
    build_mist_wave(g);
    show_wave(g);
}

ROUTINE(weather_mist_hold) {
    count_down_hold(g);
    wave_mist(g);
}

ROUTINE(weather_mist_nothing) {
    narrow_index(g);
}

ROUTINE(weather_mist_fade_in) {
    if (!delay_over(g) || !fade_colours(g, 0x12u, true)) {
        wave_mist(g);
        return;
    }
    set_ram8(g, CHANGING, 0u);
    set_step(g, 4u);
    weather_mist_hold(g);
}

ROUTINE(weather_mist_begin) {
    set_ram8(g, SCENE_KIND, 2u);
    set_step(g, 2u);
    set_ram8(g, CHANGING, 2u);
    set_obj8(g, WEATHER_WAVE_FRAME, 0u);
    set_layers(g, 0x11u, 0x04u);
    set_blend(g, 2u, 0x13u);
    set_obj8(g, WEATHER_DELAY, 1u);
    clear_weather_palette(g);
    set_ram16(g, WRAM_BG3_Y, 0u);
    set_obj16(g, WEATHER_DRIFT_SPEED, 0x0020u);
    set_obj16(g, WEATHER_WAVE_PHASE, 0u);
    set_obj16(g, WEATHER_WAVE_TIME, 3u);
    copy_table(g, WEATHER_MIST_BEGIN_DATA, 0x08DFu);
    set_obj8(g, WEATHER_HOLD, 0x14u);
    weather_mist_fade_in(g);
}

ROUTINE(weather_mist_fade_out) {
    set_ram8(g, CHANGING, 1u);
    if (delay_over(g) && fade_colours(g, 0x12u, false)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_step(g, 0u);
        set_ram8(g, CHANGING, 0u);
        set_ram8(g, WRAM_HDMA_CHANNELS + 14u, 0u);
    }
    wave_mist(g);
}

ROUTINE(weather_mist) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: weather_mist_begin(g); break;
    case 2u: weather_mist_fade_in(g); break;
    case 4u: weather_mist_hold(g); break;
    case 6u: weather_mist_fade_out(g); break;
    case 8u: weather_mist_nothing(g); break;
    default: break;
    }
}

static void pick_next(Game *g) {
    if (obj8(g, OBJ_STEP) == 0u) {
        g->x = ram8(g, QUEUE_HEAD);
        set_obj8(g, OBJ_SUB_STATE, ram8(g, QUEUE + g->x));
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    if (ram8(g, CHANGING) != 0u || obj8(g, WEATHER_HOLD) != 0u || ram8(g, QUEUE_HEAD) == ram8(g, QUEUE_TAIL)) {
        return;
    }
    uint8_t next = (uint8_t)(ram8(g, QUEUE_HEAD) + 1u);
    g->y = ram8(g, QUEUE + next);
    set_ram8(g, QUEUE_HEAD, next & 0x0Fu);
    if (g->y != obj8(g, OBJ_SUB_STATE)) {
        set_step(g, 6u);
    }
}

static void choose_next(Game *g) {
    set_obj8(g, OBJ_STEP, obj8(g, OBJ_PARAM));
    if (ram16(g, NEXT_WAIT) != 0u) {
        set_ram16(g, NEXT_WAIT, (uint16_t)(ram16(g, NEXT_WAIT) - 1u));
    }
    choose_weather_for_place(g);
    g->x &= 0xFFu;
    bool moved = g->x != obj8(g, WEATHER_PLACE);
    set_obj8(g, WEATHER_PLACE, (uint8_t)g->x);
    if (moved) {
        g->x = ram8(g, QUEUE_HEAD);
        uint8_t kind = ram8(g, QUEUE + g->x);
        if (kind == 4u || kind == 6u) {
            g->x = (uint8_t)(g->x + 1u);
        }
        set_ram8(g, QUEUE_TAIL, g->x & 0x0Fu);
        queue_weather(g);
    } else if (ram16(g, NEXT_WAIT) == 0u) {
        set_ram16(g, NEXT_WAIT, 0x0258u);
        queue_weather(g);
    }
    pick_next(g);
}

ROUTINE(weather_run) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x58u) {
        set_obj8(g, OBJ_STEP, 8u);
    } else {
        choose_next(g);
    }
    set_ram8(g, CURRENT, obj8(g, OBJ_SUB_STATE));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: weather_plain(g); break;
    case 0x2u: weather_sun(g); break;
    case 0x4u: weather_darken(g); break;
    case 0x6u: weather_lighten(g); break;
    case 0x8u: weather_rain(g); break;
    case 0xAu: weather_mist(g); break;
    default: break;
    }
}

ROUTINE(weather_start) {
    for (uint16_t slot = 0x1818u; slot < 0x1D18u; slot = (uint16_t)(slot + 0x20u)) {
        if (ram16(g, slot + OBJ_ACTIVE) == 0u) {
            continue;
        }
        set_ram16(g, 0x0000u, g->dp);
        if (slot != g->dp && ram8(g, slot + OBJ_TYPE) == 0x19u) {
            g->x = slot;
            weather_remove(g);
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_ram8(g, SCENE_KIND, 1u);
    set_ram8(g, CHANGING, 0u);
    set_ram8(g, QUEUE_HEAD, 0u);
    set_ram8(g, QUEUE_TAIL, 0u);
    set_ram8(g, CURRENT, 0u);
    set_ram8(g, QUEUE, 0u);
    set_ram8(g, SCENE_RAINING, 0u);
    set_ram16(g, NEXT_WAIT, 1u);
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        count_slot(g, slot, 0x19u);
        set_slot16(g, slot, 0x37u, g->dp);
    }
    narrow_index(g);
    weather_run(g);
}

ROUTINE(update_weather) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: weather_start(g); break;
    case 2u: weather_run(g); break;
    default: break;
    }
    if (!((uint16_t)(ram16(g, WRAM_PLAYER_X) - 0x1780u) & 0x8000u)) {
        weather_remove(g);
    }
}
