#include "console.h"

#include <stdlib.h>
#include <string.h>

#include "draw_lines.h"

#define LOROM 1
#define ROM_BYTES 0x180000u
#define FULL_BYTES 0x200000u
#define TAIL_START 0x100000u

Console *console_new(const uint8_t *rom, uint32_t rom_size) {
    Console *console = calloc(1u, sizeof(*console));
    uint8_t *image = malloc(FULL_BYTES);
    if (!console || !image || rom_size != ROM_BYTES) {
        free(console);
        free(image);
        return NULL;
    }
    memcpy(image, rom, ROM_BYTES);
    memcpy(&image[ROM_BYTES], &rom[TAIL_START], FULL_BYTES - ROM_BYTES);
    console->snes = snes_init();
    cart_load(console->snes->cart, LOROM, image, (int)FULL_BYTES, 0);
    snes_reset(console->snes, true);
    free(image);
    return console;
}

void console_free(Console *console) {
    snes_free(console->snes);
    facts_free(console->facts);
    free(console);
}

static void step_logged(Console *console) {
    facts_op(console->facts, console->snes->cpu);
    cpu_runOpcode(console->snes->cpu);
    facts_op_done(console->facts, console->snes->cpu);
}

static void run_logged(Console *console) {
    Snes *snes = console->snes;
    while (snes->inVblank) {
        step_logged(console);
    }
    uint32_t frame = snes->frames;
    while (!snes->inVblank && frame == snes->frames) {
        step_logged(console);
    }
}

void console_frame(Console *console, uint32_t buttons, bool draw) {
    draw_lines = draw;
    console->snes->input1->currentState = (uint16_t)buttons;
    if (console->facts) {
        run_logged(console);
    } else {
        snes_runFrame(console->snes);
    }
}

uint8_t *console_ram(Console *console) {
    return console->snes->ram;
}

uint16_t *console_vram(Console *console) {
    return console->snes->ppu->vram;
}

uint16_t *console_cgram(Console *console) {
    return console->snes->ppu->cgram;
}

uint16_t *console_oam(Console *console) {
    return console->snes->ppu->oam;
}

void console_picture(Console *console, uint8_t *pixels) {
    snes_setPixels(console->snes, pixels);
}

uint32_t console_save(Console *console, uint8_t *data) {
    return (uint32_t)snes_saveState(console->snes, data);
}

bool console_load(Console *console, uint8_t *data, uint32_t size) {
    return snes_loadState(console->snes, data, (int)size);
}

static uint8_t read_logged(void *mem, uint32_t address) {
    Console *console = mem;
    uint8_t value = snes_cpuRead(console->snes, address);
    facts_read(console->facts, address, value);
    return value;
}

static void write_logged(void *mem, uint32_t address, uint8_t value) {
    Console *console = mem;
    facts_store(console->facts, console->snes, address, value);
    snes_cpuWrite(console->snes, address, value);
}

static void idle_logged(void *mem, bool waiting) {
    snes_cpuIdle(((Console *)mem)->snes, waiting);
}

bool console_log(Console *console) {
    Cpu *cpu = console->snes->cpu;
    Board *board = (Board *)console->snes->cart;
    console->facts = facts_new(board->cart.rom, console->snes->ram);
    if (!console->facts) {
        return false;
    }
    board->cx4_seen = facts_cx4(console->facts);
    board->chip.seen = board->cx4_seen;
    cpu->mem = console;
    cpu->read = read_logged;
    cpu->write = write_logged;
    cpu->idle = idle_logged;
    return true;
}

bool console_write_facts(Console *console, const char *path) {
    return facts_write(console->facts, path);
}
