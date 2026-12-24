#include "common.h"

#define PASSWORD_PAGE 0x1E58u
#define SHOWN 0x00u
#define MODE 0x01u
#define COLUMN 0x04u
#define ROW 0x07u
#define DIGITS 0x0Cu
#define VALUES 0x1Cu
#define BUTTON_STATE 0x40u
#define TIMER 0x41u
#define PARTS 0x2Cu
#define EXTRA 0x31u
#define SCRATCH 0x3Cu
#define PARITY 0x3Du
#define INDEX 0x3Eu
#define SAVED_DIGITS 0xFFCBu
#define FIRST_DIGIT_PAGE 0x1818u
#define END_DIGIT_PAGE 0x1A18u
#define BUTTON_PAGE 0x1A18u
#define PALETTE_PAGE_1 0x1A38u
#define PALETTE_PAGE_2 0x1A58u
#define DATA_BANK 0x060000u

static void set_mode(Game *g, uint8_t mode) {
    set_a8(g, mode);
    set_obj8(g, MODE, mode);
}

static void draw_and_yield(Game *g) {
    g->dp = 0u;
    draw_sprites(g);
    yield_task(g);
}

ROUTINE(run_password_entry) {
    uint16_t page = g->dp;
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    for (;;) {
        g->dp = PASSWORD_PAGE;
        g->x = obj8(g, MODE);
        switch (g->x) {
        case 0x0u: password_entry_load(g); break;
        case 0x2u: password_entry_fade_in(g); break;
        case 0x4u: password_entry_edit(g); break;
        case 0x6u: password_entry_accepted(g); break;
        case 0x8u: password_entry_leave(g); break;
        case 0xAu: password_entry_wrong(g); break;
        default: break;
        }
        find_password_digits(g);
        set_a8(g, obj8(g, SHOWN));
        if ((uint8_t)g->a == 0u) {
            break;
        }
        update_password_cursor(g);
        draw_password_digits(g);
        draw_password_button_long(g);
        step_password_palettes(g);
        draw_and_yield(g);
    }
    draw_and_yield(g);
    g->dp = page;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

static void load_password_screen(Game *g) {
    uint16_t page = g->dp;
    set_a8(g, 0x1Eu);
    sound_play_song_long(g);
    g->dp = 0u;
    load_graphics(g, 0x7Cu);
    yield_task(g);
    load_graphics(g, 0x4Au);
    yield_task(g);
    load_graphics(g, 0x56u);
    yield_task(g);
    load_palettes(g, 0xCEu);
    g->y = 0x0142u;
    g->x = 0x0040u;
    load_palette_set_at(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->dp = page;
}

static void set_up_password_screen(Game *g) {
    set_obj8(g, SHOWN, (uint8_t)(obj8(g, SHOWN) + 1u));
}

static void fill_bars(Game *g) {
    set_a8(g, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
}

ROUTINE(password_entry_load) {
    int i;
    clear_objects(g);
    set_up_password_screen(g);
    set_obj8(g, MODE, 2u);
    fill_bars(g);
    set_obj8(g, BUTTON_STATE, 0u);
    set_obj8(g, TIMER, 0u);
    load_password_screen(g);
    set_obj8(g, COLUMN, 0u);
    set_obj8(g, ROW, 0u);
    for (i = 0x0F; i >= 0; i--) {
        set_a8(g, ram8(g, SAVED_DIGITS + (uint32_t)i));
        set_obj8(g, VALUES + (uint32_t)i, (uint8_t)g->a);
    }
    g->x = 0xFFu;
    start_password_palettes(g);
}

ROUTINE(password_entry_fade_in) {
    uint16_t page = g->dp;
    g->dp = 0u;
    fade_in(g);
    g->dp = page;
    set_mode(g, 4u);
}

static void turn_digit(Game *g, int amount) {
    g->x = (uint8_t)((uint8_t)(obj8(g, ROW) << 2) + obj8(g, COLUMN));
    set_a8(g, (uint8_t)((obj8(g, VALUES + g->x) + amount) & 7));
    set_obj8(g, VALUES + g->x, (uint8_t)g->a);
}

static void check_entered_password(Game *g) {
    int i;
    read_password(g);
    if (!g->z) {
        set_obj8(g, BUTTON_STATE, 9u);
        set_obj8(g, TIMER, 0x3Cu);
        set_mode(g, 0x0Au);
        return;
    }
    for (i = 0x0F; i >= 0; i--) {
        set_ram8(g, SAVED_DIGITS + (uint32_t)i, obj8(g, VALUES + (uint32_t)i));
    }
    g->x = 0xFFu;
    set_a8(g, 0x1Du);
    sound_queue_centred_long(g);
    set_obj8(g, BUTTON_STATE, 8u);
    set_obj8(g, TIMER, 0x3Cu);
    set_mode(g, 6u);
}

ROUTINE(password_entry_edit) {
    uint8_t row;
    move_password_cursor(g);
    set_a8(g, obj8(g, COLUMN) & 3u);
    set_obj8(g, COLUMN, (uint8_t)g->a);
    row = obj8(g, ROW);
    if ((row & 0x80u) != 0u) {
        row = 4u;
    } else if (((uint8_t)(row - 5u) & 0x80u) == 0u) {
        row = 0u;
    }
    set_a8(g, row);
    set_obj8(g, ROW, row);
    set_a8(g, ram8(g, WRAM_PAD1_PRESSED + 1u) & 0x80u);
    if ((uint8_t)g->a != 0u && obj8(g, ROW) < 4u) {
        turn_digit(g, -1);
    } else {
        set_a8(g, ram8(g, WRAM_PAD1_PRESSED + 1u) & 0x40u);
        if ((uint8_t)g->a != 0u) {
            set_a8(g, obj8(g, ROW));
            if (obj8(g, ROW) == 4u) {
                check_entered_password(g);
                return;
            }
            turn_digit(g, 1);
        }
    }
    set_a8(g, ram8(g, WRAM_PAD1_PRESSED + 1u) & 0x10u);
    if ((uint8_t)g->a == 0u) {
        return;
    }
    set_a8(g, obj8(g, ROW));
    if (obj8(g, ROW) <= 4u) {
        check_entered_password(g);
    }
}

static bool timer_ran_out(Game *g) {
    uint8_t left = (uint8_t)(obj8(g, TIMER) - 1u);
    set_obj8(g, TIMER, left);
    return left == 0u;
}

ROUTINE(password_entry_accepted) {
    if (timer_ran_out(g)) {
        set_obj8(g, TIMER, 1u);
        set_mode(g, 8u);
    }
}

static void leave_password_screen(Game *g) {
    uint16_t page = g->dp;
    g->y = 4u;
    sound_fade_out(g);
    g->dp = 0u;
    fade_out(g);
    set_a8(g, 0x07u);
    set_ram8(g, WRAM_TILEMAP_DIRTY, ram8(g, WRAM_TILEMAP_DIRTY) | 0x07u);
    yield_task(g);
    g->dp = page;
}

ROUTINE(password_entry_leave) {
    leave_password_screen(g);
    clear_objects(g);
}

ROUTINE(password_entry_wrong) {
    if (timer_ran_out(g)) {
        set_mode(g, 4u);
    }
}

ROUTINE(run_password_display) {
    uint16_t page = g->dp;
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    for (;;) {
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        g->dp = PASSWORD_PAGE;
        g->x = obj8(g, MODE);
        switch (g->x) {
        case 0u: password_display_load(g); break;
        case 2u: password_display_fade_in(g); break;
        case 4u: password_display_wait(g); break;
        case 6u: password_display_leave(g); break;
        default: break;
        }
        set_a8(g, obj8(g, SHOWN));
        if ((uint8_t)g->a == 0u) {
            break;
        }
        g->dp = 0u;
        draw_password_digits(g);
        step_password_palettes(g);
        draw_and_yield(g);
    }
    draw_and_yield(g);
    g->dp = page;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(password_display_load) {
    clear_objects(g);
    set_up_password_screen(g);
    set_a8(g, 4u);
    set_obj8(g, ROW, 4u);
    set_obj8(g, COLUMN, 4u);
    set_obj8(g, MODE, 2u);
    fill_bars(g);
    make_password(g);
    load_password_screen(g);
    start_password_palettes(g);
}

ROUTINE(password_display_fade_in) {
    uint16_t page = g->dp;
    g->dp = 0u;
    set_ram8(g, WRAM_BRIGHTNESS, 0u);
    fade_in(g);
    g->dp = page;
    set_mode(g, 4u);
}

ROUTINE(password_display_wait) {
    set_a8(g, ram8(g, WRAM_PAD1_HELD + 1u) & 0xD0u);
    if ((uint8_t)g->a == 0u) {
        set_a8(g, ram8(g, WRAM_PAD1_HELD) & 0xC0u);
        if ((uint8_t)g->a == 0u) {
            return;
        }
    }
    set_mode(g, 6u);
}

ROUTINE(password_display_leave) {
    unsigned i;
    leave_password_screen(g);
    for (i = 0u; i < 4u; i++) {
        set_obj8(g, i, 0u);
    }
}

static uint8_t odd_bits(uint8_t value) {
    uint8_t count = 0u;
    while (value != 0u) {
        count = (uint8_t)(count + (value & 1u));
        value >>= 1;
    }
    return count & 1u;
}

ROUTINE(make_password) {
    static const uint32_t masks[] = {
        MAKE_PASSWORD_DATA, MAKE_PASSWORD_DATA_2, MAKE_PASSWORD_DATA_3,
        MAKE_PASSWORD_DATA_4, MAKE_PASSWORD_DATA_5, MAKE_PASSWORD_DATA_6,
    };
    uint8_t extra;
    uint8_t key;
    unsigned i;
    int at;
    set_obj8(g, VALUES, ram8(g, WRAM_ARMOUR));
    set_obj8(g, VALUES + 1u, ram8(g, WRAM_HEART_TANKS));
    set_obj8(g, VALUES + 2u, 0u);
    for (at = 0x0E; at >= 0; at -= 2) {
        uint8_t bit = (uint8_t)((ram8(g, WRAM_WEAPON_ENERGY + (uint32_t)at) >> 6) & 1u);
        set_obj8(g, VALUES + 2u, (uint8_t)((obj8(g, VALUES + 2u) << 1) | bit));
    }
    set_obj8(g, VALUES + 2u, (uint8_t)(obj8(g, VALUES + 2u) ^ 0xFFu));
    set_obj8(g, VALUES + 4u, 3u);
    set_obj8(g, VALUES + 3u, 0x80u);
    if (ram8(g, WRAM_OPENING_DONE) != 0u) {
        set_obj8(g, VALUES + 3u, obj8(g, VALUES + 3u) | 0x40u);
    }
    random(g);
    set_obj8(g, VALUES + 5u, (uint8_t)(g->a & 3u));
    if ((ram8(g, WRAM_UPPERCUT) & 0x80u) != 0u) {
        set_obj8(g, VALUES + 5u, obj8(g, VALUES + 5u) | 4u);
    }
    pack_hunter_state(g);
    if (obj8(g, VALUES + 2u) == 0u) {
        set_obj8(g, VALUES + 4u, obj8(g, VALUES + 4u) & 0x0Fu);
    }
    for (i = 0u; i < 5u; i++) {
        extra = (uint8_t)(odd_bits(obj8(g, VALUES + i)) << (3u + i));
        set_obj8(g, VALUES + 5u, obj8(g, VALUES + 5u) | extra);
    }
    set_obj8(g, SCRATCH, obj8(g, VALUES + 5u) & 3u);
    key = (uint8_t)((obj8(g, SCRATCH) << 4) | obj8(g, SCRATCH));
    set_obj8(g, SCRATCH, key);
    for (i = 0u; i < 5u; i++) {
        set_obj8(g, VALUES + i, (uint8_t)(obj8(g, VALUES + i) ^ obj8(g, SCRATCH)));
    }
    for (at = 0x0F; at >= 0; at--) {
        g->x = (uint16_t)at;
        set_obj8(g, SCRATCH, 0u);
        for (i = 0u; i < 6u; i++) {
            uint8_t mask = rom8(g, masks[i] + (uint32_t)at);
            if (mask != 0u) {
                uint8_t set = (uint8_t)((uint8_t)(mask & obj8(g, VALUES + i)) >= mask ? 1u : 0u);
                set_obj8(g, SCRATCH, (uint8_t)((obj8(g, SCRATCH) << 1) | set));
            }
        }
        set_obj8(g, DIGITS + (uint32_t)at, obj8(g, SCRATCH));
        g->y = (uint8_t)((uint8_t)(at << 3) + obj8(g, SCRATCH));
        set_a8(g, rom8(g, MAKE_PASSWORD_DATA_7 + g->y));
        set_ram8(g, SAVED_DIGITS + (uint32_t)at, (uint8_t)g->a);
    }
    g->x = 0xFFu;
}

ROUTINE(read_password_bit) {
    uint8_t place = (uint8_t)g->y;
    uint8_t mask;
    for (;;) {
        g->x = (uint8_t)((uint8_t)(place << 4) + obj8(g, INDEX));
        mask = rom8(g, MAKE_PASSWORD_DATA + g->x);
        if (mask != 0u) {
            break;
        }
        place++;
    }
    set_a8(g, mask);
    g->x = place;
    g->c = (obj8(g, SCRATCH) & 0x80u) != 0u;
    set_obj8(g, SCRATCH, (uint8_t)(obj8(g, SCRATCH) << 1));
    if (g->c) {
        set_a8(g, (uint8_t)(mask | obj8(g, PARTS + g->x)));
        set_obj8(g, PARTS + g->x, (uint8_t)g->a);
    }
    g->y = (uint8_t)(place + 1u);
}

static void reject_password(Game *g) {
    clear_password_progress(g);
    set_a8(g, 0x5Au);
    sound_queue_centred_long(g);
    g->z = false;
}

static uint8_t part(const Game *g, unsigned i) {
    return obj8(g, PARTS + i);
}

static void restore_progress(Game *g) {
    uint8_t tanks;
    uint8_t hearts;
    uint8_t count = 0u;
    uint8_t weapons;
    int at;
    set_ram8(g, WRAM_UPPERCUT, 0u);
    set_ram8(g, WRAM_ARMOUR, part(g, 0u));
    set_obj8(g, SCRATCH, part(g, 0u) & 0xF0u);
    for (at = 0; at < 4; at++) {
        set_ram8(g, WRAM_SUB_TANKS + (uint32_t)at, 0u);
    }
    g->x = 0u;
    do {
        tanks = obj8(g, SCRATCH) & 0x80u;
        if (tanks != 0u) {
            set_ram8(g, WRAM_SUB_TANKS + g->x, tanks);
            g->x = (uint8_t)(g->x + 1u);
        }
        set_obj8(g, SCRATCH, (uint8_t)(obj8(g, SCRATCH) << 1));
    } while (obj8(g, SCRATCH) != 0u);
    hearts = part(g, 1u);
    set_ram8(g, WRAM_HEART_TANKS, hearts);
    while (hearts != 0u) {
        count = (uint8_t)(count + (hearts & 1u));
        hearts >>= 1;
    }
    g->y = count;
    set_ram8(g, WRAM_MAX_HEALTH, (uint8_t)((count << 1) + 0x10u));
    weapons = (uint8_t)(part(g, 2u) ^ 0xFFu);
    for (at = 0x0E; at >= 0; at -= 2) {
        set_ram8(g, WRAM_WEAPON_ENERGY + (uint32_t)at, (weapons & 0x80u) != 0u ? 0x40u : 0u);
        weapons = (uint8_t)(weapons << 1);
    }
    set_obj8(g, SCRATCH, weapons);
    g->x = 0xFEu;
    if ((part(g, 0u) & 0x04u) != 0u) {
        set_ram8(g, WRAM_GIGA_ENERGY + 1u, 0x40u);
    }
    if ((part(g, 0u) & 0x01u) != 0u) {
        set_ram8(g, 0x1FCDu, 0x40u);
    }
}

ROUTINE(read_password) {
    uint8_t key;
    uint8_t flag;
    unsigned i;
    int at;
    for (i = 0u; i < 6u; i++) {
        set_obj8(g, PARTS + i, 0u);
    }
    set_obj8(g, INDEX, 0x0Fu);
    for (at = 0x0F; at >= 0; at--) {
        g->y = 0u;
        g->x = obj8(g, INDEX);
        set_obj8(g, SCRATCH, (uint8_t)(obj8(g, DIGITS + g->x) << 5));
        read_password_bit(g);
        read_password_bit(g);
        read_password_bit(g);
        set_obj8(g, INDEX, (uint8_t)(obj8(g, INDEX) - 1u));
    }
    set_obj8(g, SCRATCH, obj8(g, EXTRA) & 3u);
    key = (uint8_t)((obj8(g, SCRATCH) << 4) | obj8(g, SCRATCH));
    set_obj8(g, SCRATCH, key);
    for (i = 0u; i < 5u; i++) {
        set_obj8(g, PARTS + i, (uint8_t)(part(g, i) ^ obj8(g, SCRATCH)));
    }
    for (i = 0u; i < 5u; i++) {
        set_obj8(g, SCRATCH, part(g, i));
        set_obj8(g, PARITY, (uint8_t)((obj8(g, EXTRA) >> (3u + i)) & 1u));
        check_password_parity(g);
        if (!g->z) {
            reject_password(g);
            return;
        }
    }
    restore_progress(g);
    flag = part(g, 3u) & 0x40u;
    set_a8(g, flag);
    if (flag != 0u) {
        set_ram8(g, WRAM_OPENING_DONE, flag);
    } else {
        set_ram8(g, WRAM_OPENING_DONE, 0u);
        if ((part(g, 0u) | part(g, 1u)) != 0u || part(g, 2u) != 0xFFu) {
            reject_password(g);
            return;
        }
    }
    unpack_hunter_state(g);
    set_ram8(g, WRAM_FINAL_STAGE, 0u);
    if (part(g, 2u) == 0u) {
        set_a8(g, part(g, 4u) >> 4);
        if ((uint8_t)g->a >= 5u) {
            reject_password(g);
            return;
        }
        set_ram8(g, WRAM_FINAL_STAGE, (uint8_t)g->a);
    }
    if ((obj8(g, EXTRA) & 0x04u) != 0u) {
        if (part(g, 2u) != 0u) {
            reject_password(g);
            return;
        }
        g->a = ram16(g, WRAM_PAD1_HELD);
        if (g->a == 0xC610u) {
            set_ram8(g, WRAM_UPPERCUT, 0x80u);
        }
    }
    set_a8(g, 2u);
    set_ram8(g, WRAM_LIVES, 2u);
    set_ram8(g, WRAM_STAGE, 0u);
    g->z = true;
}

ROUTINE(find_password_digits) {
    int at;
    for (at = 0x0F; at >= 0; at--) {
        uint8_t digit = 7u;
        set_obj16(g, SCRATCH, (uint16_t)((uint16_t)(at << 3) + (uint16_t)MAKE_PASSWORD_DATA_7));
        while (mem8(g, DATA_BANK + obj16(g, SCRATCH) + digit) != obj8(g, VALUES + (uint32_t)at)) {
            digit--;
        }
        g->y = digit;
        set_a8(g, digit);
        set_obj8(g, DIGITS + (uint32_t)at, digit);
    }
    g->x = 0xFFu;
}

ROUTINE(check_password_parity) {
    uint8_t value = obj8(g, SCRATCH);
    uint8_t count = 0u;
    while (value != 0u) {
        count = (uint8_t)(count + (value & 1u));
        value >>= 1;
    }
    g->x = count;
    set_a8(g, (uint8_t)((count ^ obj8(g, PARITY)) & 1u));
    g->z = (uint8_t)g->a == 0u;
}

static void add_bits(Game *g, uint32_t field, uint8_t bits) {
    set_obj8(g, field, obj8(g, field) | bits);
}

static void drop_bits(Game *g, uint32_t field, uint8_t bits) {
    set_obj8(g, field, obj8(g, field) & (uint8_t)~bits);
}

ROUTINE(pack_hunter_state) {
    static const uint8_t shifts[] = {5u, 2u, 3u};
    static const uint8_t targets[] = {VALUES + 4u, VALUES + 4u, VALUES + 3u};
    static const uint8_t present[] = {4u, 2u, 1u};
    static const uint8_t gone_bits[] = {2u, 1u, 0x80u};
    static const uint8_t gone_targets[] = {VALUES + 4u, VALUES + 4u, VALUES + 3u};
    int hunter;
    for (hunter = 2; hunter >= 0; hunter--) {
        uint8_t state = ram8(g, WRAM_HUNTER_STATE + (uint32_t)hunter);
        uint8_t stage = state & 0x0Fu;
        if (stage != 0u) {
            add_bits(g, targets[hunter], (uint8_t)((stage - 1u) << shifts[hunter]));
        }
        if ((state & 0x80u) != 0u) {
            drop_bits(g, gone_targets[hunter], gone_bits[hunter]);
        } else if (state != 0u) {
            add_bits(g, VALUES + 3u, present[hunter]);
        }
    }
    set_a8(g, (uint8_t)(obj8(g, VALUES + 3u) ^ 7u));
    set_obj8(g, VALUES + 3u, (uint8_t)g->a);
}

static void unpack_hunter(Game *g, uint32_t hunter, uint8_t stage, bool beaten, bool gone) {
    set_ram8(g, WRAM_HUNTER_STATE + hunter, (uint8_t)((stage & 7u) + 1u));
    if (!beaten) {
        set_ram8(g, WRAM_HUNTER_STATE + hunter, ram8(g, WRAM_HUNTER_STATE + hunter) | 0x80u);
    } else if (gone) {
        set_ram8(g, WRAM_HUNTER_STATE + hunter, 0u);
    }
}

ROUTINE(unpack_hunter_state) {
    uint8_t first = part(g, 3u);
    uint8_t second = part(g, 4u);
    set_ram8(g, WRAM_HUNTER_STATE + 2u, 0u);
    set_ram8(g, WRAM_HUNTER_STATE + 1u, 0u);
    set_ram8(g, WRAM_HUNTER_STATE, 0u);
    unpack_hunter(g, 2u, first >> 3, (first & 0x80u) != 0u, (first & 0x01u) != 0u);
    unpack_hunter(g, 1u, second >> 2, (second & 0x01u) != 0u, (first & 0x02u) != 0u);
    unpack_hunter(g, 0u, second >> 5, (second & 0x02u) != 0u, (first & 0x04u) != 0u);
}

ROUTINE(draw_password_digits) {
    uint16_t page = g->dp;
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    uint16_t at;
    for (at = FIRST_DIGIT_PAGE; at < END_DIGIT_PAGE; at = (uint16_t)(at + 0x20u)) {
        g->dp = at;
        g->a = at;
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        draw_password_digit(g);
    }
    g->dp = page;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(draw_password_digit) {
    if (obj8(g, MODE) == 0u) {
        uint8_t place;
        set_obj8(g, MODE, (uint8_t)(obj8(g, MODE) + 1u));
        set_obj8(g, 0x18u, 0u);
        set_obj8(g, 0x16u, 0x55u);
        place = (uint8_t)((uint16_t)(g->dp - FIRST_DIGIT_PAGE) >> 5);
        set_obj8(g, 0x0Bu, place);
        set_obj8(g, ROW, (uint8_t)(place / 4u));
        g->x = place % 4u;
        set_obj8(g, 0x05u, rom8(g, DRAW_PASSWORD_DIGIT_DATA + g->x));
        set_obj8(g, 0x06u, 0u);
        g->x = obj8(g, ROW);
        set_obj8(g, 0x08u, rom8(g, DRAW_PASSWORD_DIGIT_DATA_2 + g->x));
        set_obj8(g, 0x09u, 0u);
    }
    if (ram8(g, WRAM_BACK_LAYER_STATE) != 0u) {
        set_obj8(g, 0x11u, 0x38u);
        set_a8(g, ram8(g, 0x1E98u));
    } else {
        g->x = obj8(g, 0x0Bu);
        set_ram8(g, 0x0000u, ram8(g, 0x1E64u + g->x));
        g->x = (uint8_t)((uint8_t)(obj8(g, 0x0Bu) << 3) + ram8(g, 0x0000u));
        g->x = rom8(g, MAKE_PASSWORD_DATA_7 + g->x);
        set_obj8(g, 0x11u, rom8(g, DRAW_PASSWORD_DIGIT_DATA_3 + g->x) | 0x30u);
        set_a8(g, (uint8_t)g->x);
    }
    set_anim(g);
    draw_on_screen(g);
}

static void start_palette_zone(Game *g, uint16_t page, uint8_t zone) {
    g->dp = page;
    set_obj8(g, SHOWN, (uint8_t)(obj8(g, SHOWN) + 1u));
    set_obj8(g, 0x0Au, 0x33u);
    set_a8(g, zone);
    set_obj8(g, 0x0Bu, zone);
    set_obj8(g, 0x01u, 0u);
    set_obj8(g, 0x02u, 0u);
}

ROUTINE(start_password_palettes) {
    uint16_t page = g->dp;
    set_ram8(g, WRAM_PLAYER_HEALTH, 1u);
    start_palette_zone(g, PALETTE_PAGE_1, 0x49u);
    start_palette_zone(g, PALETTE_PAGE_2, 0x4Au);
    g->dp = page;
}

ROUTINE(step_password_palettes) {
    uint16_t page = g->dp;
    g->dp = PALETTE_PAGE_1;
    update_palette_zone(g);
    g->dp = PALETTE_PAGE_2;
    update_palette_zone(g);
    g->dp = page;
}

ROUTINE(draw_password_button_long) {
    uint16_t page = g->dp;
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    g->dp = BUTTON_PAGE;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    draw_password_button(g);
    g->dp = page;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(draw_password_button) {
    uint8_t animation = 0x0Au;
    if (obj8(g, MODE) == 0u) {
        set_obj8(g, MODE, (uint8_t)(obj8(g, MODE) + 1u));
        set_obj8(g, 0x18u, 0u);
        set_obj8(g, 0x16u, 0x55u);
        set_obj8(g, 0x07u, 0u);
        set_obj8(g, 0x08u, 0xC3u);
        set_obj8(g, 0x09u, 0u);
    }
    set_obj8(g, 0x04u, 0u);
    set_obj8(g, 0x05u, 0x4Eu);
    set_obj8(g, 0x06u, 0u);
    g->x = ram8(g, WRAM_BACK_LAYER_STATE);
    if (g->x != 0u) {
        g->x = ram8(g, 0x1E98u);
        if (g->x != 8u) {
            set_obj8(g, 0x05u, 0x80u);
            animation = 0x0Cu;
        }
    }
    set_a8(g, animation);
    set_anim(g);
    set_obj8(g, 0x11u, 0x3Eu);
    draw_on_screen(g);
}

ROUTINE(move_password_cursor) {
    uint8_t pad = ram8(g, WRAM_PAD1_PRESSED + 1u);
    set_a8(g, pad);
    if ((pad & 0x08u) != 0u) {
        set_obj8(g, ROW, (uint8_t)(obj8(g, ROW) - 1u));
    }
    if ((pad & 0x04u) != 0u) {
        set_obj8(g, ROW, (uint8_t)(obj8(g, ROW) + 1u));
    }
    set_a8(g, obj8(g, ROW));
    if (obj8(g, ROW) >= 4u) {
        return;
    }
    set_a8(g, pad);
    if ((pad & 0x02u) != 0u) {
        set_obj8(g, COLUMN, (uint8_t)(obj8(g, COLUMN) - 1u));
    }
    if ((pad & 0x01u) != 0u) {
        set_obj8(g, COLUMN, (uint8_t)(obj8(g, COLUMN) + 1u));
    }
}

ROUTINE(clear_password_progress) {
    int at;
    set_ram8(g, WRAM_UPPERCUT, 0u);
    set_ram8(g, WRAM_ARMOUR, 0u);
    for (at = 0; at < 4; at++) {
        set_ram8(g, WRAM_SUB_TANKS + (uint32_t)at, 0u);
    }
    set_ram8(g, WRAM_HEART_TANKS, 0u);
    set_a8(g, 0x10u);
    set_ram8(g, WRAM_MAX_HEALTH, 0x10u);
    for (at = 0x12; at >= 0; at -= 2) {
        set_ram8(g, WRAM_WEAPON_ENERGY + (uint32_t)at, 0u);
    }
    g->x = 0xFEu;
    set_ram8(g, WRAM_OPENING_DONE, 0u);
    set_ram8(g, WRAM_FINAL_STAGE, 0u);
    set_ram8(g, WRAM_HUNTER_STATE + 2u, 0u);
    set_ram8(g, WRAM_HUNTER_STATE + 1u, 0u);
    set_ram8(g, WRAM_HUNTER_STATE, 0u);
}
