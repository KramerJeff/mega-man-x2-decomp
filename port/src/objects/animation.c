#include "helpers.h"

#define PART_ANIMATIONS 0x0885DDu
#define SCRIPT_BANK (ANIMATIONS & 0xFF0000u)
#define PART_ANIM_BANK (PART_ANIMATIONS & 0xFF0000u)
#define PALETTE_BANK (PALETTE_SCRIPTS & 0xFF0000u)
#define FRAME_BANK 0x050000u
#define NEW_FRAME 0x80u
#define LOOPS_AFTER 0x80u
#define KEEP_FRAME 0xFFu
#define LAST_PIECE 0x8000u
#define CX4_BANK 0x050000u
#define CX4_DMA_SOURCE 0x7F40u
#define CX4_DMA_SOURCE_BANK 0x7F42u
#define CX4_DMA_SIZE 0x7F43u
#define CX4_DMA_TARGET 0x7F45u

ROUTINE(player_set_anim) {
    set_anim(g);
}

ROUTINE(player_step_anim) {
    step_anim(g);
}

ROUTINE(player_set_state) {
    set_obj8(g, PLAYER_SUB_STATE, (uint8_t)g->a);
    set_obj8(g, PLAYER_STEP, 0u);
}

ROUTINE(player_set_run_speed) {
    g->a = 0x0178u;
    set_obj16(g, PLAYER_RUN_SPEED, g->a);
}

static void read_step(Game *g, uint32_t bank, uint16_t step) {
    set_obj16(g, OBJ_ANIM_STEP, step);
    set_obj8(g, OBJ_ANIM_TIMER, mem8(g, bank | step));
    set_obj8(g, OBJ_FRAME_FLAGS, mem8(g, (bank | step) + 1u));
    set_obj8(g, OBJ_FRAME, (uint8_t)(mem8(g, (bank | step) + 2u) | NEW_FRAME));
    g->a = (uint16_t)((step & 0xFF00u) | NEW_FRAME);
    g->y = 2u;
}

ROUTINE(step_anim) {
    uint8_t timer = (uint8_t)(obj8(g, OBJ_ANIM_TIMER) - 1u);
    set_obj8(g, OBJ_ANIM_TIMER, timer);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (timer != 0u) {
        return;
    }
    uint32_t sum = (uint32_t)obj16(g, OBJ_ANIM_STEP) + 3u;
    uint16_t step = (uint16_t)sum;
    if (obj8(g, OBJ_FRAME_FLAGS) & LOOPS_AFTER) {
        set_obj16(g, OBJ_ANIM_STEP, step);
        step = (uint16_t)(step + mem16(g, SCRIPT_BANK | step) + (sum >> 16));
    }
    read_step(g, SCRIPT_BANK, step);
}

ROUTINE(set_anim) {
    uint16_t number = (uint16_t)(g->a & 0xFFu);
    set_ram16(g, 0x0Eu, g->a);
    set_ram16(g, 0x0Cu, obj8(g, OBJ_SPRITE_SET));
    uint32_t entry = obj8(g, OBJ_SPRITE_SET) * 3u;
    uint16_t scripts = rom16(g, ANIMATIONS + entry);
    uint32_t bank = (uint32_t)rom8(g, ANIMATIONS + entry + 2u) << 16;
    set_obj16(g, OBJ_ANIM_STEP, scripts);
    read_step(g, bank, (uint16_t)(mem16(g, bank + scripts + number * 2u) + scripts));
    g->x = (uint16_t)(entry & 0xFFu);
}

