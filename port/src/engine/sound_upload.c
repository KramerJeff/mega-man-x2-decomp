#include "hardware.h"

#define SOUND_QUEUE_BYTES 0x20u
#define QUEUE_PLACE 0x1Eu
#define SOUND_BANK 0x09u
#define DRIVER_READY 0xBBAAu
#define UPLOAD_START 0xCCu
#define LOAD_SAMPLES 0xF9u
#define LOAD_SONG 0xFAu
#define RESTART_SONG 0xFBu
#define FADE_IN_SONG 0xF5u
#define FADE_OUT_SONG 0xF6u
#define STOP_ALL 0xF0u
#define RAISE_MUSIC 0xFEu
#define LOWER_MUSIC 0xFFu
#define FIRST_SONG 0x10u
#define NO_MORE_SAMPLES 0xFFu
#define UPLOAD_COMMAND 0x02u
#define FADE_TIME 0x04u
#define WIDEST_PAN 0x7F

typedef struct {
    uint8_t bank;
    uint16_t at;
} SoundData;

static uint8_t next_byte(Game *g, SoundData *data) {
    uint8_t value = rom8(g, ((uint32_t)data->bank << 16) | 0x8000u | data->at);
    data->at++;
    if (data->at >= 0x8000u) {
        data->at = 0u;
        data->bank++;
    }
    return value;
}

static uint16_t next_word(Game *g, SoundData *data) {
    uint8_t low = next_byte(g, data);
    return (uint16_t)(low | (next_byte(g, data) << 8));
}

static void wait_for_port(Game *g, uint32_t port, uint8_t value) {
    while (reg_read8(g, port) != value) {
        wait_a_little(g);
    }
}

static uint8_t send_block(Game *g, SoundData *data, uint16_t size) {
    uint8_t count = 0u;
    reg_write16(g, APUIO0, (uint16_t)(next_byte(g, data) << 8));
    for (uint16_t left = (uint16_t)(size - 1u); left != 0u; left--) {
        uint8_t value = next_byte(g, data);
        wait_for_port(g, APUIO0, count);
        count++;
        reg_write16(g, APUIO0, (uint16_t)((value << 8) | count));
    }
    wait_for_port(g, APUIO0, count);
    count = (uint8_t)(count + 4u);
    return count != 0u ? count : 4u;
}

static void send_blocks(Game *g, SoundData *data) {
    uint8_t signal = UPLOAD_START;
    uint16_t size;
    do {
        uint16_t target;
        size = next_word(g, data);
        target = next_word(g, data);
        reg_write8(g, APUIO3, high_byte(target));
        reg_write8(g, APUIO2, (uint8_t)target);
        reg_write8(g, APUIO1, size != 0u ? 1u : 0u);
        reg_write8(g, APUIO0, signal);
        wait_for_port(g, APUIO0, signal);
        if (size != 0u) {
            signal = send_block(g, data, size);
        }
    } while (size != 0u);
}

static void ask_for_upload(Game *g, uint8_t command) {
    for (uint32_t i = 0u; i < SOUND_QUEUE_BYTES; i++) {
        set_ram8(g, WRAM_SOUND_QUEUE + i, 0u);
    }
    set_ram8(g, WRAM_SOUND_QUEUE_END, 0u);
    set_ram8(g, WRAM_SOUND_QUEUE_START, 0u);
    wait_for_port(g, APUIO2, ram8(g, WRAM_SOUND_COUNTER));
    reg_write8(g, APUIO0, command);
}

ROUTINE(sound_upload) {
    uint8_t command = (uint8_t)g->y;
    uint32_t entry = (g->a & 0xFFu) * 3u;
    SoundData data = {
        .bank = (uint8_t)(rom8(g, SOUND_UPLOAD_TABLE + entry + 2u) + SOUND_BANK),
        .at = rom16(g, SOUND_UPLOAD_TABLE + entry) & 0x7FFFu,
    };
    set_ram8(g, UPLOAD_COMMAND, command);
    if (entry != 0u) {
        ask_for_upload(g, command);
    }
    while (reg_read16(g, APUIO0) != DRIVER_READY) {
        reg_write8(g, APUIO0, command);
        wait_a_little(g);
    }
    send_blocks(g, &data);
    set_ram8(g, WRAM_SOUND_COUNTER, 1u);
    g->x = 0u;
}

ROUTINE(sound_play_song_long) {
    uint16_t page = g->dp;
    g->dp = 0u;
    sound_play_song(g);
    g->dp = page;
}

