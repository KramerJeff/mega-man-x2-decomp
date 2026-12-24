#include "helpers.h"

#define PAD_HIGH (WRAM_PLAYER_PAD_HELD + 1u)
#define PAD_HIGH_KEPT 0xCFu
#define PAD_LOW_KEPT 0x30u
#define PAD_START 0x10u
#define PAD_A 0x80u
#define TIME_MASK 0x3Fu
#define INPUT_BYTES 0x1C00u
#define SPARE_BYTE 0x00u

#define RECORD_TIME 0x0001u
#define RECORD_LAST_PAD 0x0004u
#define RECORD_PLACE 0x0008u
#define RECORD_FRAME 0x000Au
#define RECORD_STAGE 0x000Bu
#define RECORD_CHECKPOINT 0x000Cu
#define RECORD_END 0x000Du
#define RECORD_SUB_TANKS 0x0010u
#define RECORD_MAX_HEALTH 0x0014u
#define RECORD_ARMOUR 0x0015u
#define RECORD_ITEMS 0x0016u
#define RECORD_HEART_TANKS 0x002Cu
#define RECORD_HUNTERS 0x002Du
#define RECORD_INPUTS 0x0040u

#define DEMO_TIME (WRAM_DEMO_STATE + RECORD_TIME)
#define DEMO_SEED (WRAM_DEMO_STATE + 0x02u)
#define DEMO_PLACE (WRAM_DEMO_STATE + RECORD_PLACE)
#define DEMO_END (WRAM_DEMO_STATE + RECORD_END)
#define DEMO_BANK 0x7Fu

#define SAVED_ITEMS (WRAM_SUB_TANKS + 4u)
#define SAVED_ITEM_BYTES 0x16u
#define SUB_TANKS 4u
#define HUNTERS 3u
#define DEMO_CLEARED_1 0x11FAEu
#define DEMO_CLEARED_2 0x11FB1u

enum {
    DEMO_START = 0,
    DEMO_PLAY = 2,
    DEMO_OVER = 4
};

ROUTINE(read_demo_pad) {
    set_ram16(g, WRAM_PLAYER_PAD_LAST, ram16(g, WRAM_PLAYER_PAD_HELD));
    play_demo(g);
}

ROUTINE(demo_pad_nothing) {
    (void)g;
}

static uint32_t in_bank(const Game *g, uint32_t at) {
    return (g->db & 0xFEu) == 0x7Eu ? ((uint32_t)g->db << 16) + at : at;
}

static uint8_t first_input(const Game *g) {
    return (ram8(g, PAD_HIGH) & PAD_HIGH_KEPT) | (ram8(g, WRAM_PLAYER_PAD_HELD) & PAD_LOW_KEPT);
}

static uint8_t second_input(const Game *g) {
    return (uint8_t)((ram8(g, PAD_HIGH) & PAD_START) << 2) | (ram8(g, WRAM_PLAYER_PAD_HELD) & PAD_A);
}

ROUTINE(record_demo_start) {
    set_ram8(g, WRAM_DEMO_STATE, DEMO_PLAY);
    set_ram8(g, WRAM_BOSS_MUSIC_ON, 1u);
    save_demo_progress(g);
    set_ram8(g, in_bank(g, RECORD_FRAME), ram8(g, WRAM_FRAME_COUNTER));
    set_ram8(g, in_bank(g, RECORD_STAGE), ram8(g, WRAM_STAGE));
    set_ram8(g, in_bank(g, RECORD_CHECKPOINT), ram8(g, WRAM_CHECKPOINT));
    set_obj8(g, SPARE_BYTE, ram8(g, PAD_HIGH) & PAD_HIGH_KEPT);
    set_ram8(g, in_bank(g, RECORD_INPUTS), first_input(g));
    set_ram8(g, in_bank(g, RECORD_INPUTS + 1u), second_input(g));
    set_ram16(g, in_bank(g, RECORD_LAST_PAD), ram16(g, WRAM_PLAYER_PAD_HELD));
    set_ram16(g, in_bank(g, RECORD_TIME), 0u);
    set_ram16(g, in_bank(g, RECORD_PLACE), 0u);
    set_ram16(g, in_bank(g, RECORD_END), 0u);
}

ROUTINE(record_demo) {
    uint32_t time = in_bank(g, RECORD_TIME);
    uint32_t entry;
    uint16_t place;
    add_ram8(g, time, 1);
    if (ram8(g, time) != TIME_MASK && ram16(g, WRAM_PLAYER_PAD_HELD) == ram16(g, in_bank(g, RECORD_LAST_PAD))) {
        return;
    }
    place = ram16(g, in_bank(g, RECORD_PLACE));
    entry = in_bank(g, RECORD_INPUTS + 1u + place);
    set_ram8(g, entry + 1u, first_input(g));
    set_obj8(g, SPARE_BYTE, (uint8_t)((ram8(g, PAD_HIGH) & PAD_START) << 2));
    set_ram8(g, entry + 2u, second_input(g));
    set_ram8(g, entry, (ram8(g, time) & TIME_MASK) | ram8(g, entry));
    set_ram16(g, in_bank(g, RECORD_LAST_PAD), ram16(g, WRAM_PLAYER_PAD_HELD));
    place = (uint16_t)(place + 2u);
    set_ram16(g, in_bank(g, RECORD_PLACE), place);
    set_ram16(g, in_bank(g, RECORD_END), place);
    set_ram8(g, time, 0u);
    if (place == INPUT_BYTES) {
        set_ram8(g, WRAM_DEMO_STATE, DEMO_OVER);
    }
}

