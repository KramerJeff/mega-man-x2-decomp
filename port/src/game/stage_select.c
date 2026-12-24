#include "common.h"

#define SELECT_PAGE 0x1E58u
#define ICON_PAGE 0x0D98u
#define SELECT_MODE 0x01u
#define SELECT_STEP 0x02u
#define SELECT_SUB_STEP 0x03u
#define SELECT_TIMER 0x26u
#define SELECT_COUNT 0x27u
#define SELECT_LEVEL 0x28u
#define SELECT_CURSOR 0x29u
#define SELECT_LAST_CURSOR 0x2Au
#define SELECT_BLINK 0x2Bu
#define SELECT_MAP_PHASE 0x2Cu
#define SELECT_UNUSED_2E 0x2Eu
#define ICON_FLAG 0x33u
#define ICON_LAST 0x34u
#define HUNTER_ARRIVED (WRAM_SCENE_VARS + 1u)
#define ICONS_READY (WRAM_SCENE_VARS + 4u)
#define MAP_SCROLL_DIRECTION 0x1EBFu
#define MAP_SCROLL_STEP 0x1EC1u
#define CURSOR_COPY 0x0DCBu
#define PORTRAIT_COPY 0x0E0Du
#define SCENE_STEP_A 0x00D4u
#define BG1_MAP_REGISTER 0x2107u
#define CX4_PAGE_REGISTER 0x7F4Cu
#define NO_CURSOR 0x3Fu
#define BEATEN_OBJECT_LIST (WRAM_BOSS_VARS + 32u)
#define STAGE_SELECT_HUNTER_TYPE 0x3Du

ROUTINE(run_stage_select) {
    uint16_t page = g->dp;
    g->dp = SELECT_PAGE;
    g->x = obj8(g, SELECT_MODE);
    switch (g->x) {
    case 0x0u: stage_select_load(g); break;
    case 0x2u: stage_select_draw_map(g); break;
    case 0x4u: stage_select_fade_in(g); break;
    case 0x6u: stage_select_hunters_leave(g); break;
    case 0x8u: stage_select_hunters_arrive(g); break;
    case 0xAu: stage_select_choose(g); break;
    case 0xCu: stage_select_leave(g); break;
    default: break;
    }
    g->dp = page;
    set_a8(g, 8u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 8u);
    set_ram8(g, WRAM_BAR_X, 0u);
    set_ram8(g, WRAM_BAR_X + 1u, 0u);
    set_ram8(g, WRAM_BAR_SPRITE_COUNT, 0u);
    g->dp = 0u;
    update_effects(g);
    g->dp = page;
    draw_sprites(g);
}

static void set_select(Game *g, uint8_t mode, uint8_t step) {
    set_obj8(g, SELECT_MODE, mode);
    set_obj8(g, SELECT_STEP, step);
    set_obj8(g, SELECT_SUB_STEP, 0u);
}

static void next_select_step(Game *g, uint8_t step) {
    set_a8(g, step);
    set_obj8(g, SELECT_STEP, step);
}

static void load_palette_pair(Game *g, uint16_t at, uint16_t set) {
    g->x = at;
    g->y = set;
    load_palette_set_at(g);
}

static void select_sound(Game *g, uint8_t number) {
    set_a8(g, number);
    sound_queue_centred_long(g);
}