static void place_part_frames(Game *g) {
    uint16_t step = obj16(g, OBJ_ANIM_STEP);
    set_obj8(g, OBJ_ANIM_TIMER, mem8(g, PART_ANIM_BANK | step));
    uint16_t count = mem8(g, (PART_ANIM_BANK | step) + 1u);
    set_obj8(g, OBJ_ANIM_FLAGS, mem8(g, (PART_ANIM_BANK | step) + 2u));
    step = (uint16_t)(step + 3u);
    set_ram16(g, 0u, count);
    uint16_t index = ram16(g, 0x0Cu);
    do {
        uint16_t part = ram16(g, WRAM_PART_LIST + index);
        uint32_t record = PART_ANIM_BANK | step;
        set_ram8(g, (uint16_t)(part + OBJ_ANIM_FLAGS), obj8(g, OBJ_ANIM_FLAGS));
        set_ram8(g, (uint16_t)(part + OBJ_GROUP), mem8(g, record));
        uint8_t frame = mem8(g, record + 1u);
        if (frame != KEEP_FRAME) {
            set_ram8(g, (uint16_t)(part + OBJ_FRAME), frame);
        }
        set_ram8(g, (uint16_t)(part + OBJ_LAYER), (uint8_t)(mem8(g, record + 2u) + obj8(g, OBJ_LAYER)));
        set_ram8(g, (uint16_t)(part + OBJ_ATTR), mem8(g, record + 3u));
        step = (uint16_t)(step + 4u);
        set_ram16(g, (uint16_t)(part + OBJ_X_SPEED), mem16(g, PART_ANIM_BANK | step));
        step = (uint16_t)(step + 2u);
        set_ram16(g, (uint16_t)(part + OBJ_Y_SPEED), mem16(g, PART_ANIM_BANK | step));
        step = (uint16_t)(step + 2u);
        index = (uint16_t)(index + 2u);
        set_ram16(g, 0x0Cu, index);
        count--;
        set_ram16(g, 0u, count);
    } while (count != 0u);
    set_obj16(g, OBJ_ANIM_STEP, step);
}

ROUTINE(step_part_anim) {
    uint8_t timer = (uint8_t)(obj8(g, OBJ_ANIM_TIMER) - 1u);
    set_obj8(g, OBJ_ANIM_TIMER, timer);
    if (timer != 0u) {
        return;
    }
    set_ram16(g, 0x0Cu, obj8(g, OBJ_GROUP));
    uint16_t step = obj16(g, OBJ_ANIM_STEP);
    if (mem8(g, PART_ANIM_BANK | step) == 0u) {
        step = (uint16_t)(step + 2u);
        set_obj16(g, OBJ_ANIM_STEP, step);
        uint16_t jump = mem16(g, PART_ANIM_BANK | step);
        if (jump == 0u) {
            return;
        }
        set_obj16(g, OBJ_ANIM_STEP, (uint16_t)(step + jump));
    }
    place_part_frames(g);
}

ROUTINE(set_part_anim) {
    uint16_t number = (uint16_t)(g->a & 0xFFu);
    set_ram16(g, 0x0Eu, g->a);
    set_ram16(g, 0x0Cu, obj8(g, OBJ_GROUP));
    uint16_t scripts = rom16(g, PART_ANIMATIONS + obj8(g, OBJ_SPRITE_SET) * 2u);
    set_obj16(g, OBJ_ANIM_STEP, scripts);
    set_obj16(g, OBJ_ANIM_STEP, (uint16_t)(mem16(g, PART_ANIM_BANK + scripts + number * 2u) + scripts));
    place_part_frames(g);
}

static uint16_t part_list_of(Game *g, uint16_t number) {
    set_ram16(g, 0x0Eu, (uint16_t)(number * 2u));
    uint16_t list = (uint16_t)(rom16(g, PART_LISTS + (uint16_t)(obj8(g, OBJ_SPRITE_SET) * 2u)) + number * 2u);
    return rom16(g, PART_LISTS + list);
}

