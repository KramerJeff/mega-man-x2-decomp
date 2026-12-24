#include "common.h"

#define CURSOR 0x29u
#define BEATEN_COUNT 0x2Cu
#define FRESH_HUNTERS 0x2Eu
#define HUNTER_SCAN 0x2Fu
#define HUNTER_OTHER 0x30u
#define STAGES_LEFT 0x31u
#define HUNTER(n) (WRAM_HUNTER_STATE + (n))

#define CURSOR_PAGE 0x0D18u
#define MARKER_PAGE 0x0D58u
#define SCROLL_PAGE 0x1E98u
#define PORTRAIT_PAGE 0x0D98u
#define NAME_PAGE 0x0DD8u
#define ICON_PAGE 0x0E18u

#define PART_MODE 0x01u
#define ICON_POSITION_X 0x05u
#define ICON_POSITION_Y 0x08u
#define ICON_ATTR 0x11u
#define ICON_LAYER 0x12u
#define ICON_TILE_BASE 0x16u
#define ICON_TILE_HIGH 0x18u

#define SCROLL_Y 0x08u
#define SCROLL_DIRECTION 0x27u
#define SCROLL_MOVING 0x29u
#define SCROLL_SHADE 0x2Au
#define SCROLL_LAST_SHADE 0x2Bu

#define PORTRAIT_STEP_X 0x1Au
#define PORTRAIT_STEP_Y 0x1Cu
#define NEAR_X 0x27u
#define NEAR_X_HIGH 0x28u
#define NEAR_Y 0x29u
#define NEAR_Y_HIGH 0x2Au
#define PORTRAIT_DATA 0x31u
#define PORTRAIT_WANTED 0x33u
#define PORTRAIT_SHOWN 0x34u
#define PORTRAIT_GOAL_X 0x35u
#define PORTRAIT_GOAL_Y 0x37u
#define PORTRAIT_SIZE 0x39u
#define PORTRAIT_SIZE_HIGH 0x3Au
#define PORTRAIT_SHRINK 0x3Bu
#define PORTRAIT_TIMER 0x3Du
#define PORTRAIT_FRAME 0x3Eu

#define NAME_TIMER 0x27u
#define NAME_WANTED 0x35u
#define NAME_SHOWN 0x36u

#define ICON_COUNT 0x33u
#define ICON_PLACE 0x34u
#define BEATEN_OBJECT_LIST (WRAM_BOSS_VARS + 32u)

#define MAP_SCROLL_DIRECTION 0x1EBFu
#define MAP_SCROLL_STEP 0x1EC1u
#define SCRATCH_A 0x0000u
#define SCRATCH_B 0x0002u
#define SCRATCH_C 0x0004u
#define ROM_DATA_BANK 0x060000u
#define PALETTE_BANK 0x050000u
#define QUEUE_SOURCE 0x10u

#define CX4_X 0x7F80u
#define CX4_X_HIGH 0x7F82u
#define CX4_Y 0x7F83u
#define CX4_Y_HIGH 0x7F85u
#define CX4_RADIUS 0x7F86u
#define CX4_RADIUS_HIGH 0x7F88u
#define CX4_RESULT_X 0x7F89u
#define CX4_RESULT_Y 0x7F8Cu

static void select_sound(Game *g, uint8_t number) {
    set_a8(g, number);
    sound_queue_centred_long(g);
}

ROUTINE(stage_select_move_cursor) {
    uint8_t pad = ram8(g, WRAM_PAD1_PRESSED + 1u);
    uint8_t cursor = obj8(g, CURSOR);
    set_a8(g, pad);
    if ((pad & 0xD0u) != 0u) {
        g->z = false;
        return;
    }
    if ((pad & 0x0Fu) != 0u) {
        if ((pad & 0x08u) != 0u) {
            cursor = (uint8_t)(cursor - 0x2Du);
            if ((cursor & 0x80u) != 0u) {
                cursor = (uint8_t)(cursor + 0x5Au);
            }
        } else if ((pad & 0x04u) != 0u) {
            cursor = (uint8_t)(cursor + 0x2Du);
            if (cursor >= 0x5Au) {
                cursor = (uint8_t)(cursor - 0x5Au);
            }
        } else if ((pad & 0x02u) != 0u) {
            cursor = (uint8_t)(cursor == 0u || cursor == 0x2Du ? cursor + 0x24u : cursor - 9u);
        } else {
            cursor = (uint8_t)(cursor == 0x24u || cursor == 0x51u ? cursor - 0x24u : cursor + 9u);
        }
        set_obj8(g, CURSOR, cursor);
        select_sound(g, 0x1Cu);
    }
    g->z = true;
}