ROUTINE(stage_select_load) {
    static const uint8_t sets[] = {0x2Eu, 0x72u, 0x40u, 0x20u, 0x44u, 0x42u, 0x7Au, 0x80u};
    uint16_t page;
    unsigned i;
    clear_objects(g);
    page = g->dp;
    g->dp = 0u;
    for (i = 0u; i < sizeof sets; i++) {
        load_graphics(g, sets[i]);
        yield_task(g);
    }
    g->dp = page;
    g->y = 0x18u;
    load_palette_set(g);
    load_palette_pair(g, 0x40u, 0xF6u);
    load_palette_pair(g, 0x70u, 0x150u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_a8(g, 2u);
    g->x = 0u;
    cx4_load_page(g);
    reg_write8(g, CX4_PAGE_REGISTER, 1u);
    set_ram8(g, WRAM_BG_MODE, 0x09u);
    reg_write8(g, BG1_MAP_REGISTER, 0x52u);
    set_a8(g, ram8(g, WRAM_MAP_CURSOR));
    set_obj8(g, SELECT_CURSOR, (uint8_t)g->a);
    count_beaten_stages(g);
    if (!g->z) {
        set_a8(g, 0x1Du);
    } else {
        set_obj8(g, SELECT_CURSOR, NO_CURSOR);
        set_a8(g, 0x23u);
    }
    sound_play_song_long(g);
    set_obj8(g, SELECT_LAST_CURSOR, 0xFFu);
    set_obj8(g, SELECT_UNUSED_2E, 0u);
    set_obj8(g, SELECT_BLINK, 0u);
    set_ram8(g, ICONS_READY, 0u);
    set_ram8(g, ICONS_READY + 1u, 0u);
    mark_hunters_in_beaten_stages(g);
    set_a8(g, 0x80u);
    do {
        spawn_stage_select_hunter(g);
        set_a8(g, (uint8_t)(g->a + 1u));
    } while ((uint8_t)g->a != 0x83u);
    set_a8(g, 2u);
    set_select(g, 2u, 0u);
}

ROUTINE(stage_select_draw_map) {
    g->x = obj8(g, SELECT_STEP);
    switch (g->x) {
    case 0u: stage_select_draw_base(g); break;
    case 2u: stage_select_draw_after_spin_wheel(g); break;
    case 4u: stage_select_draw_after_speed_burner(g); break;
    case 6u: stage_select_draw_after_bubble_splash(g); break;
    case 8u: stage_select_draw_base_damage(g); break;
    default: break;
    }
}

static void queue_picture(Game *g, uint8_t picture) {
    set_a8(g, picture);
    stage_select_queue_picture(g);
}

ROUTINE(stage_select_draw_base) {
    if (obj8(g, SELECT_MAP_PHASE) >= 8u) {
        queue_picture(g, 0u);
        queue_picture(g, 1u);
    }
    next_select_step(g, 2u);
}

static void draw_if_weapon(Game *g, uint32_t weapon, uint8_t picture) {
    if ((ram8(g, WRAM_WEAPON_ENERGY + weapon) & 0x40u) != 0u) {
        queue_picture(g, picture);
    }
}

ROUTINE(stage_select_draw_after_spin_wheel) {
    draw_if_weapon(g, 6u, 3u);
    next_select_step(g, 4u);
}

ROUTINE(stage_select_draw_after_speed_burner) {
    draw_if_weapon(g, 14u, 4u);
    next_select_step(g, 6u);
}

ROUTINE(stage_select_draw_after_bubble_splash) {
    draw_if_weapon(g, 2u, 5u);
    set_obj8(g, SELECT_COUNT, 0u);
    next_select_step(g, 8u);
}

ROUTINE(stage_select_draw_base_damage) {
    uint8_t final_stage = ram8(g, WRAM_FINAL_STAGE);
    uint8_t count = obj8(g, SELECT_COUNT);
    set_a8(g, final_stage);
    if (final_stage != 0u && count < final_stage && count < 5u) {
        set_obj8(g, SELECT_COUNT, (uint8_t)(count + 1u));
        queue_picture(g, (uint8_t)(count + 6u));
        return;
    }
    set_a8(g, 4u);
    set_select(g, 4u, 0u);
}

ROUTINE(stage_select_fade_in) {
    g->x = obj8(g, SELECT_STEP);
    switch (g->x) {
    case 0u: stage_select_fade_in_start(g); break;
    case 2u: stage_select_fade_in_step(g); break;
    default: break;
    }
}

ROUTINE(stage_select_fade_in_start) {
    set_obj8(g, SELECT_LEVEL, 1u);
    set_obj8(g, SELECT_TIMER, 2u);
    next_select_step(g, 2u);
}

static bool select_timer_ran_out(Game *g) {
    set_obj8(g, SELECT_TIMER, (uint8_t)(obj8(g, SELECT_TIMER) - 1u));
    return obj8(g, SELECT_TIMER) == 0u;
}

ROUTINE(stage_select_fade_in_step) {
    uint16_t page;
    uint8_t level;
    stage_select_icons(g);
    if (!select_timer_ran_out(g)) {
        return;
    }
    set_obj8(g, SELECT_TIMER, 2u);
    level = obj8(g, SELECT_LEVEL);
    set_ram8(g, WRAM_BRIGHTNESS, level);
    level = (uint8_t)(level + 1u);
    set_obj8(g, SELECT_LEVEL, level);
    set_a8(g, level);
    if (level < 0x10u) {
        return;
    }
    page = g->dp;
    g->dp = ICON_PAGE;
    set_obj8(g, ICON_FLAG, 0u);
    set_obj8(g, ICON_LAST, 0xFFu);
    g->dp = page;
    set_obj8(g, SELECT_TIMER, 0u);
    set_a8(g, 6u);
    set_select(g, 6u, 0u);
}

ROUTINE(stage_select_hunters_leave) {
    stage_select_icons(g);
    g->x = obj8(g, SELECT_STEP);
    switch (g->x) {
    case 0u: stage_select_reset_hunters(g); break;
    case 2u: stage_select_hunter_leave_start(g); break;
    case 4u: stage_select_hunter_leave_wait(g); break;
    default: break;
    }
}

ROUTINE(stage_select_hunter_leave_start) {
    g->x = obj8(g, SELECT_COUNT);
    set_ram8(g, HUNTER_ARRIVED + g->x, 1u);
    next_select_step(g, 4u);
}

ROUTINE(stage_select_hunter_leave_wait) {
    int i;
    uint8_t next;
    g->x = obj8(g, SELECT_COUNT);
    set_a8(g, ram8(g, HUNTER_ARRIVED + g->x));
    if ((uint8_t)g->a != 0u) {
        return;
    }
    next = (uint8_t)(g->x + 1u);
    g->x = next;
    set_obj8(g, SELECT_COUNT, next);
    if (next < 3u) {
        next_select_step(g, 2u);
        return;
    }
    for (i = 2; i >= 0; i--) {
        uint8_t state = ram8(g, WRAM_HUNTER_STATE + (uint32_t)i);
        set_ram8(g, WRAM_HUNTER_STATE + (uint32_t)i, (state & 0x80u) != 0u ? 0x80u : state & 0x0Fu);
    }
    g->x = 0xFFu;
    place_hunters(g);
    set_a8(g, 8u);
    set_select(g, 8u, 0u);
}

ROUTINE(stage_select_hunters_arrive) {
    stage_select_icons(g);
    g->x = obj8(g, SELECT_STEP);
    switch (g->x) {
    case 0u: stage_select_reset_hunters(g); break;
    case 2u: stage_select_hunter_arrive_start(g); break;
    case 4u: stage_select_hunter_arrive_wait(g); break;
    case 6u: stage_select_hunters_done(g); break;
    default: break;
    }
}

ROUTINE(stage_select_hunter_arrive_start) {
    set_a8(g, obj8(g, SELECT_COUNT));
    spawn_stage_select_hunter(g);
}

ROUTINE(stage_select_hunter_arrive_wait) {
    check_hunter_marker_done(g);
    if (!g->z) {
        return;
    }
    set_obj8(g, SELECT_TIMER, 0x1Eu);
    if (obj8(g, SELECT_MAP_PHASE) < 2u) {
        set_obj8(g, SELECT_TIMER, 1u);
    }
    next_select_step(g, 6u);
    set_obj8(g, SELECT_SUB_STEP, 0u);
}

ROUTINE(stage_select_hunters_done) {
    if (select_timer_ran_out(g)) {
        set_ram8(g, ICONS_READY, 1u);
        set_ram8(g, ICONS_READY + 1u, 1u);
        set_a8(g, 0x0Au);
        set_select(g, 0x0Au, 0u);
    }
}

ROUTINE(stage_select_reset_hunters) {
    int i;
    set_obj8(g, SELECT_COUNT, 0u);
    for (i = 2; i >= 0; i--) {
        set_ram8(g, HUNTER_ARRIVED + (uint32_t)i, 0u);
    }
    g->x = 0xFFu;
    set_ram8(g, ICONS_READY, 0u);
    next_select_step(g, 2u);
}

ROUTINE(spawn_stage_select_hunter) {
    uint8_t which = (uint8_t)g->a;
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_ram8(g, slot + OBJ_ACTIVE, (uint8_t)(ram8(g, slot + OBJ_ACTIVE) + 1u));
        set_ram8(g, slot + OBJ_STATE, 0u);
        set_ram8(g, slot + OBJ_SUB_STATE, 0u);
        set_ram8(g, slot + OBJ_STEP, 0u);
        set_ram8(g, slot + OBJ_TYPE, STAGE_SELECT_HUNTER_TYPE);
        set_ram8(g, slot + OBJ_PARAM, which);
        set_obj8(g, SELECT_STEP, (uint8_t)(obj8(g, SELECT_STEP) + 2u));
    }
    set_a8(g, which);
    g->x &= 0xFFu;
}