ROUTINE(spawn_parts) {
    uint16_t at = part_list_of(g, (uint16_t)(g->a & 0xFFu));
    uint16_t count = rom8(g, PART_LISTS + at);
    set_ram16(g, 0u, count);
    at = (uint16_t)(at + 1u);
    set_obj8(g, OBJ_GROUP, ram8(g, WRAM_PART_LIST_SIZE));
    do {
        g->x = rom8(g, PART_LISTS + at);
        at = (uint16_t)(at + 1u);
        find_slot_by_kind(g);
        if (!g->z || ram8(g, WRAM_PART_LIST_SIZE) >= 0x40u) {
            remove_parts(g);
            set_ram8(g, WRAM_PART_LIST_SIZE, obj8(g, OBJ_GROUP));
            break;
        }
        uint16_t part = g->x;
        set_ram8(g, (uint16_t)(part + OBJ_ACTIVE), (uint8_t)(ram8(g, (uint16_t)(part + OBJ_ACTIVE)) + 1u));
        set_ram8(g, (uint16_t)(part + OBJ_TILE_BASE), obj8(g, OBJ_TILE_BASE));
        set_ram8(g, (uint16_t)(part + OBJ_TYPE), rom8(g, PART_LISTS + at));
        set_ram8(g, (uint16_t)(part + OBJ_PARAM), rom8(g, PART_LISTS + (uint16_t)(at + 1u)));
        set_ram8(g, (uint16_t)(part + OBJ_ATTR), (uint8_t)(rom8(g, PART_LISTS + (uint16_t)(at + 2u)) | obj8(g, OBJ_ATTR)));
        set_ram8(g, (uint16_t)(part + OBJ_LAYER), rom8(g, PART_LISTS + (uint16_t)(at + 3u)));
        at = (uint16_t)(at + 4u);
        set_ram16(g, (uint16_t)(part + OBJ_X), (uint16_t)(rom16(g, PART_LISTS + at) + obj16(g, OBJ_X)));
        at = (uint16_t)(at + 2u);
        g->a = (uint16_t)(rom16(g, PART_LISTS + at) + obj16(g, OBJ_Y));
        set_ram16(g, (uint16_t)(part + OBJ_Y), g->a);
        at = (uint16_t)(at + 2u);
        uint16_t index = ram8(g, WRAM_PART_LIST_SIZE);
        set_ram16(g, 2u, index);
        add_ram16(g, WRAM_PART_LIST_SIZE, 2);
        set_ram16(g, WRAM_PART_LIST + index, part);
        g->a = part;
        g->x = index;
        count--;
        set_ram16(g, 0u, count);
    } while (count != 0u);
    g->x &= 0xFFu;
    g->y = (uint16_t)(at & 0xFFu);
}

ROUTINE(place_parts) {
    uint16_t at = part_list_of(g, (uint16_t)(g->a & 0xFFu));
    uint16_t count = rom8(g, PART_LISTS + at);
    uint16_t index = obj8(g, OBJ_GROUP);
    set_ram16(g, 0u, count);
    set_ram16(g, 2u, index);
    at = (uint16_t)(at + 1u);
    do {
        uint16_t part = ram16(g, WRAM_PART_LIST + index);
        at = (uint16_t)(at + 3u);
        set_ram8(g, (uint16_t)(part + OBJ_ATTR), (uint8_t)(rom8(g, PART_LISTS + at) | obj8(g, OBJ_ATTR)));
        at = (uint16_t)(at + 2u);
        set_ram16(g, (uint16_t)(part + OBJ_X), (uint16_t)(rom16(g, PART_LISTS + at) + obj16(g, OBJ_X)));
        at = (uint16_t)(at + 2u);
        set_ram16(g, (uint16_t)(part + OBJ_Y), (uint16_t)(rom16(g, PART_LISTS + at) + obj16(g, OBJ_Y)));
        at = (uint16_t)(at + 2u);
        index = (uint16_t)(index + 2u);
        set_ram16(g, 2u, index);
        count--;
        set_ram16(g, 0u, count);
    } while (count != 0u);
}

ROUTINE(remove_parts) {
    uint16_t index = obj8(g, OBJ_GROUP);
    g->a = index;
    set_ram16(g, 2u, index);
    while (index != ram16(g, WRAM_PART_LIST_SIZE)) {
        g->a = ram16(g, WRAM_PART_LIST + index);
        set_ram16(g, g->a, 0u);
        index = (uint16_t)(index + 2u);
        set_ram16(g, 2u, index);
    }
    g->x = (uint8_t)index;
    g->y &= 0xFFu;
}

