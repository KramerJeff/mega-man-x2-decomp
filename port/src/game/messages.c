#include "common.h"

#define LINE_ADDRESS 0x6Au
#define COLUMN 0x6Cu
#define LETTER_ATTR 0x6Eu
#define LETTER_WAIT 0x6Fu
#define TEXT_POINTER 0x68u
#define SCRATCH 0x00u
#define SCRATCH_ATTR 0x01u
#define SCROLL_COUNT 0x04u
#define MESSAGE_BANK 0x270000u
#define MESSAGE_TASK_SLOT 0x30u
#define TASK_MESSAGE_ADDRESS 0xE6B3u
#define CURSOR_TILE 0x25u
#define UNDERLINE_TILE 0x2Bu
#define SPACE_TILE 0x20u

static void run_message_loop(Game *g);
static void print_letter(Game *g);

static uint16_t tilemap_address(uint16_t at) {
    return (uint16_t)((at & 0x07FFu) | 0x0800u);
}

static uint8_t queue_size(const Game *g) {
    return obj8(g, WRAM_TILEMAP_QUEUE_SIZE);
}

static void set_queue_size(Game *g, uint8_t size) {
    set_a8(g, size);
    set_obj8(g, WRAM_TILEMAP_QUEUE_SIZE, size);
}

static uint8_t read_byte(Game *g) {
    read_message_byte(g);
    return (uint8_t)g->a;
}

ROUTINE(read_message_byte) {
    set_a8(g, mem8(g, MESSAGE_BANK + obj16(g, TEXT_POINTER) + (uint8_t)g->y));
    g->y = (uint8_t)(g->y + 1u);
    g->db = 0x06u;
}

static void put_letter(Game *g, uint8_t at, uint8_t tile) {
    set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + at, tile);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + at, obj8(g, LETTER_ATTR));
    set_ram8(g, WRAM_TILEMAP_QUEUE + at, 0x80u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + at, tilemap_address((uint16_t)(obj16(g, LINE_ADDRESS) + obj16(g, COLUMN) + 0x20u)));
}

static void print_letter(Game *g) {
    uint8_t at = queue_size(g);
    put_letter(g, at, (uint8_t)g->a);
    set_obj16(g, COLUMN, (uint16_t)(obj16(g, COLUMN) + 1u));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + at, 2u);
    g->x = at;
    set_queue_size(g, (uint8_t)(at + 6u));
    if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u) {
        at = queue_size(g);
        g->x = at;
        set_a8(g, ram8(g, WRAM_VRAM_QUEUE + 254u + at));
        if ((uint8_t)g->a != SPACE_TILE) {
            put_letter(g, at, UNDERLINE_TILE);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + at, 2u);
            set_queue_size(g, (uint8_t)(at + 6u));
        }
    }
}

static void wait_after_letter(Game *g) {
    uint8_t wait = obj8(g, LETTER_WAIT);
    uint8_t speed;
    g->x = wait;
    if (wait != 0u) {
        if (wait != 1u && ram8(g, WRAM_ENDING_STARTED) == 0u) {
            uint16_t at = g->y;
            if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u) {
                random(g);
                set_a8(g, (uint8_t)((g->a & 3u) + 1u));
            } else {
                set_a8(g, 0x1Eu);
            }
            sound_queue(g);
            g->y = at;
        }
        g->x = obj8(g, LETTER_WAIT);
        check_message_button(g);
        if (!g->z) {
            g->x = 1u;
        }
        set_a8(g, (uint8_t)g->x);
        task_wait(g);
    }
    speed = ram8(g, WRAM_MESSAGE_SPEED);
    set_a8(g, ram8(g, WRAM_PLAYER_PAD_HELD + 1u));
    g->x = (g->a & PAD_START) != 0u ? 8u : speed;
    set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, (uint8_t)g->x);
}

static void letter_done(Game *g) {
    uint8_t timer = ram8(g, WRAM_MESSAGE_LETTER_TIMER);
    if ((timer & 0x80u) == 0u) {
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, (uint8_t)(timer - 1u));
        if (timer != 1u) {
            return;
        }
    }
    wait_after_letter(g);
}