ROUTINE(count_beaten_stages) {
    int at;
    uint8_t count = 0u;
    for (at = 0x0E; at >= 0; at -= 2) {
        if ((ram8(g, WRAM_WEAPON_ENERGY + (uint32_t)at) & 0x40u) != 0u) {
            count++;
        }
    }
    set_obj8(g, BEATEN_COUNT, count);
    set_a8(g, count);
    g->x = 0xFEu;
    g->y &= 0xFFu;
    g->z = count == 8u;
    g->c = count >= 8u;
}

static bool weapon_owned(Game *g, uint8_t hunter_stage) {
    g->x = rom8(g, MARK_HUNTERS_IN_BEATEN_STAGES_DATA + hunter_stage);
    return (ram8(g, WRAM_WEAPON_ENERGY + g->x) & 0x40u) != 0u;
}

ROUTINE(mark_hunters_in_beaten_stages) {
    int i;
    for (i = 2; i >= 0; i--) {
        set_ram8(g, HUNTER((uint32_t)i), ram8(g, HUNTER((uint32_t)i)) & 0xCFu);
    }
    for (i = 2; i >= 0; i--) {
        uint8_t state = ram8(g, HUNTER((uint32_t)i));
        set_obj8(g, HUNTER_SCAN, (uint8_t)i);
        if (state != 0u && (state & 0x80u) == 0u) {
            g->y = (uint8_t)(state - 1u);
            if (weapon_owned(g, (uint8_t)g->y)) {
                set_ram8(g, HUNTER((uint32_t)i), ram8(g, HUNTER((uint32_t)i)) | 0x40u);
            }
        }
    }
    g->x = 0xFFu;
}

static void take_a_stage(Game *g) {
    set_obj8(g, STAGES_LEFT, (uint8_t)(obj8(g, STAGES_LEFT) - 1u));
}

static void move_third_hunter(Game *g) {
    if (obj8(g, BEATEN_COUNT) != 7u) {
        uint8_t place = ram8(g, HUNTER(2u)) & 7u;
        for (;;) {
            bool owned = weapon_owned(g, place);
            place++;
            if (!owned) {
                break;
            }
            place &= 7u;
        }
        g->y = place;
        set_ram8(g, HUNTER(2u), place);
    }
    take_a_stage(g);
}

static void place_third_hunter(Game *g) {
    uint8_t state = ram8(g, HUNTER(2u));
    if (state == 0u || (state & 0x80u) != 0u) {
        return;
    }
    if (weapon_owned(g, (uint8_t)(state - 1u)) || obj8(g, BEATEN_COUNT) >= 8u) {
        set_ram8(g, HUNTER(2u), 0u);
        return;
    }
    move_third_hunter(g);
}

static bool hunter_stays(Game *g, uint32_t hunter) {
    uint8_t state = ram8(g, HUNTER(hunter));
    uint8_t left;
    if (state == 0u || (state & 0x80u) != 0u) {
        return false;
    }
    left = obj8(g, STAGES_LEFT);
    if (!weapon_owned(g, (uint8_t)(state - 1u))) {
        left = obj8(g, STAGES_LEFT);
        if (left != 0u && (left & 0x80u) == 0u) {
            return true;
        }
    }
    set_ram8(g, HUNTER(hunter), 0u);
    return false;
}

static void move_second_hunter(Game *g) {
    uint8_t place;
    if (obj8(g, FRESH_HUNTERS) == 0u && !hunter_stays(g, 1u)) {
        return;
    }
    set_obj8(g, HUNTER_SCAN, ram8(g, HUNTER(2u)) & 0x0Fu);
    place = ram8(g, HUNTER(1u)) & 7u;
    for (;;) {
        bool owned = weapon_owned(g, place);
        place++;
        if (!owned && place != obj8(g, HUNTER_SCAN)) {
            break;
        }
        place &= 7u;
    }
    g->y = place;
    set_ram8(g, HUNTER(1u), place);
    take_a_stage(g);
}

static void move_first_hunter(Game *g) {
    uint8_t place;
    if (obj8(g, FRESH_HUNTERS) == 0u && !hunter_stays(g, 0u)) {
        return;
    }
    set_obj8(g, HUNTER_SCAN, ram8(g, HUNTER(2u)) & 0x0Fu);
    set_obj8(g, HUNTER_OTHER, ram8(g, HUNTER(1u)) & 0x0Fu);
    place = ram8(g, HUNTER(0u)) & 7u;
    for (;;) {
        bool owned = weapon_owned(g, place);
        place++;
        if (!owned && place != obj8(g, HUNTER_SCAN) && place != obj8(g, HUNTER_OTHER)) {
            break;
        }
        place &= 7u;
    }
    g->y = place;
    set_ram8(g, HUNTER(0u), place);
    take_a_stage(g);
}