ROUTINE(move_parts) {
    uint16_t count = (uint16_t)(g->a & 0xFFu);
    set_ram16(g, 0u, count);
    uint16_t index = obj8(g, OBJ_GROUP);
    do {
        uint16_t part = ram16(g, WRAM_PART_LIST + index);
        uint16_t x = (uint16_t)(obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X) + ram16(g, (uint16_t)(part + OBJ_X)));
        set_ram16(g, (uint16_t)(part + OBJ_X), x);
        g->a = (uint16_t)(obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y) + ram16(g, (uint16_t)(part + OBJ_Y)));
        set_ram16(g, (uint16_t)(part + OBJ_Y), g->a);
        g->y = part;
        index = (uint16_t)(index + 2u);
        count--;
        set_ram16(g, 0u, count);
    } while (count != 0u);
    g->x = index;
}

static void load_script_colors(Game *g, uint16_t step) {
    uint16_t source = mem16(g, (PALETTE_BANK | step) + 1u);
    uint16_t count = obj8(g, OBJ_TILE_BASE);
    uint8_t color = obj8(g, OBJ_FRAME_FLAGS);
    uint8_t offset = 0u;
    set_ram16(g, 0u, source);
    set_ram16(g, 2u, count);
    do {
        set_ram16(g, WRAM_PALETTE + color, mem16(g, (PALETTE_BANK | source) + offset));
        color = (uint8_t)(color + 2u);
        offset = (uint8_t)(offset + 2u);
        count--;
        set_ram16(g, 2u, count);
    } while (count != 0u);
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    g->x = color;
    g->y = offset;
}

ROUTINE(step_palette_script) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS) != 0u) {
        return;
    }
    uint8_t timer = (uint8_t)(obj8(g, OBJ_ANIM_TIMER) - 1u);
    set_obj8(g, OBJ_ANIM_TIMER, timer);
    if (timer != 0u) {
        return;
    }
    uint16_t step = (uint16_t)(obj16(g, OBJ_ANIM_STEP) + 3u);
    if (mem8(g, PALETTE_BANK | step) == 0u) {
        step = (uint16_t)(step + 1u);
        step = (uint16_t)(step + mem16(g, PALETTE_BANK | step));
    }
    set_obj16(g, OBJ_ANIM_STEP, step);
    set_obj8(g, OBJ_ANIM_TIMER, mem8(g, PALETTE_BANK | step));
    load_script_colors(g, step);
}

ROUTINE(set_palette_script) {
    uint16_t step = rom16(g, PALETTE_SCRIPTS + (g->a & 0xFFu) * 2u);
    set_obj8(g, OBJ_FRAME_FLAGS, mem8(g, PALETTE_BANK | step));
    step = (uint16_t)(step + 1u);
    set_obj8(g, OBJ_TILE_BASE, mem8(g, PALETTE_BANK | step));
    step = (uint16_t)(step + 1u);
    set_obj16(g, OBJ_ANIM_STEP, step);
    set_obj8(g, OBJ_ANIM_TIMER, mem8(g, PALETTE_BANK | step));
    load_script_colors(g, step);
}