static void new_line(Game *g) {
    uint16_t moved = (uint16_t)(obj16(g, LINE_ADDRESS) + 0x20u);
    uint16_t carry = moved < 0x20u ? 1u : 0u;
    set_obj16(g, LINE_ADDRESS, tilemap_address(moved));
    set_obj16(g, COLUMN, 0u);
    g->a = (uint16_t)((uint8_t)g->y + obj16(g, TEXT_POINTER) + carry);
    set_obj16(g, TEXT_POINTER, g->a);
    g->y = 0u;
}

static void wait_button(Game *g) {
    bump8(g, WRAM_MESSAGE_PAUSED, 1);
    yield_task(g);
    for (;;) {
        check_message_button(g);
        if (!g->z) {
            break;
        }
        set_a8(g, ram8(g, WRAM_FRAME_COUNTER) & 0x10u);
        if ((uint8_t)g->a != 0u) {
            draw_message_cursor(g);
        } else {
            clear_message_cursor(g);
        }
        yield_task(g);
    }
    set_ram8(g, WRAM_MESSAGE_PAUSED, 0u);
    clear_message_cursor(g);
}

static void end_message(Game *g) {
    set_ram8(g, WRAM_MESSAGE_RUNNING, 0u);
    set_ram8(g, WRAM_MESSAGE_CUE, 0u);
    set_a8(g, 1u);
    set_ram8(g, WRAM_MESSAGE_PAUSED, 1u);
    task_end(g);
}

static void indent(Game *g) {
    g->a = read_byte(g);
    g->a = (uint16_t)(g->a + obj16(g, COLUMN));
    set_obj16(g, COLUMN, g->a);
}

static void marked_letter(Game *g, uint8_t mark) {
    uint8_t at;
    uint16_t address;
    set_obj8(g, SCRATCH, mark);
    at = queue_size(g);
    set_ram8(g, WRAM_TILEMAP_QUEUE + at, 0x81u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 6u + at, 0x81u);
    address = tilemap_address((uint16_t)(obj16(g, LINE_ADDRESS) + obj16(g, COLUMN)));
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + at, address);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 7u + at, tilemap_address((uint16_t)(address + 0x20u)));
    set_obj16(g, COLUMN, (uint16_t)(obj16(g, COLUMN) + 1u));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + at, 2u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 9u + at, 2u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + at, obj8(g, SCRATCH));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + at, obj8(g, LETTER_ATTR));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 10u + at, read_byte(g));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 11u + at, obj8(g, LETTER_ATTR));
    g->x = at;
    set_queue_size(g, (uint8_t)(at + 0x0Cu));
}

static bool scrolled_a_row(Game *g) {
    uint16_t scroll;
    g->x = ram8(g, WRAM_MESSAGE_SCROLL_SLOW);
    if (g->x != 0u) {
        g->a = ram16(g, WRAM_FRAME_COUNTER) & 7u;
        if (g->a != 0u) {
            return false;
        }
    }
    scroll = (uint16_t)(ram8(g, WRAM_MESSAGE_SCROLL_SPEED) + obj16(g, WRAM_BG3_Y));
    set_obj16(g, WRAM_BG3_Y, scroll);
    g->a = scroll & 0xFFF8u;
    set_obj16(g, SCRATCH, g->a);
    g->a = ram16(g, WRAM_MESSAGE_LAST_SCROLL) & 0xFFF8u;
    return g->a != obj16(g, SCRATCH);
}

static void queue_blank_row(Game *g) {
    uint16_t scroll = obj16(g, WRAM_BG3_Y);
    uint8_t at;
    uint8_t first;
    set_ram16(g, WRAM_MESSAGE_LAST_SCROLL, scroll);
    first = queue_size(g);
    at = first;
    g->a = tilemap_address((uint16_t)(((uint16_t)(scroll + 0xE0u) & 0xFFF8u) << 2));
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + at, g->a);
    set_ram8(g, WRAM_TILEMAP_QUEUE + at, 0x80u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + at, 0x40u);
    set_obj16(g, SCROLL_COUNT, 0x20u);
    do {
        set_ram16(g, WRAM_TILEMAP_QUEUE + 4u + at, 0u);
        at = (uint8_t)(at + 2u);
        set_obj16(g, SCROLL_COUNT, (uint16_t)(obj16(g, SCROLL_COUNT) - 1u));
    } while (obj8(g, SCROLL_COUNT) != 0u);
    g->x = at;
    g->a = 0u;
    set_queue_size(g, (uint8_t)(first + 0x44u));
}