ROUTINE(check_hunter_marker_done) {
    g->x = obj8(g, SELECT_COUNT);
    set_a8(g, ram8(g, HUNTER_ARRIVED + g->x));
    if ((uint8_t)g->a == 0u) {
        g->z = false;
        return;
    }
    g->x = (uint8_t)(g->x + 1u);
    set_obj8(g, SELECT_COUNT, (uint8_t)g->x);
    if (g->x < 3u) {
        set_a8(g, 2u);
        set_obj8(g, SELECT_STEP, 2u);
        g->z = false;
        return;
    }
    g->z = true;
}

static void show_cursor(Game *g, uint8_t cursor) {
    set_a8(g, cursor);
    set_ram8(g, CURSOR_COPY, cursor);
    set_ram8(g, PORTRAIT_COPY, cursor);
}

static void settle_cursor(Game *g) {
    set_obj8(g, SELECT_TIMER, 0u);
    set_obj8(g, SELECT_LAST_CURSOR, obj8(g, SELECT_CURSOR));
    show_cursor(g, obj8(g, SELECT_CURSOR));
}

static void follow_cursor(Game *g) {
    uint8_t cursor = obj8(g, SELECT_CURSOR);
    if (cursor == obj8(g, SELECT_LAST_CURSOR)) {
        show_cursor(g, cursor);
        return;
    }
    if (obj8(g, SELECT_MAP_PHASE) < 8u) {
        if (cursor == NO_CURSOR) {
            cursor = (uint8_t)(cursor >= obj8(g, SELECT_LAST_CURSOR) ? cursor + 9u : cursor - 9u);
            set_obj8(g, SELECT_CURSOR, cursor);
        }
    } else {
        set_ram8(g, WRAM_BACK_LAYER_STATE, cursor == NO_CURSOR ? 2u : 4u);
        set_ram8(g, MAP_SCROLL_DIRECTION, 0u);
    }
    settle_cursor(g);
}

