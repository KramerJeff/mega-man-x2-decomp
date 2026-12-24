#include "play.h"

#define SCHEDULER_WAITS 0x8100u
#define CRASH_LOOP 0x80F2u
#define BLANKING 0x4212u
#define SOUND_PORTS 0x2140u
#define MOST_OPCODES 60000000u

static uint8_t read_console(void *mem, uint32_t address) {
    RomSide *side = mem;
    Snes *snes = side->console->snes;
    if (side->is_held && (address & 0x40FFFCu) == SOUND_PORTS) {
        apu_runCycles(snes->apu, SOUND_CYCLES_A_READ);
        return snes->apu->outPorts[address & 3u];
    }
    if (side->is_held && (address & 0x40FFFFu) == BLANKING) {
        return poll_blanking(&side->polls);
    }
    return snes_cpuRead(snes, address);
}

static void write_console(void *mem, uint32_t address, uint8_t value) {
    RomSide *side = mem;
    if (side->is_held) {
        side->console->snes->apuCatchupCycles = 0.0;
    }
    snes_cpuWrite(side->console->snes, address, value);
}

static void idle_console(void *mem, bool waiting) {
    snes_cpuIdle(((RomSide *)mem)->console->snes, waiting);
}

static bool run_until_idle(RomSide *side, char *message) {
    Snes *snes = side->console->snes;
    Cpu *cpu = snes->cpu;
    ChipTime time = chip_time(snes);
    side->is_held = true;
    snes->apuCatchupCycles = 0.0;
    for (uint32_t i = 0u; i < MOST_OPCODES; i++) {
        cpu_runOpcode(cpu);
        cpu->intWanted = false;
        set_chip_time(snes, &time);
        if ((cpu->k & 0x7Fu) != 0u) {
            continue;
        }
        if (cpu->pc == CRASH_LOOP) {
            say(message, "the ROM reached crash_loop;");
            return false;
        }
        if (cpu->pc == SCHEDULER_WAITS && snes->ram[FRAME_FLAG] == 0u) {
            side->is_held = false;
            return true;
        }
    }
    say(message, "the ROM hangs at $%02X:%04X;", cpu->k, cpu->pc);
    return false;
}

bool rom_side_open(RomSide *side, const uint8_t *rom, uint32_t rom_size, char *message) {
    side->console = console_new(rom, rom_size);
    Cpu *cpu = side->console->snes->cpu;
    cpu->mem = side;
    cpu->read = read_console;
    cpu->write = write_console;
    cpu->idle = idle_console;
    start_in_vblank(side->console->snes);
    return run_until_idle(side, message);
}

Event rom_side_next(RomSide *side, char *message) {
    Snes *snes = side->console->snes;
    Cpu *cpu = snes->cpu;
    while (!cpu->intWanted) {
        bool was_blank = snes->inVblank;
        cpu_runOpcode(cpu);
        if (!was_blank && snes->inVblank && !cpu->nmiWanted && !cpu->intWanted) {
            return EVENT_VBLANK;
        }
    }
    bool is_nmi = cpu->nmiWanted;
    snes->autoJoyTimer = 0u;
    if (!run_until_idle(side, message)) {
        return EVENT_STUCK;
    }
    return is_nmi ? EVENT_NMI : EVENT_IRQ;
}