static void scroll_lines(Game *g) {
    bump8(g, WRAM_MESSAGE_PAUSED, 1);
    set_ram8(g, WRAM_MESSAGE_LINES, read_byte(g));
    do {
        while (!scrolled_a_row(g)) {
            yield_task(g);
        }
        queue_blank_row(g);
        yield_task(g);
        bump8(g, WRAM_MESSAGE_LINES, -1);
    } while (ram8(g, WRAM_MESSAGE_LINES) != 0u);
    set_ram8(g, WRAM_MESSAGE_PAUSED, 0u);
    set_a8(g, ram8(g, WRAM_ENDING_STARTED));
    if ((uint8_t)g->a == 0u) {
        yield_task(g);
    }
}

static void pause_message(Game *g) {
    bump8(g, WRAM_MESSAGE_PAUSED, 1);
    yield_task(g);
    check_message_button(g);
    if (!g->z) {
        read_message_byte(g);
    } else {
        read_message_byte(g);
        task_wait(g);
    }
    set_ram8(g, WRAM_MESSAGE_PAUSED, 0u);
    set_a8(g, ram8(g, WRAM_MESSAGE_SPEED));
    set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, (uint8_t)g->a);
}

static void set_position(Game *g) {
    set_obj8(g, LINE_ADDRESS, read_byte(g));
    set_obj8(g, LINE_ADDRESS + 1u, read_byte(g));
    g->a = (uint16_t)(((obj16(g, WRAM_BG3_Y) & 0x01F8u) << 2) + obj16(g, LINE_ADDRESS));
    set_obj16(g, LINE_ADDRESS, g->a);
    set_obj16(g, COLUMN, 0u);
}

static void next_cue(Game *g) {
    bump8(g, WRAM_MESSAGE_CUE, 1);
    yield_task(g);
}

static void set_cue(Game *g) {
    set_ram8(g, WRAM_MESSAGE_CUE, read_byte(g));
    yield_task(g);
}

static void plain_letter(Game *g) {
    read_message_byte(g);
    print_letter(g);
    letter_done(g);
}

static void control_code(Game *g, uint8_t code) {
    g->x = (uint8_t)((code & 0x0Fu) * 2u);
    switch (code & 0x0Fu) {
    case 0x0u: new_line(g); break;
    case 0x1u: wait_button(g); break;
    case 0x2u: end_message(g); break;
    case 0x3u: indent(g); break;
    case 0x4u: marked_letter(g, 0x49u); break;
    case 0x5u: marked_letter(g, 0x47u); break;
    case 0x6u: scroll_lines(g); break;
    case 0x7u: pause_message(g); break;
    case 0x8u: set_obj8(g, LETTER_WAIT, read_byte(g)); break;
    case 0x9u: set_position(g); break;
    case 0xAu: next_cue(g); break;
    case 0xBu: set_cue(g); break;
    case 0xCu: plain_letter(g); break;
    default: break;
    }
}

static void run_message_loop(Game *g) {
    for (;;) {
        uint8_t next = read_byte(g);
        if ((next & 0x80u) == 0u) {
            print_letter(g);
            letter_done(g);
        } else if ((next & 0x40u) == 0u) {
            control_code(g, next);
            if ((next & 0x0Fu) == 2u) {
                return;
            }
        } else {
            set_obj8(g, LETTER_ATTR, (uint8_t)((next & 0x0Fu) << 2) & 0x1Cu);
            set_a8(g, (uint8_t)((ram8(g, WRAM_MESSAGE) & 0x40u) >> 1));
            set_obj8(g, LETTER_ATTR, (uint8_t)(obj8(g, LETTER_ATTR) | g->a));
        }
    }
}

ROUTINE(task_message) {
    uint8_t message;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    wait_for_upload_room(g);
    set_a8(g, ram8(g, WRAM_MESSAGE));
    if ((g->a & 0x80u) == 0u) {
        g->y = 0x0Eu;
        queue_uploads(g);
    }
    yield_task(g);
    set_obj8(g, WRAM_MAIN_LAYERS, obj8(g, WRAM_MAIN_LAYERS) | 4u);
    set_obj8(g, WRAM_BG3_MAP, 0x0Au);
    message = (uint8_t)((ram8(g, WRAM_MESSAGE) & 0x3Fu) * 2u);
    g->x = message;
    set_obj16(g, TEXT_POINTER, rom16(g, MESSAGES + message));
    set_obj16(g, COLUMN, 0u);
    set_obj16(g, LETTER_ATTR, 0u);
    if (ram8(g, WRAM_LAYER_3_SCROLL_OFF) == 0u) {
        set_obj16(g, WRAM_BG3_X, 0u);
        set_obj16(g, WRAM_BG3_Y, 0u);
        set_ram16(g, WRAM_MESSAGE_LAST_SCROLL, 0u);
    }
    set_ram8(g, WRAM_MESSAGE_CUE, 0u);
    set_ram8(g, WRAM_MESSAGE_PAUSED, 0u);
    set_obj8(g, LETTER_WAIT, (uint8_t)(obj8(g, LETTER_WAIT) + 1u));
    g->y = 0u;
    set_a8(g, ram8(g, WRAM_MESSAGE_SPEED));
    set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, (uint8_t)g->a);
    run_message_loop(g);
}