ROUTINE(load_frame_tiles) {
    uint8_t frame = obj8(g, OBJ_FRAME);
    if (!(frame & NEW_FRAME)) {
        return;
    }
    frame = (uint8_t)(frame & ~NEW_FRAME);
    set_obj8(g, OBJ_FRAME, frame);
    uint16_t tiles = ram16(g, WRAM_SLOT_TILE_ADDRESS + obj8(g, OBJ_GROUP) * 2u);
    set_ram16(g, 0u, tiles);
    uint16_t set = obj16(g, OBJ_TILE_SET);
    uint16_t piece = (uint16_t)(mem16(g, FRAME_BANK + set + frame * 2u) + set);
    uint16_t entry = ram8(g, WRAM_VRAM_QUEUE_SIZE);
    if (mem8(g, FRAME_BANK | piece) == 0u) {
        return;
    }
    for (;;) {
        uint32_t record = FRAME_BANK | piece;
        set_ram8(g, (uint16_t)(WRAM_VRAM_QUEUE + entry), 0x80u);
        add_ram8(g, WRAM_VRAM_QUEUE_LOAD, mem8(g, record) >> 1);
        set_ram8(g, (uint16_t)(WRAM_VRAM_QUEUE + 7u + entry), mem8(g, record + 3u));
        set_ram16(g, (uint16_t)(WRAM_VRAM_QUEUE + 3u + entry), (uint16_t)(mem8(g, record) << 4));
        set_ram16(g, (uint16_t)(WRAM_VRAM_QUEUE + 5u + entry), (uint16_t)(mem16(g, record + 1u) + tiles));
        uint16_t base = (uint16_t)(obj8(g, OBJ_TILE_BASE) << 4);
        set_ram16(g, 2u, base);
        uint16_t target = mem16(g, record + 4u);
        uint32_t sum = (uint32_t)(target & ~LAST_PIECE) + base;
        set_ram16(g, (uint16_t)(WRAM_VRAM_QUEUE + 1u + entry), (uint16_t)sum);
        if (target & LAST_PIECE) {
            break;
        }
        sum = (uint32_t)entry + 8u + (sum >> 16);
        entry = (uint16_t)sum;
        piece = (uint16_t)(piece + 6u + (sum >> 16));
    }
    set_ram8(g, WRAM_VRAM_QUEUE_SIZE, (uint8_t)(entry + 8u));
}

static uint16_t take_frame(Game *g) {
    uint8_t frame = (uint8_t)(obj8(g, OBJ_FRAME) & ~NEW_FRAME);
    set_obj8(g, OBJ_FRAME, frame);
    uint16_t set = obj16(g, OBJ_TILE_SET);
    return (uint16_t)(mem16(g, FRAME_BANK + set + frame * 2u) + set);
}

ROUTINE(load_frame_tiles_cx4) {
    uint16_t piece = take_frame(g);
    if (mem8(g, FRAME_BANK | piece) == 0u) {
        return;
    }
    for (;;) {
        uint32_t record = FRAME_BANK | piece;
        reg_write8(g, CX4_BANK | CX4_DMA_SOURCE_BANK, mem8(g, record + 3u));
        reg_write16(g, CX4_BANK | CX4_DMA_SIZE, (uint16_t)(mem8(g, record) << 4));
        reg_write16(g, CX4_BANK | CX4_DMA_SOURCE, mem16(g, record + 1u));
        uint16_t target = mem16(g, record + 4u);
        reg_write16(g, CX4_BANK | CX4_DMA_TARGET, (uint16_t)(target & ~LAST_PIECE));
        g->a = 0u;
        cx4_start_dma(g);
        if (target & LAST_PIECE) {
            break;
        }
        piece = (uint16_t)(piece + 6u);
    }
}

static void write_low_bank(Game *g, uint16_t address, uint8_t value) {
    if (address < 0x2000u) {
        set_ram8(g, address, value);
    } else {
        reg_write8(g, address, value);
    }
}

ROUTINE(load_frame_tiles_ram) {
    uint16_t tiles = ram16(g, WRAM_SLOT_TILE_ADDRESS + obj8(g, OBJ_GROUP) * 2u);
    set_ram16(g, 0u, tiles);
    uint16_t piece = take_frame(g);
    if (mem8(g, FRAME_BANK | piece) == 0u) {
        return;
    }
    for (;;) {
        uint32_t record = FRAME_BANK | piece;
        uint16_t left = (uint16_t)((mem8(g, record) << 4) - 1u);
        set_ram16(g, 2u, left);
        uint16_t source = (uint16_t)(mem16(g, record + 1u) + ram16(g, 0u));
        set_ram16(g, 4u, source);
        uint16_t target = mem16(g, record + 4u);
        uint16_t to = (uint16_t)(target & ~LAST_PIECE);
        do {
            write_low_bank(g, to, ram8(g, 0x10000u + source));
            source++;
            to++;
        } while (left-- != 0u);
        if (target & LAST_PIECE) {
            break;
        }
        piece = (uint16_t)(piece + 6u);
    }
}