ROUTINE(place_hunters) {
    uint8_t beaten = obj8(g, BEATEN_COUNT);
    set_obj8(g, STAGES_LEFT, (uint8_t)(8u - beaten));
    if (beaten < 3u && beaten != 2u) {
        set_ram8(g, HUNTER(2u), 0u);
        set_ram8(g, HUNTER(1u), 0u);
        set_ram8(g, HUNTER(0u), 0u);
        return;
    }
    if (beaten == 2u && (ram8(g, HUNTER(2u)) | ram8(g, HUNTER(1u)) | ram8(g, HUNTER(0u))) == 0u) {
        set_ram8(g, HUNTER(0u), 8u);
        set_ram8(g, HUNTER(1u), 3u);
        set_ram8(g, HUNTER(2u), 6u);
        set_obj8(g, FRESH_HUNTERS, 6u);
        move_third_hunter(g);
    } else {
        place_third_hunter(g);
    }
    move_second_hunter(g);
    move_first_hunter(g);
}

ROUTINE(check_stage_left_for_hunter) {
    int i;
    uint8_t left;
    set_obj8(g, HUNTER_SCAN, (uint8_t)(8u - obj8(g, BEATEN_COUNT)));
    for (i = 2; i >= 0; i--) {
        uint8_t state = ram8(g, HUNTER((uint32_t)i));
        if (state != 0u && (state & 0x80u) == 0u) {
            set_obj8(g, HUNTER_SCAN, (uint8_t)(obj8(g, HUNTER_SCAN) - 1u));
        }
    }
    left = obj8(g, HUNTER_SCAN);
    set_a8(g, left);
    g->x = 0xFFu;
    g->c = left != 0u && (left & 0x80u) == 0u;
}

ROUTINE(stage_select_queue_picture) {
    uint16_t page = g->dp;
    uint8_t index;
    uint8_t at;
    uint8_t from = 0u;
    uint16_t source;
    g->dp = 0u;
    set_obj8(g, 0x02u, (uint8_t)g->a);
    index = (uint8_t)((g->a & 0x7Fu) * 2u);
    set_obj8(g, QUEUE_SOURCE, rom8(g, STAGE_SELECT_PICTURES + index));
    set_obj8(g, QUEUE_SOURCE + 1u, rom8(g, STAGE_SELECT_PICTURES + 1u + index));
    at = obj8(g, WRAM_TILEMAP_QUEUE_SIZE);
    for (;;) {
        uint8_t count;
        source = obj16(g, QUEUE_SOURCE);
        count = mem8(g, ROM_DATA_BANK + source + from);
        if (count == 0u) {
            break;
        }
        set_obj8(g, 0x00u, count);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + at, count);
        from++;
        set_ram8(g, WRAM_TILEMAP_QUEUE + at, 0x80u);
        at++;
        set_ram8(g, WRAM_TILEMAP_QUEUE + at, mem8(g, ROM_DATA_BANK + source + from));
        from++;
        at++;
        set_ram8(g, WRAM_TILEMAP_QUEUE + at, mem8(g, ROM_DATA_BANK + source + from));
        from++;
        at++;
        at++;
        do {
            set_ram8(g, WRAM_TILEMAP_QUEUE + at, mem8(g, ROM_DATA_BANK + source + from));
            from++;
            at++;
            set_obj8(g, 0x00u, (uint8_t)(obj8(g, 0x00u) - 1u));
        } while (obj8(g, 0x00u) != 0u);
    }
    set_obj8(g, WRAM_TILEMAP_QUEUE_SIZE, at);
    g->x = at;
    g->y = from;
    g->dp = page;
}

static void next_part_mode(Game *g) {
    set_a8(g, 2u);
    set_obj8(g, PART_MODE, 2u);
}

ROUTINE(stage_select_cursor) {
    uint16_t page = g->dp;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->dp = CURSOR_PAGE;
    g->x = obj8(g, PART_MODE);
    switch (g->x) {
    case 0u: stage_select_cursor_start(g); break;
    case 2u: stage_select_cursor_run(g); break;
    default: break;
    }
    g->dp = page;
}

static void start_marker(Game *g, uint8_t animation) {
    set_obj8(g, ICON_TILE_HIGH, 0u);
    set_obj8(g, ICON_ATTR, 0x38u);
    set_obj8(g, ICON_TILE_BASE, 0x56u);
    set_a8(g, animation);
    set_anim(g);
    set_obj8(g, ICON_LAYER, 0u);
    next_part_mode(g);
}

ROUTINE(stage_select_cursor_start) {
    start_marker(g, 2u);
}