static void leave_the_map(Game *g) {
    set_a8(g, 0x0Cu);
    set_select(g, 0x0Cu, 0u);
    set_ram8(g, WRAM_MAP_CURSOR, obj8(g, SELECT_CURSOR));
    select_sound(g, 0x1Du);
}

static void press_cursor(Game *g) {
    uint8_t choice;
    uint8_t final_stage;
    if (obj8(g, SELECT_MAP_PHASE) == 8u && ram8(g, MAP_SCROLL_DIRECTION) == 0u) {
        set_ram8(g, MAP_SCROLL_DIRECTION, obj8(g, SELECT_CURSOR) != NO_CURSOR ? 0x01u : 0xFFu);
        set_ram8(g, MAP_SCROLL_STEP, 0u);
        settle_cursor(g);
        return;
    }
    g->x = obj8(g, SELECT_CURSOR);
    choice = rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x);
    set_a8(g, choice);
    if ((choice & 0x80u) == 0u) {
        set_ram8(g, WRAM_STAGE, choice);
        set_ram8(g, MAP_SCROLL_DIRECTION, 1u);
    } else if (choice != 0xFFu) {
        set_obj8(g, SELECT_BLINK, obj8(g, SELECT_BLINK) ^ 0xFFu);
        select_sound(g, 0x1Fu);
        return;
    } else {
        set_ram8(g, MAP_SCROLL_DIRECTION, 0xFFu);
        final_stage = ram8(g, WRAM_FINAL_STAGE);
        set_ram8(g, WRAM_STAGE, (uint8_t)(final_stage >= 4u ? 5u : final_stage + 9u));
    }
    leave_the_map(g);
}