static uint8_t load_song_samples(Game *g, uint8_t song) {
    uint8_t record = rom8(g, SONG_RECORDS - FIRST_SONG + song);
    uint8_t number = rom8(g, SONG_RECORDS + record);
    if (number != 0u) {
        g->y = record;
        sound_load_samples(g);
    }
    return number;
}

ROUTINE(sound_play_song) {
    uint8_t other = (uint8_t)g->x;
    uint8_t number = load_song_samples(g, (uint8_t)g->a);
    if (number == 0u) {
        number = other;
        if (number == ram8(g, WRAM_SONG)) {
            set_a8(g, RESTART_SONG);
            sound_queue(g);
            return;
        }
    }
    set_ram8(g, WRAM_SONG, number);
    set_a8(g, number);
    g->y = LOAD_SONG;
    sound_upload(g);
}

ROUTINE(sound_load_samples) {
    uint8_t at = (uint8_t)g->y;
    uint8_t number;
    while ((number = rom8(g, SOUND_LOAD_SAMPLES_DATA + at)) != NO_MORE_SAMPLES) {
        set_a8(g, number);
        g->y = LOAD_SAMPLES;
        sound_upload(g);
        at++;
    }
}

ROUTINE(sound_upload_long) {
    uint16_t page = g->dp;
    g->dp = 0u;
    g->y = LOAD_SAMPLES;
    sound_upload(g);
    g->dp = page;
}

ROUTINE(sound_load_samples_fade_in_long) {
    uint16_t page = g->dp;
    g->dp = 0u;
    set_obj8(g, FADE_TIME, (uint8_t)g->y);
    sound_load_samples_fade_in(g);
    g->dp = page;
}

ROUTINE(sound_load_samples_fade_in) {
    uint8_t other = (uint8_t)g->x;
    uint8_t number = load_song_samples(g, (uint8_t)g->a);
    set_ram8(g, WRAM_SONG, number != 0u ? number : other);
    g->y = obj8(g, FADE_TIME);
    set_a8(g, FADE_IN_SONG);
    sound_queue_with(g);
}

static void queue_music_command(Game *g, uint8_t command) {
    set_a8(g, command);
    g->y &= 0xFFu;
    sound_queue_with(g);
}

ROUTINE(sound_lower_music) {
    queue_music_command(g, LOWER_MUSIC);
}

ROUTINE(sound_raise_music) {
    queue_music_command(g, RAISE_MUSIC);
}

ROUTINE(sound_fade_out) {
    queue_music_command(g, FADE_OUT_SONG);
}

ROUTINE(sound_stop_all) {
    queue_music_command(g, STOP_ALL);
}

static uint8_t add_to_queue(Game *g, uint8_t command, uint8_t value) {
    uint8_t at = ram8(g, WRAM_SOUND_QUEUE_END);
    set_ram8(g, WRAM_SOUND_QUEUE + at, command);
    set_ram8(g, WRAM_SOUND_QUEUE + 1u + at, value);
    at = (uint8_t)(at + 2u);
    set_ram8(g, WRAM_SOUND_QUEUE_END, at & QUEUE_PLACE);
    return at;
}

ROUTINE(sound_queue_long) {
    add_to_queue(g, (uint8_t)g->a, (uint8_t)g->y);
}

ROUTINE(sound_queue) {
    g->y = 0u;
    sound_queue_with(g);
}

ROUTINE(sound_queue_with) {
    g->x = add_to_queue(g, (uint8_t)g->a, (uint8_t)g->y);
    set_a8(g, g->x & QUEUE_PLACE);
}

static int pan_from_player(const Game *g) {
    int pan = (int16_t)(uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) >> 1;
    return pan > WIDEST_PAN ? WIDEST_PAN : pan < -WIDEST_PAN ? -WIDEST_PAN : pan;
}

ROUTINE(sound_queue_at_object_long) {
    add_to_queue(g, (uint8_t)g->a, (uint8_t)pan_from_player(g));
    g->n = (g->x > 0xFFu ? g->x & 0x8000u : g->x & 0x80u) != 0u;
    set_a8(g, ram8(g, WRAM_SOUND_QUEUE_END));
}

ROUTINE(sound_queue_centred_long) {
    add_to_queue(g, (uint8_t)g->a, 0u);
    set_a8(g, ram8(g, WRAM_SOUND_QUEUE_END));
}