ROUTINE(stage_select_cursor_run) {
    g->x = ram8(g, WRAM_CAMERA_WINDOW_TOP + 1u);
    set_obj16(g, ICON_POSITION_X, rom16(g, STAGE_SELECT_CURSOR_RUN_DATA + g->x));
    g->a = rom16(g, STAGE_SELECT_CURSOR_RUN_DATA_2 + g->x);
    set_obj16(g, ICON_POSITION_Y, g->a);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(stage_select_map_marker) {
    uint16_t page = g->dp;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->dp = MARKER_PAGE;
    if (ram8(g, MAP_SCROLL_DIRECTION) != 0u) {
        g->x = obj8(g, PART_MODE);
        switch (g->x) {
        case 0u: stage_select_map_marker_start(g); break;
        case 2u: stage_select_map_marker_run(g); break;
        default: break;
        }
    }
    g->dp = page;
}

ROUTINE(stage_select_map_marker_start) {
    start_marker(g, 1u);
}

ROUTINE(stage_select_map_marker_run) {
    g->x = ram8(g, WRAM_CAMERA_WINDOW_TOP + 1u);
    set_a8(g, rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x));
    if ((g->a & 0x80u) != 0u) {
        return;
    }
    set_obj16(g, ICON_POSITION_X, rom16(g, STAGE_SELECT_MAP_MARKER_RUN_DATA + g->x));
    g->a = rom16(g, STAGE_SELECT_MAP_MARKER_RUN_DATA_2 + g->x);
    set_obj16(g, ICON_POSITION_Y, g->a);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(stage_select_scroll) {
    uint16_t page = g->dp;
    g->dp = SCROLL_PAGE;
    if (obj8(g, SCROLL_DIRECTION) != 0u) {
        set_obj8(g, PART_MODE, 8u);
    }
    g->x = obj8(g, PART_MODE);
    switch (g->x) {
    case 0u: stage_select_scroll_start(g); break;
    case 2u: stage_select_scroll_idle(g); break;
    case 4u: stage_select_scroll_up(g); break;
    case 6u: stage_select_scroll_down(g); break;
    case 8u: stage_select_scroll_jump(g); break;
    default: break;
    }
    g->a = obj16(g, SCROLL_Y) & 0x01FFu;
    set_ram16(g, WRAM_BG1_Y, g->a);
    g->dp = page;
}

static void set_scroll_mode(Game *g, uint8_t mode) {
    set_a8(g, mode);
    set_obj8(g, PART_MODE, mode);
}

ROUTINE(stage_select_scroll_start) {
    set_ram16(g, WRAM_BG1_Y, 0u);
    set_obj16(g, ICON_POSITION_X, 0u);
    set_obj16(g, SCROLL_Y, 0x0200u);
    g->a = 0x0200u;
    set_obj8(g, SCROLL_DIRECTION, 1u);
    set_obj8(g, SCROLL_MOVING, 0u);
    set_obj8(g, SCROLL_SHADE, 0u);
    set_obj8(g, SCROLL_LAST_SHADE, 0u);
    if (ram8(g, WRAM_CAMERA_WINDOW_LEFT) >= 8u) {
        set_obj8(g, SCROLL_DIRECTION, 0xFFu);
    }
    set_scroll_mode(g, 2u);
}

ROUTINE(stage_select_scroll_idle) {
    set_a8(g, ram8(g, WRAM_CAMERA_WINDOW_TOP + 1u));
    if ((uint8_t)g->a == 0x3Fu) {
        set_scroll_mode(g, 4u);
    }
}

static void start_scrolling(Game *g) {
    set_obj8(g, SCROLL_MOVING, 1u);
    set_obj8(g, SCROLL_LAST_SHADE, obj8(g, SCROLL_SHADE));
    set_a8(g, ram8(g, WRAM_CAMERA_WINDOW_TOP + 1u));
}

ROUTINE(stage_select_scroll_up) {
    uint16_t at;
    start_scrolling(g);
    if ((uint8_t)g->a != 0x3Fu) {
        set_scroll_mode(g, 6u);
        return;
    }
    at = obj16(g, SCROLL_Y);
    g->a = at;
    if (at == 0x0100u) {
        set_obj8(g, SCROLL_MOVING, 0u);
        set_a8(g, 0xFFu);
        set_obj8(g, SCROLL_DIRECTION, 0xFFu);
        return;
    }
    g->a = (uint16_t)(at - 2u);
    set_obj16(g, SCROLL_Y, g->a);
    stage_select_scroll_palette(g);
}

ROUTINE(stage_select_scroll_down) {
    uint16_t at;
    start_scrolling(g);
    if ((uint8_t)g->a == 0x3Fu) {
        set_scroll_mode(g, 4u);
        return;
    }
    at = obj16(g, SCROLL_Y);
    g->a = at;
    if (at == 0x0200u) {
        set_obj8(g, SCROLL_MOVING, 0u);
        set_obj8(g, SCROLL_DIRECTION, 1u);
        set_scroll_mode(g, 2u);
        return;
    }
    g->a = (uint16_t)(at + 2u);
    set_obj16(g, SCROLL_Y, g->a);
    stage_select_scroll_palette(g);
}

ROUTINE(stage_select_scroll_jump) {
    set_obj8(g, SCROLL_LAST_SHADE, 0xFFu);
    g->a = (obj8(g, SCROLL_DIRECTION) & 0x80u) != 0u ? 0x0100u : 0x0200u;
    set_obj16(g, SCROLL_Y, g->a);
    stage_select_scroll_palette(g);
}

static void copy_colours(Game *g, uint16_t to, uint16_t from, uint16_t size) {
    uint16_t i;
    for (i = 0u; i < size; i++) {
        set_ram8(g, (uint16_t)(to + i), mem8(g, PALETTE_BANK | (uint16_t)(from + i)));
    }
}

ROUTINE(stage_select_scroll_palette) {
    uint8_t height = (uint8_t)((uint16_t)(obj16(g, SCROLL_Y) - 0x0100u) >> 1);
    uint8_t shade = height >= 0x50u ? 0u : height >= 0x40u ? 1u : height >= 0x30u ? 2u : height >= 0x20u ? 3u : 4u;
    g->a = (uint16_t)((uint16_t)(obj16(g, SCROLL_Y) - 0x0100u) >> 1);
    set_obj8(g, SCROLL_SHADE, shade);
    set_a8(g, shade);
    if (shade == obj8(g, SCROLL_LAST_SHADE)) {
        return;
    }
    copy_colours(g, 0x03C0u, (uint16_t)(shade < 2u ? STAGE_SELECT_SCROLL_PALETTE_DATA : STAGE_SELECT_SCROLL_PALETTE_DATA_2), 0x40u);
    copy_colours(g, 0x03D6u, rom16(g, STAGE_SELECT_SCROLL_PALETTE_DATA_3 + obj8(g, SCROLL_SHADE) * 2u), 6u);
    g->a = 0xFFFFu;
    g->x &= 0xFFu;
    g->y = 0xDCu;
    bump8(g, WRAM_PALETTE_DIRTY, 1);
}

ROUTINE(stage_select_portrait) {
    uint16_t page = g->dp;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->dp = PORTRAIT_PAGE;
    set_a8(g, ram8(g, MAP_SCROLL_STEP));
    if ((uint8_t)g->a != 0u) {
        set_a8(g, 2u);
        set_obj8(g, PART_MODE, 2u);
    } else {
        g->x = obj8(g, PART_MODE);
        switch (g->x) {
        case 0u: stage_select_portrait_start(g); break;
        case 2u: stage_select_portrait_wait(g); break;
        case 4u: stage_select_portrait_grow(g); break;
        case 6u: stage_select_portrait_hold(g); break;
        default: break;
        }
        stage_select_portrait_draw(g);
    }
    g->dp = page;
}

static void set_portrait_mode(Game *g, uint8_t mode) {
    set_a8(g, mode);
    set_obj8(g, PART_MODE, mode);
}

ROUTINE(stage_select_portrait_start) {
    set_obj8(g, ICON_TILE_HIGH, 0u);
    set_obj8(g, ICON_ATTR, 0x3Bu);
    set_obj8(g, ICON_LAYER, 0u);
    set_obj8(g, PORTRAIT_TIMER, 0u);
    set_obj16(g, PORTRAIT_DATA, (uint16_t)STAGE_SELECT_PORTRAIT_START_DATA);
    set_obj16(g, PORTRAIT_SIZE, 0x7FFFu);
    g->a = 0x7FFFu;
    set_obj8(g, ICON_TILE_BASE, 0x57u);
    set_obj8(g, PORTRAIT_FRAME, 0u);
    set_obj8(g, PORTRAIT_TIMER, 2u);
    set_obj8(g, PORTRAIT_SHOWN, obj8(g, PORTRAIT_WANTED));
    set_portrait_mode(g, 2u);
}

static void run_cx4_part(Game *g, uint16_t part) {
    set_a8(g, 2u);
    g->y = part;
    cx4_run(g);
}

static void load_portrait_colours(Game *g) {
    uint16_t at = (uint16_t)(((ram16(g, SCRATCH_A) & 0xFFu) << 5) + 0x1Eu);
    int to;
    for (to = 0x1E; to >= 0; to -= 2) {
        set_ram16(g, WRAM_PALETTE + 416u + (uint32_t)to, rom16(g, STAGE_SELECT_PORTRAIT_WAIT_PALETTE + at));
        at = (uint16_t)(at - 2u);
    }
    g->x = (uint8_t)at;
    g->y = 0xFEu;
    bump8(g, WRAM_PALETTE_DIRTY, 1);
}

static void aim_portrait(Game *g) {
    uint16_t turned;
    set_obj16(g, PORTRAIT_GOAL_X, 0x30u);
    g->x = obj8(g, PORTRAIT_WANTED);
    set_ram16(g, SCRATCH_B, rom16(g, STAGE_SELECT_MAP_MARKER_RUN_DATA_2 + g->x));
    set_ram16(g, SCRATCH_A, rom16(g, STAGE_SELECT_MAP_MARKER_RUN_DATA + g->x));
    if (ram16(g, SCRATCH_A) < 0x80u) {
        set_obj16(g, PORTRAIT_GOAL_X, 0x00D0u);
    }
    set_obj16(g, PORTRAIT_GOAL_Y, 0x0070u);
    reg_write16(g, CX4_Y, (uint16_t)(0x70u - ram16(g, SCRATCH_B)));
    g->a = (uint16_t)(obj16(g, PORTRAIT_GOAL_X) - ram16(g, SCRATCH_A));
    reg_write16(g, CX4_X, g->a);
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    run_cx4_part(g, 0x15u);
    turned = (uint16_t)(reg_read16(g, CX4_X) << 1);
    set_ram16(g, SCRATCH_C, turned);
    reg_write16(g, CX4_RADIUS, (uint16_t)((uint16_t)(turned << 1) + turned));
    reg_write16(g, CX4_X, (uint16_t)(obj16(g, PORTRAIT_GOAL_X) - ram16(g, SCRATCH_A)));
    g->a = (uint16_t)(ram16(g, SCRATCH_B) - obj16(g, PORTRAIT_GOAL_Y));
    reg_write16(g, CX4_Y, g->a);
    reg_write8(g, CX4_X_HIGH, 0u);
    reg_write8(g, CX4_Y_HIGH, 0u);
    reg_write8(g, CX4_RADIUS_HIGH, 0u);
    run_cx4_part(g, 0x0Du);
    set_obj16(g, PORTRAIT_STEP_X, reg_read16(g, CX4_RESULT_X));
    set_obj16(g, PORTRAIT_STEP_Y, reg_read16(g, CX4_RESULT_Y));
    set_obj16(g, ICON_POSITION_X, ram16(g, SCRATCH_A));
    set_obj16(g, ICON_POSITION_Y, ram16(g, SCRATCH_B));
    set_obj16(g, PORTRAIT_SHRINK, 0x0740u);
    set_obj16(g, PORTRAIT_SIZE, 0x7FFFu);
    g->a = 0x7FFFu;
}

ROUTINE(stage_select_portrait_wait) {
    uint8_t wanted;
    uint8_t stage;
    set_a8(g, ram8(g, WRAM_CAMERA_WINDOW_BOTTOM + 1u));
    if ((uint8_t)g->a != 0u) {
        return;
    }
    wanted = obj8(g, PORTRAIT_WANTED);
    set_a8(g, wanted);
    if (wanted == obj8(g, PORTRAIT_SHOWN) && obj8(g, PORTRAIT_TIMER) < 0x10u) {
        set_a8(g, (uint8_t)(obj8(g, PORTRAIT_TIMER) + 1u));
        set_obj8(g, PORTRAIT_TIMER, (uint8_t)g->a);
        return;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_obj8(g, PORTRAIT_TIMER, 0u);
    g->x = wanted;
    stage = rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x);
    set_a8(g, stage);
    if ((stage & 0x80u) != 0u) {
        return;
    }
    set_obj8(g, PORTRAIT_SHOWN, wanted);
    g->x = (uint8_t)(stage - 1u);
    set_a8(g, rom8(g, STAGE_SELECT_PORTRAIT_WAIT_DATA + g->x));
    set_ram8(g, SCRATCH_A, (uint8_t)g->a);
    set_anim(g);
    load_portrait_colours(g);
    aim_portrait(g);
    set_obj8(g, PORTRAIT_SHOWN, obj8(g, PORTRAIT_WANTED));
    set_obj8(g, PORTRAIT_TIMER, 6u);
    set_portrait_mode(g, 4u);
}

static void forget_portrait(Game *g) {
    set_obj8(g, PORTRAIT_SIZE, 2u);
    set_obj8(g, PORTRAIT_SIZE_HIGH, 0x10u);
    set_obj8(g, PORTRAIT_FRAME, 0u);
    set_portrait_mode(g, 2u);
}

static void count_portrait_down(Game *g) {
    set_a8(g, (uint8_t)(obj8(g, PORTRAIT_TIMER) - 1u));
    set_obj8(g, PORTRAIT_TIMER, (uint8_t)g->a);
}

ROUTINE(stage_select_portrait_grow) {
    if (obj8(g, PORTRAIT_TIMER) != 0u) {
        count_portrait_down(g);
    } else {
        move_object(g);
        draw_on_screen(g);
    }
    set_a8(g, obj8(g, PORTRAIT_WANTED));
    if ((uint8_t)g->a != obj8(g, PORTRAIT_SHOWN)) {
        forget_portrait(g);
        return;
    }
    if (obj8(g, PORTRAIT_FRAME) == 0u) {
        uint16_t size = (uint16_t)(obj16(g, PORTRAIT_SIZE) - obj16(g, PORTRAIT_SHRINK));
        if (size < 0x1002u) {
            size = 0x1002u;
        }
        set_obj16(g, PORTRAIT_SIZE, size);
        g->a = size;
    }
    step_anim(g);
    set_obj8(g, NEAR_X_HIGH, 0u);
    set_obj8(g, NEAR_Y_HIGH, 0u);
    set_obj8(g, NEAR_X, 4u);
    set_obj8(g, NEAR_Y, 1u);
    stage_select_portrait_arrived(g);
    if (!g->z) {
        return;
    }
    set_obj16(g, ICON_POSITION_X, obj16(g, PORTRAIT_GOAL_X));
    set_obj16(g, ICON_POSITION_Y, obj16(g, PORTRAIT_GOAL_Y));
    set_obj16(g, PORTRAIT_SIZE, 0x1002u);
    g->a = 0x1002u;
    set_obj8(g, PORTRAIT_TIMER, 6u);
    set_portrait_mode(g, 6u);
}

ROUTINE(stage_select_portrait_hold) {
    uint8_t wanted;
    if (obj8(g, PORTRAIT_TIMER) != 0u) {
        count_portrait_down(g);
    }
    wanted = obj8(g, PORTRAIT_WANTED);
    set_a8(g, wanted);
    if (wanted != obj8(g, PORTRAIT_SHOWN)) {
        if ((wanted & 0x80u) != 0u) {
            return;
        }
        forget_portrait(g);
    }
    draw_on_screen(g);
}

static uint16_t distance(uint16_t from, uint16_t to) {
    uint16_t away = (uint16_t)(from - to);
    return (away & 0x8000u) != 0u ? (uint16_t)(0u - away) : away;
}

ROUTINE(stage_select_portrait_arrived) {
    g->a = distance(obj16(g, ICON_POSITION_X), obj16(g, PORTRAIT_GOAL_X));
    if (g->a >= obj16(g, NEAR_X)) {
        g->z = false;
        return;
    }
    g->a = distance(obj16(g, ICON_POSITION_Y), obj16(g, PORTRAIT_GOAL_Y));
    g->z = g->a < obj16(g, NEAR_Y);
}

static void turn_back_double(Game *g, uint32_t field) {
    set_obj16(g, field, (uint16_t)((uint16_t)(0u - obj16(g, field)) << 1));
}

ROUTINE(stage_select_portrait_reverse) {
    turn_back_double(g, PORTRAIT_STEP_X);
    turn_back_double(g, PORTRAIT_STEP_Y);
    g->x = obj8(g, PORTRAIT_SHOWN);
    set_obj16(g, PORTRAIT_GOAL_X, rom16(g, STAGE_SELECT_MAP_MARKER_RUN_DATA + g->x));
    set_obj16(g, PORTRAIT_GOAL_Y, rom16(g, STAGE_SELECT_MAP_MARKER_RUN_DATA_2 + g->x));
    g->a = (uint16_t)((obj16(g, PORTRAIT_SHRINK) >> 1) + obj16(g, PORTRAIT_SHRINK));
    set_obj16(g, PORTRAIT_SHRINK, g->a);
    g->y &= 0xFFu;
}

ROUTINE(stage_select_portrait_draw) {
    uint8_t frame;
    uint16_t at;
    load_frame_tiles_cx4(g);
    for (at = 0x7F81u; at <= 0x7F8Du; at = (uint16_t)(at + 3u)) {
        reg_write16(g, at, 0u);
    }
    reg_write8(g, 0x7F91u, 0u);
    reg_write8(g, 0x7F94u, 0u);
    reg_write8(g, 0x7F97u, 0u);
    reg_write8(g, CX4_X, 0u);
    reg_write8(g, CX4_Y, 0x20u);
    reg_write8(g, CX4_RADIUS, 0x18u);
    reg_write8(g, CX4_RESULT_X, 0x40u);
    reg_write8(g, CX4_RESULT_Y, 0x30u);
    reg_write8(g, 0x7F8Fu, obj8(g, PORTRAIT_SIZE));
    reg_write8(g, 0x7F92u, obj8(g, PORTRAIT_SIZE));
    reg_write8(g, 0x7F90u, obj8(g, PORTRAIT_SIZE_HIGH));
    reg_write8(g, 0x7F93u, obj8(g, PORTRAIT_SIZE_HIGH));
    reg_write8(g, 0x7F96u, 0x10u);
    g->x = obj8(g, PORTRAIT_FRAME);
    reg_write8(g, 0x7F95u, rom8(g, STAGE_SELECT_PORTRAIT_DRAW_DATA + g->x));
    set_a8(g, 3u);
    g->x = 1u;
    g->y = 0u;
    cx4_load_and_run(g);
    set_a8(g, (uint8_t)(obj8(g, PORTRAIT_FRAME) + 0x0Cu));
    copy_cx4_picture(g);
    frame = (uint8_t)(obj8(g, PORTRAIT_FRAME) + 1u);
    set_a8(g, frame);
    if (frame == 3u) {
        set_obj8(g, PORTRAIT_FRAME, 0u);
        g->x = 0x28u;
        load_boss_tiles(g);
        return;
    }
    set_obj8(g, PORTRAIT_FRAME, frame);
}

ROUTINE(stage_select_name) {
    uint16_t page = g->dp;
    g->dp = NAME_PAGE;
    g->x = obj8(g, PART_MODE);
    switch (g->x) {
    case 0u: stage_select_name_start(g); break;
    case 2u: stage_select_name_wait(g); break;
    case 4u: stage_select_name_clear(g); break;
    case 6u: stage_select_name_show(g); break;
    default: break;
    }
    g->dp = page;
}

static void set_name_mode(Game *g, uint8_t mode) {
    set_a8(g, mode);
    set_obj8(g, PART_MODE, mode);
}

static void say(Game *g, uint8_t message) {
    set_a8(g, message);
    start_message(g);
}

ROUTINE(stage_select_name_start) {
    set_obj8(g, NAME_WANTED, 0u);
    set_obj8(g, NAME_SHOWN, 0xFFu);
    set_name_mode(g, 2u);
}

ROUTINE(stage_select_name_wait) {
    set_a8(g, obj8(g, NAME_WANTED));
    if ((uint8_t)g->a == obj8(g, NAME_SHOWN)) {
        return;
    }
    set_obj8(g, NAME_SHOWN, (uint8_t)g->a);
    say(g, 0xE3u);
    set_obj8(g, NAME_TIMER, 3u);
    set_name_mode(g, 4u);
}

ROUTINE(stage_select_name_clear) {
    uint16_t page = g->dp;
    set_a8(g, obj8(g, NAME_TIMER));
    g->dp = 0u;
    set_a8(g, (uint8_t)(g->a + 0x44u));
    draw_text_long(g);
    g->dp = page;
    set_obj8(g, NAME_TIMER, (uint8_t)(obj8(g, NAME_TIMER) - 1u));
    if ((obj8(g, NAME_TIMER) & 0x80u) != 0u) {
        set_name_mode(g, 6u);
    }
}

ROUTINE(stage_select_name_show) {
    if (ram8(g, MAP_SCROLL_STEP) == 0u && ram8(g, WRAM_CAMERA_WINDOW_BOTTOM + 1u) == 0u) {
        uint8_t wanted = obj8(g, NAME_WANTED);
        g->x = wanted;
        if (wanted != obj8(g, NAME_SHOWN)) {
            set_obj8(g, NAME_SHOWN, wanted);
            set_obj8(g, NAME_TIMER, 3u);
            set_name_mode(g, 4u);
        } else {
            uint8_t stage = rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x);
            if ((stage & 0x80u) == 0u || stage == 0xFFu) {
                if (stage == 0xFFu) {
                    stage = 9u;
                }
                say(g, (uint8_t)((stage + 0x23u) | 0xC0u));
                set_name_mode(g, 2u);
                return;
            }
        }
    }
    say(g, 0xE3u);
}