ROUTINE(message_new_line) {
    new_line(g);
    run_message_loop(g);
}

ROUTINE(message_wait_button) {
    wait_button(g);
    run_message_loop(g);
}

ROUTINE(message_end) {
    end_message(g);
}

ROUTINE(message_indent) {
    indent(g);
    run_message_loop(g);
}

ROUTINE(message_marked_letter_49) {
    marked_letter(g, 0x49u);
    run_message_loop(g);
}

ROUTINE(message_marked_letter_47) {
    marked_letter(g, 0x47u);
    run_message_loop(g);
}

ROUTINE(message_scroll) {
    scroll_lines(g);
    run_message_loop(g);
}

ROUTINE(message_pause) {
    pause_message(g);
    run_message_loop(g);
}

ROUTINE(message_set_letter_wait) {
    set_obj8(g, LETTER_WAIT, read_byte(g));
    run_message_loop(g);
}

ROUTINE(message_set_position) {
    set_position(g);
    run_message_loop(g);
}

ROUTINE(message_next_cue) {
    next_cue(g);
    run_message_loop(g);
}

ROUTINE(message_set_cue) {
    set_cue(g);
    run_message_loop(g);
}

ROUTINE(message_plain_letter) {
    plain_letter(g);
    run_message_loop(g);
}

static void move_cursor(Game *g, uint8_t tile) {
    uint8_t at;
    set_obj8(g, SCRATCH, tile);
    set_obj8(g, SCRATCH_ATTR, 0x20u);
    at = queue_size(g);
    set_ram8(g, WRAM_TILEMAP_QUEUE + at, 0x80u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + at, 2u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + at, tilemap_address((uint16_t)(obj16(g, LINE_ADDRESS) + obj16(g, COLUMN) + 0x20u)));
    g->a = obj16(g, SCRATCH);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 4u + at, g->a);
    g->x = at;
    set_queue_size(g, (uint8_t)(at + 6u));
}

ROUTINE(clear_message_cursor) {
    move_cursor(g, 0u);
}

ROUTINE(draw_message_cursor) {
    move_cursor(g, CURSOR_TILE);
}

ROUTINE(wait_for_upload_room) {
    while (ram8(g, WRAM_VRAM_QUEUE_LOAD) >= 0x40u) {
        yield_task(g);
    }
    set_a8(g, ram8(g, WRAM_VRAM_QUEUE_LOAD));
}

ROUTINE(check_message_button) {
    set_a8(g, (uint8_t)((ram8(g, WRAM_PLAYER_PAD_HELD) | ram8(g, WRAM_PLAYER_PAD_HELD + 1u)) & 0xF0u));
    g->z = (uint8_t)g->a == 0u;
}

ROUTINE(start_message) {
    uint16_t x = g->x;
    uint16_t y = g->y;
    uint16_t page = g->dp;
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    set_ram8(g, WRAM_MESSAGE, (uint8_t)g->a);
    set_ram8(g, WRAM_MESSAGE_PRINT_LATER, 0u);
    set_ram8(g, WRAM_MESSAGE_SCROLL_SLOW, 0u);
    set_ram8(g, WRAM_MESSAGE_SPEED, 1u);
    set_ram8(g, WRAM_MESSAGE_SCROLL_SPEED, 2u);
    g->dp = 0u;
    g->x = MESSAGE_TASK_SLOT;
    set_ram8(g, WRAM_MESSAGE_RUNNING, MESSAGE_TASK_SLOT);
    g->a = TASK_MESSAGE_ADDRESS;
    task_start(g);
    g->dp = page;
    g->x = x;
    g->y = y;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}