ROUTINE(stage_select_choose) {
    stage_select_cursor(g);
    stage_select_map_marker(g);
    stage_select_scroll(g);
    stage_select_portrait(g);
    stage_select_name(g);
    stage_select_icons(g);
    stage_select_move_cursor(g);
    if (g->z) {
        follow_cursor(g);
    } else {
        press_cursor(g);
    }
}

ROUTINE(play_stage_select_sound) {
    select_sound(g, 0x01u);
}

ROUTINE(stage_select_leave) {
    stage_select_cursor(g);
    stage_select_map_marker(g);
    stage_select_scroll(g);
    stage_select_portrait(g);
    stage_select_icons(g);
    g->x = obj8(g, SELECT_STEP);
    switch (g->x) {
    case 0u: stage_select_leave_start(g); break;
    case 2u: stage_select_leave_flash(g); break;
    case 4u: stage_select_leave_dark(g); break;
    case 6u: stage_select_leave_fade(g); break;
    default: break;
    }
}

ROUTINE(stage_select_leave_start) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, SELECT_TIMER, 2u);
    set_obj8(g, SELECT_LEVEL, 0x0Eu);
    set_a8(g, 0xA3u);
    start_message(g);
    set_obj8(g, SELECT_COUNT, 8u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
    next_select_step(g, 2u);
    set_obj8(g, SELECT_SUB_STEP, 0u);
}

static void set_fixed_colour(Game *g, uint8_t level) {
    set_ram8(g, WRAM_FIXED_RED, level);
    set_ram8(g, WRAM_FIXED_GREEN, level);
    set_ram8(g, WRAM_FIXED_BLUE, level);
}

ROUTINE(stage_select_leave_flash) {
    set_fixed_colour(g, 0x1Fu);
    next_select_step(g, 4u);
}

ROUTINE(stage_select_leave_dark) {
    set_fixed_colour(g, 0u);
    set_obj8(g, SELECT_COUNT, (uint8_t)(obj8(g, SELECT_COUNT) - 1u));
    if (obj8(g, SELECT_COUNT) != 0u) {
        next_select_step(g, 2u);
        return;
    }
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    g->y = 4u;
    sound_fade_out(g);
    next_select_step(g, 6u);
}

ROUTINE(stage_select_leave_fade) {
    uint8_t level;
    int at;
    if (!select_timer_ran_out(g)) {
        return;
    }
    set_obj8(g, SELECT_TIMER, 2u);
    level = obj8(g, SELECT_LEVEL);
    set_ram8(g, WRAM_BRIGHTNESS, level);
    level = (uint8_t)(level - 1u);
    set_obj8(g, SELECT_LEVEL, level);
    set_a8(g, level);
    if ((level & 0x80u) == 0u) {
        return;
    }
    for (at = 0x0E; at >= 0; at -= 2) {
        uint16_t object = ram16(g, BEATEN_OBJECT_LIST + (uint32_t)at);
        set_ram16(g, object, 0u);
        set_ram16(g, object + 2u, 0u);
        g->y = object;
    }
    g->x = 0xFEu;
    g->y &= 0xFFu;
    g->a = 0u;
    bump8(g, WRAM_PLAY_STEP, 2);
    set_ram8(g, WRAM_PLAY_SUB_STEP, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, 0u);
    set_ram8(g, SCENE_STEP_A, 0u);
    set_ram8(g, SCENE_STEP_A + 1u, 0u);
    reg_write8(g, BG1_MAP_REGISTER, 0x51u);
}