ROUTINE(play_demo) {
    uint8_t bank = g->db;
    g->db = DEMO_BANK;
    switch (ram8(g, WRAM_DEMO_STATE)) {
    case DEMO_START: demo_start(g); break;
    case DEMO_PLAY: demo_play(g); break;
    case DEMO_OVER: demo_release_pad(g); break;
    default: break;
    }
    g->db = bank;
}

static void set_pad_words(Game *g, uint16_t pad) {
    set_ram16(g, WRAM_PLAYER_PAD_HELD, pad);
    set_ram16(g, WRAM_PLAYER_PAD_LAST, pad);
    set_ram16(g, WRAM_PLAYER_PAD_PRESSED, pad);
}

ROUTINE(demo_start) {
    set_ram8(g, WRAM_BOSS_MUSIC_ON, 0u);
    set_ram8(g, WRAM_DEMO_STATE, DEMO_PLAY);
    load_demo_progress(g);
    set_ram8(g, WRAM_FRAME_COUNTER, ram8(g, WRAM_DEMO_STATE + RECORD_FRAME));
    set_ram8(g, WRAM_STAGE, ram8(g, WRAM_DEMO_STATE + RECORD_STAGE));
    set_ram8(g, WRAM_CHECKPOINT, ram8(g, WRAM_DEMO_STATE + RECORD_CHECKPOINT));
    set_ram8(g, DEMO_TIME, ram8(g, WRAM_DEMO_INPUTS + 1u) & TIME_MASK);
    set_obj8(g, SPARE_BYTE, ram8(g, WRAM_DEMO_INPUTS) & PAD_LOW_KEPT);
    set_ram16(g, DEMO_SEED, ram16(g, WRAM_RANDOM_SEED));
    set_ram16(g, DEMO_PLACE, 0u);
    set_pad_words(g, (uint16_t)(ram8(g, WRAM_DEMO_INPUTS) << 8));
}

static bool next_input(Game *g) {
    uint8_t left = (uint8_t)(ram8(g, DEMO_TIME) - 1u);
    uint16_t place = (uint16_t)(ram16(g, DEMO_PLACE) + 2u);
    if (left != 0u) {
        set_ram8(g, DEMO_TIME, left);
        return true;
    }
    set_ram16(g, DEMO_PLACE, place);
    set_ram8(g, DEMO_TIME, ram8(g, WRAM_DEMO_INPUTS + 1u + place) & TIME_MASK);
    return place != INPUT_BYTES - 2u && place < ram16(g, DEMO_END);
}

ROUTINE(demo_play) {
    uint8_t first;
    uint8_t second;
    if (!next_input(g)) {
        set_ram8(g, WRAM_DEMO_STATE, DEMO_OVER);
        set_ram16(g, WRAM_RANDOM_SEED, ram16(g, DEMO_SEED));
        demo_release_pad(g);
        return;
    }
    first = ram8(g, WRAM_DEMO_INPUTS + ram16(g, DEMO_PLACE));
    second = ram8(g, WRAM_DEMO_INPUTS + 1u + ram16(g, DEMO_PLACE));
    set_obj8(g, SPARE_BYTE, first & PAD_LOW_KEPT);
    set_ram8(g, PAD_HIGH, (first & PAD_HIGH_KEPT) | ((second >> 2) & PAD_START));
    set_ram8(g, WRAM_PLAYER_PAD_HELD, (first & PAD_LOW_KEPT) | (second & PAD_A));
    set_ram16(g, WRAM_PLAYER_PAD_PRESSED, (uint16_t)(~ram16(g, WRAM_PLAYER_PAD_LAST) & ram16(g, WRAM_PLAYER_PAD_HELD)));
}

ROUTINE(demo_release_pad) {
    set_pad_words(g, 0u);
}

static void copy_bytes(Game *g, uint32_t to, uint32_t from, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        set_ram8(g, to + i, ram8(g, from + i));
    }
}

ROUTINE(save_demo_progress) {
    copy_bytes(g, in_bank(g, RECORD_SUB_TANKS), WRAM_SUB_TANKS, SUB_TANKS);
    set_ram8(g, in_bank(g, RECORD_MAX_HEALTH), ram8(g, WRAM_MAX_HEALTH));
    set_ram8(g, in_bank(g, RECORD_ARMOUR), ram8(g, WRAM_ARMOUR));
    set_ram8(g, in_bank(g, RECORD_HEART_TANKS), ram8(g, WRAM_HEART_TANKS));
    copy_bytes(g, in_bank(g, RECORD_HUNTERS), WRAM_HUNTER_STATE, HUNTERS);
    copy_bytes(g, in_bank(g, RECORD_ITEMS), SAVED_ITEMS, SAVED_ITEM_BYTES);
}

ROUTINE(load_demo_progress) {
    copy_bytes(g, WRAM_SUB_TANKS, WRAM_DEMO_STATE + RECORD_SUB_TANKS, SUB_TANKS);
    set_ram8(g, WRAM_MAX_HEALTH, ram8(g, WRAM_DEMO_STATE + RECORD_MAX_HEALTH));
    set_ram8(g, WRAM_ARMOUR, ram8(g, WRAM_DEMO_STATE + RECORD_ARMOUR));
    set_ram8(g, WRAM_HEART_TANKS, ram8(g, WRAM_DEMO_STATE + RECORD_HEART_TANKS));
    copy_bytes(g, WRAM_HUNTER_STATE, WRAM_DEMO_STATE + RECORD_HUNTERS, HUNTERS);
    copy_bytes(g, SAVED_ITEMS, WRAM_DEMO_STATE + RECORD_ITEMS, SAVED_ITEM_BYTES);
    set_ram8(g, DEMO_CLEARED_1, 0u);
    set_ram8(g, DEMO_CLEARED_2, 0u);
}