ROUTINE(stage_select_icons) {
    uint16_t page = g->dp;
    g->dp = ICON_PAGE;
    g->x = obj8(g, PART_MODE);
    switch (g->x) {
    case 0u: stage_select_icons_spawn(g); break;
    case 2u: stage_select_icons_done(g); break;
    default: break;
    }
    g->dp = page;
}

ROUTINE(stage_select_icons_spawn) {
    set_obj8(g, ICON_COUNT, 0u);
    set_obj8(g, ICON_PLACE, 0u);
    do {
        uint16_t slot;
        uint8_t place;
        find_effect_slot(g);
        if (!g->z) {
            g->x &= 0xFFu;
            g->y &= 0xFFu;
            return;
        }
        slot = g->x;
        set_ram8(g, slot + OBJ_ACTIVE, (uint8_t)(ram8(g, slot + OBJ_ACTIVE) + 1u));
        set_ram8(g, slot + OBJ_TYPE, 0x25u);
        set_ram8(g, slot + OBJ_STATE, 0u);
        set_ram8(g, slot + OBJ_PARAM, obj8(g, ICON_COUNT));
        set_ram16(g, BEATEN_OBJECT_LIST + obj8(g, ICON_COUNT) * 2u, slot);
        g->x = slot;
        g->y = obj8(g, ICON_PLACE);
        place = rom8(g, STAGE_SELECT_ICONS_SPAWN_DATA + g->y);
        set_ram8(g, slot + 2u, place);
        set_obj8(g, ICON_PLACE, (uint8_t)(obj8(g, ICON_PLACE) + 1u));
        set_a8(g, (uint8_t)(obj8(g, ICON_COUNT) + 1u));
        set_obj8(g, ICON_COUNT, (uint8_t)g->a);
    } while ((uint8_t)g->a < 8u);
    set_a8(g, 2u);
    set_obj8(g, PART_MODE, 2u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(stage_select_icons_done) {
    (void)g;
}
