#ifndef MMX2_PLAY_H
#define MMX2_PLAY_H

#include <stdbool.h>
#include <stdint.h>

#undef cx4_run
#define cx4_run chip_run
#include "board.h"
#include "console.h"
#undef cx4_run
#include "machine.h"
#include "play_api.h"
#include "sound.h"

#define TASK_SLOTS 7u
#define FRAME_FLAG 0x09CEu
#define SOUND_CYCLES_A_READ 16
#define SOUND_CYCLES_A_FRAME 17088
#define MESSAGE_BYTES 2048u

typedef enum { EVENT_NONE, EVENT_NMI, EVENT_IRQ, EVENT_VBLANK, EVENT_STUCK } Event;

typedef struct {
    uint16_t h;
    uint16_t v;
    uint32_t frames;
    bool vblank;
} ChipTime;

typedef struct {
    Apu *apu;
    Sound driver;
    uint32_t ticks;
    bool wants_c;
    bool is_c;
} SoundHost;

typedef struct {
    Console *console;
    bool is_held;
    uint32_t polls;
} RomSide;

typedef struct {
    Console *console;
    Game game;
    Machine machine;
    SoundHost sound;
    void *main;
    void *loop;
    void *scheduler;
    void *tasks[TASK_SLOTS];
    uint32_t polls;
    bool is_held;
    bool late;
    bool failed;
    char *message;
} CSide;

struct Play {
    CSide c;
    RomSide rom;
    bool verify;
    uint32_t frame;
    char message[MESSAGE_BYTES];
};

ChipTime chip_time(const Snes *snes);
void set_chip_time(Snes *snes, const ChipTime *time);
void start_in_vblank(Snes *snes);
void run_sound_to(Snes *snes, uint32_t cycles);
uint8_t poll_blanking(uint32_t *polls);
void say(char *message, const char *format, ...);

void sound_host_open(SoundHost *host, Apu *apu, bool wants_c);
void sound_host_run(SoundHost *host, uint32_t cycles);

bool c_side_open(CSide *side, const uint8_t *rom, uint32_t rom_size, bool wants_c_sound, char *message);
Event c_side_next(CSide *side);
void c_side_close(CSide *side);
void c_side_start_task(CSide *side, uint8_t slot, uint16_t address);
void c_side_resume_task(CSide *side, uint8_t slot);
void c_side_pause_task(CSide *side);
void c_side_wait_frame(CSide *side);

bool rom_side_open(RomSide *side, const uint8_t *rom, uint32_t rom_size, char *message);
Event rom_side_next(RomSide *side, char *message);

#endif
