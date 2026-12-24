#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "board.h"
#include "console.h"
#include "draw_lines.h"
#include "origin.h"
#include "registry.h"

#define ROM_BYTES 0x180000u
#define RAM_BYTES 0x20000u
#define NOT_LISTED 0xFFFFu
#define OP_LIMIT 600000u
#define TRY_OP_LIMIT 60000u
#define RAM_CODE 0x2000u
#define RAM_CODE_END 0x2800u
#define NOBODY 0xFFFFFFFFu
#define BORROW_ROUNDS 4u
#define MAX_READS 512u
#define TRIES_AT_ONCE 6u
#define STACK_ABOVE 0x20u
#define SCRATCH_BYTES 0x20u
#define STACK_BYTES 0x80u
#define FIRST_CHECKS 12u
#define MESSAGE_BYTES 900u
#define MAX_WAITS 24u
#define TRY_WAITS 6u
#define WAIT_OP_LIMIT 12000000u
#define TRY_WAIT_OP_LIMIT 1000000u
#define JUMP_SITE 2u
#define KNOWN_CODE 1u
#define MAX_BLOCKS 4u
#define RTI 0x40u
#define JUMP_INDEXED 0x7Cu
#define CALL_INDEXED 0xFCu
#define READS_ROM 4u
#define CHIP_START 0x6000u
#define LOW_RAM_END 0x2000u
#define CHIP_ROUNDS 64u
#define CHIP_CLOCKS 4096u
#define LOW_BANK 0x06u
#define RTS 0x60u
#define RTL 0x6Bu
#define PLACES_SHOWN 8u

typedef struct {
    uint8_t ram[RAM_BYTES];
    uint16_t vram[0x8000];
    uint16_t cgram[0x100];
    uint16_t oam[0x100];
    uint8_t high_oam[0x20];
    uint8_t chip[CX4_RAM_BYTES];
    uint32_t chip_registers[16];
    uint8_t chip_ports[sizeof(((Cx4 *)0)->ports)];
    DmaChannel channels[8];
    uint8_t ports[6];
    uint16_t vram_pointer;
    uint8_t colour_pointer;
    uint16_t a, x, y, dp;
    uint8_t db;
    bool c, z, n, v;
} Outcome;

typedef struct {
    uint32_t hits;
    uint32_t same;
    uint32_t different;
    uint32_t endless;
    uint32_t outside;
    uint32_t tried;
    uint32_t next;
    char message[MESSAGE_BYTES];
} Tally;

typedef struct {
    uint32_t number;
    uint8_t argument;
    Outcome before;
    uint8_t *after;
} Wait;

typedef struct {
    uint32_t source;
    uint32_t run;
    uint32_t size;
} RamBlock;

typedef struct {
    Console *console;
    uint16_t *listed;
    RamBlock blocks[MAX_BLOCKS];
    uint32_t block_count;
    uint64_t *jumps;
    uint32_t *table_ends;
    size_t jump_count;
    uint16_t *switches;
    uint8_t *covered;
    Tally *tallies;
    uint8_t *state;
    uint8_t *base;
    uint32_t state_bytes;
    Outcome *want;
    Outcome *got;
    uint32_t limit;
    uint32_t frame;
    uint32_t tries;
    uint32_t random;
    uint32_t current;
    uint32_t *unseen;
    uint32_t unseen_count;
    uint8_t *code;
    uint32_t reads[MAX_READS];
    uint32_t read_count;
    Wait *waits;
    uint32_t wait_count;
    uint32_t waits_done;
    uint32_t entry_sp;
    bool cut_short;
    bool ended;
    const char *trouble;
    jmp_buf stop;
    bool trying;
    bool lost;
    bool can_wait;
    bool came_back;
    volatile bool in_c;
    volatile uint32_t runs;
    bool nmi;
    bool left;
} Shadow;

static Shadow *watching;

static uint8_t read_watched(void *mem, uint32_t address) {
    uint32_t place = place_of(address);
    if (place != 0xFFFFFFFFu && place >= ROM_BYTES && watching->read_count < MAX_READS) {
        watching->reads[watching->read_count++] = place - ROM_BYTES;
    }
    return snes_cpuRead(mem, address);
}


static uint32_t code_place(const Shadow *shadow, uint32_t at) {
    for (uint32_t i = 0u; i < shadow->block_count; i++) {
        const RamBlock *block = &shadow->blocks[i];
        if (at >= block->run && at < block->run + block->size) {
            return place_of(block->source) + at - block->run;
        }
    }
    return place_of(at);
}

static uint32_t runs_at(const Shadow *shadow, uint32_t address) {
    for (uint32_t i = 0u; i < shadow->block_count; i++) {
        const RamBlock *block = &shadow->blocks[i];
        if (address >= block->source && address < block->source + block->size) {
            return block->run + address - block->source;
        }
    }
    return address;
}

static bool is_known_code(const Shadow *shadow, uint32_t at, uint32_t place) {
    if (place < ROM_BYTES) {
        return (shadow->code[place] & KNOWN_CODE) != 0u;
    }
    uint32_t low = at & 0xFFFFu;
    return low >= RAM_CODE && low < RAM_CODE_END;
}

static void keep(const Shadow *shadow, Outcome *out) {
    const Snes *snes = shadow->console->snes;
    memcpy(out->ram, snes->ram, sizeof(out->ram));
    memcpy(out->vram, snes->ppu->vram, sizeof(out->vram));
    memcpy(out->cgram, snes->ppu->cgram, sizeof(out->cgram));
    memcpy(out->oam, snes->ppu->oam, sizeof(out->oam));
    memcpy(out->high_oam, snes->ppu->highOam, sizeof(out->high_oam));
    memcpy(out->chip, ((const Board *)snes->cart)->chip.ram, sizeof(out->chip));
    memcpy(out->chip_registers, ((const Board *)snes->cart)->chip.general, sizeof(out->chip_registers));
    memcpy(out->chip_ports, ((const Board *)snes->cart)->chip.ports, sizeof(out->chip_ports));
    memcpy(out->channels, snes->dma->channel, sizeof(out->channels));
    memcpy(out->ports, snes->apu->inPorts, sizeof(out->ports));
    out->vram_pointer = snes->ppu->vramPointer;
    out->colour_pointer = snes->ppu->cgramPointer;
}

static void keep_registers(const Cpu *cpu, Outcome *out) {
    out->a = cpu->a;
    out->x = cpu->x;
    out->y = cpu->y;
    out->dp = cpu->dp;
    out->db = cpu->db;
    out->c = cpu->c;
    out->z = cpu->z;
    out->n = cpu->n;
    out->v = cpu->v;
}

static void say(Tally *tally, const char *format, ...) {
    size_t used = strlen(tally->message);
    va_list values;
    va_start(values, format);
    vsnprintf(&tally->message[used], MESSAGE_BYTES - used, format, values);
    va_end(values);
}

static void finish_chip(Snes *snes) {
    Cx4 *chip = &((Board *)snes->cart)->chip;
    for (uint32_t i = 0u; i < CHIP_ROUNDS && (chip->running || chip->dma_clocks != 0u || chip->clocks < 0); i++) {
        cx4_run(chip, CHIP_CLOCKS);
    }
    chip->clocks = chip->running ? chip->clocks : 0;
}

static void quiet(Snes *snes) {
    finish_chip(snes);
    for (uint32_t i = 0u; i < 8u; i++) {
        snes->dma->channel[i].hdmaActive = false;
    }
    snes->nmiEnabled = false;
    snes->hIrqEnabled = false;
    snes->vIrqEnabled = false;
    snes->cpu->nmiWanted = false;
    snes->cpu->irqWanted = false;
    snes->cpu->intWanted = false;
}

static void settle(Snes *snes) {
    for (int i = 0; i < 4; i++) {
        snes_cpuIdle(snes, false);
    }
    finish_chip(snes);
}

static void note_nmi(Shadow *shadow) {
    Snes *snes = shadow->console->snes;
    if (snes->nmiEnabled) {
        shadow->nmi = true;
        snes->nmiEnabled = false;
    }
}

static int compare_jumps(const void *left, const void *right) {
    uint64_t a = *(const uint64_t *)left;
    uint64_t b = *(const uint64_t *)right;
    return (a > b) - (a < b);
}

static bool is_possible_jump(const Shadow *shadow, uint32_t from, uint32_t to) {
    uint64_t jump = ((uint64_t)from << 32) | to;
    return bsearch(&jump, shadow->jumps, shadow->jump_count, sizeof(*shadow->jumps), compare_jumps) != NULL;
}

static bool uses_index(uint8_t op, bool *y) {
    uint8_t low = op & 0x1Fu;
    *y = low == 0x19u || op == 0xBEu;
    return low == 0x19u || low == 0x1Du || low == 0x1Eu || op == 0xBCu;
}

static bool writes_memory(uint8_t op) {
    uint8_t row = op & 0xE0u;
    uint8_t low = op & 0x1Fu;
    return row == 0x80u || (low == 0x1Eu && row != 0xA0u);
}

static bool is_past_table(const Shadow *shadow, uint32_t place, uint32_t base, uint32_t address) {
    uint32_t end = shadow->table_ends[place];
    return address < base || address >= ROM_BYTES || (end != 0u && address >= end);
}

static bool follows_wild_index(const Shadow *shadow, const Cpu *cpu, uint32_t place) {
    const uint8_t *rom = ((const Board *)shadow->console->snes->cart)->cart.rom;
    uint8_t op = rom[place];
    uint32_t base = rom[place + 1u] | ((uint32_t)rom[place + 2u] << 8);
    bool y = false;
    if ((op & 0x1Fu) == 0x1Fu) {
        uint32_t table = place_of(base | ((uint32_t)rom[place + 3u] << 16));
        return table < ROM_BYTES && is_past_table(shadow, place, table, table + cpu->x);
    }
    if (op == JUMP_INDEXED || op == CALL_INDEXED) {
        uint32_t table = place_of(base | ((uint32_t)cpu->k << 16));
        return base >= 0x8000u && (cpu->x % 2u != 0u || is_past_table(shadow, place, table, table + cpu->x));
    }
    if (!uses_index(op, &y) || (cpu->db & 0x7Fu) >= 0x40u) {
        return false;
    }
    uint32_t address = base + (y ? cpu->y : cpu->x);
    if (base >= 0x8000u) {
        uint32_t table = place_of(base | ((uint32_t)cpu->db << 16));
        return is_past_table(shadow, place, table, table + address - base);
    }
    if (base >= LOW_RAM_END || address < LOW_RAM_END) {
        return base < SCRATCH_BYTES && address < SCRATCH_BYTES && address > base;
    }
    return address < 0x8000u || address > 0xFFFFu || writes_memory(op) || (shadow->code[place] & READS_ROM) == 0u;
}

static bool follows_wild_direct(const Shadow *shadow, const Cpu *cpu, uint32_t place) {
    const Snes *snes = shadow->console->snes;
    const uint8_t *rom = ((const Board *)snes->cart)->cart.rom;
    uint8_t op = rom[place];
    uint8_t low = op & 0x1Fu;
    if ((low != 0x11u && low != 0x12u) || (cpu->db & 0x7Fu) >= 0x40u) {
        return false;
    }
    uint16_t at = (uint16_t)(cpu->dp + rom[place + 1u]);
    uint32_t address = snes->ram[at] | ((uint32_t)snes->ram[(uint16_t)(at + 1u)] << 8);
    address += low == 0x11u ? cpu->y : 0u;
    return (address >= LOW_RAM_END && address < CHIP_START) || (address >= 0x8000u && writes_memory(op));
}

static bool follows_wild_pointer(const Shadow *shadow, const Cpu *cpu, uint32_t place) {
    return follows_wild_index(shadow, cpu, place) || follows_wild_direct(shadow, cpu, place);
}

static const RoutineEntry *task_switch_at(const Shadow *shadow, uint32_t place) {
    uint32_t number = place < ROM_BYTES ? shadow->switches[place] : NOT_LISTED;
    return number == NOT_LISTED ? NULL : &registry[number];
}

static bool let_others_run(Shadow *shadow, const RoutineEntry *entry) {
    Snes *snes = shadow->console->snes;
    Cpu *cpu = snes->cpu;
    uint16_t sp = (uint16_t)(cpu->sp + (entry->far_call ? 3u : 2u));
    uint16_t back = (uint16_t)((snes->ram[(uint16_t)(cpu->sp + 1u)] | (snes->ram[(uint16_t)(cpu->sp + 2u)] << 8)) + 1u);
    Wait *wait = &shadow->waits[shadow->wait_count];
    wait->number = (uint32_t)(entry - registry);
    wait->argument = (uint8_t)cpu->a;
    keep(shadow, &wait->before);
    wait->before.dp = cpu->dp;
    wait->before.db = cpu->db;
    uint32_t limit = shadow->trying ? TRY_WAIT_OP_LIMIT : WAIT_OP_LIMIT;
    for (uint32_t count = 0u; count < limit; count++) {
        cpu_runOpcode(cpu);
        if (cpu->sp == sp && cpu->pc == back) {
            shadow->wait_count++;
            console_save(shadow->console, wait->after);
            return true;
        }
    }
    return false;
}

static bool run_until_return(Shadow *shadow, uint16_t sp, bool cover) {
    Snes *snes = shadow->console->snes;
    Cpu *cpu = snes->cpu;
    uint32_t limit = shadow->trying ? TRY_OP_LIMIT : OP_LIMIT;
    for (uint32_t count = 0u; count < limit; count++) {
        uint32_t at = ((uint32_t)cpu->k << 16) | cpu->pc;
        uint32_t place = code_place(shadow, at);
        if (shadow->trying && !is_known_code(shadow, at, place)) {
            shadow->left = true;
            return false;
        }
        const RoutineEntry *change = cover ? task_switch_at(shadow, place) : NULL;
        if (change != NULL) {
            settle(snes);
            if (change->task == TASK_ENDS) {
                shadow->ended = true;
                return true;
            }
            if (shadow->wait_count == (shadow->trying ? TRY_WAITS : MAX_WAITS)) {
                shadow->cut_short = true;
                return true;
            }
            snes->nmiEnabled = shadow->nmi;
            if (!let_others_run(shadow, change)) {
                return false;
            }
            shadow->nmi = snes->nmiEnabled;
            quiet(snes);
            count = 0u;
            if (cpu->sp > sp) {
                return true;
            }
            continue;
        }
        uint8_t op = place < ROM_BYTES ? ((Board *)snes->cart)->cart.rom[place] : snes->ram[at & 0x1FFFFu];
        if (cover && place < ROM_BYTES) {
            shadow->covered[place] = 1u;
        }
        if (shadow->trying && place < ROM_BYTES - 3u && follows_wild_pointer(shadow, cpu, place)) {
            shadow->left = true;
            return false;
        }
        cpu_runOpcode(cpu);
        if (shadow->trying && place < ROM_BYTES && (shadow->code[place] & JUMP_SITE) != 0u && !is_possible_jump(shadow, at, ((uint32_t)cpu->k << 16) | cpu->pc)) {
            shadow->left = true;
            return false;
        }
        note_nmi(shadow);
        cpu->nmiWanted = false;
        cpu->intWanted = false;
        if ((op == RTS || op == RTL || op == RTI) && cpu->sp > sp) {
            return true;
        }
    }
    return false;
}

static uint32_t compare_ram(const Outcome *want, const Outcome *got, uint16_t sp, bool tell, Tally *tally) {
    uint32_t found = 0u;
    for (uint32_t at = SCRATCH_BYTES; at < RAM_BYTES; at++) {
        if (want->ram[at] == got->ram[at] || (at <= sp && at + STACK_BYTES > sp)) {
            continue;
        }
        if (tell && found < PLACES_SHOWN) {
            say(tally, " %06X is %02X not %02X;", 0x7E0000u + at, got->ram[at], want->ram[at]);
        }
        found++;
    }
    return found;
}

static uint32_t compare_words(const uint16_t *want, const uint16_t *got, uint32_t count, const char *name, bool tell, Tally *tally) {
    uint32_t found = 0u;
    for (uint32_t i = 0u; i < count; i++) {
        if (want[i] != got[i]) {
            if (tell && found < 3u) {
                say(tally, " %s %04X is %04X not %04X;", name, i, got[i], want[i]);
            }
            found++;
        }
    }
    return found;
}

static uint32_t compare_register(bool wanted, uint32_t want, uint32_t got, const char *name, bool tell, Tally *tally) {
    if (!wanted || want == got) {
        return 0u;
    }
    if (tell) {
        say(tally, " %s is %04X not %04X;", name, got, want);
    }
    return 1u;
}

static uint32_t compare(const Shadow *shadow, const Outcome *want, uint8_t outputs, uint16_t sp, bool tell, Tally *tally) {
    const Outcome *got = shadow->got;
    uint32_t found = compare_ram(want, shadow->got, sp, tell, tally);
    found += compare_words(want->vram, got->vram, 0x8000u, "video", tell, tally);
    found += compare_words(want->cgram, got->cgram, 0x100u, "colour", tell, tally);
    found += compare_words(want->oam, got->oam, 0x100u, "sprite", tell, tally);
    found += compare_register(true, want->colour_pointer, got->colour_pointer, "colour address", tell, tally);
    found += compare_register(true, want->vram_pointer, got->vram_pointer, "video address", tell, tally);
    found += compare_register(true, want->dp, got->dp, "direct page", tell, tally);
    found += compare_register(true, want->db, got->db, "data bank", tell, tally);
    for (uint32_t i = 0u; i < CX4_RAM_BYTES; i++) {
        found += compare_register(true, want->chip[i], got->chip[i], "Cx4 memory", tell && found < 3u, tally);
    }
    for (uint32_t i = 0u; i < 16u; i++) {
        found += compare_register(true, want->chip_registers[i], got->chip_registers[i], "Cx4 register", tell && found < 3u, tally);
    }
    for (uint32_t i = 0u; i < sizeof(want->chip_ports); i++) {
        found += compare_register(true, want->chip_ports[i], got->chip_ports[i], "Cx4 port", tell && found < 3u, tally);
    }
    for (uint32_t i = 0u; i < 4u; i++) {
        found += compare_register(true, want->ports[i], got->ports[i], "sound port", tell, tally);
    }
    for (uint32_t i = 0u; i < 8u; i++) {
        const DmaChannel *a = &want->channels[i];
        const DmaChannel *b = &got->channels[i];
        bool same = a->bAdr == b->bAdr && a->aAdr == b->aAdr && a->aBank == b->aBank && a->size == b->size && a->mode == b->mode && a->hdmaActive == b->hdmaActive;
        found += compare_register(true, 0u, same ? 0u : i + 1u, "DMA channel", tell, tally);
    }
    found += compare_register((outputs & OUT_A) != 0u, want->a, got->a, "A", tell, tally);
    found += compare_register((outputs & OUT_A8) != 0u, want->a & 0xFFu, got->a & 0xFFu, "A", tell, tally);
    found += compare_register((outputs & OUT_X) != 0u, want->x, got->x, "X", tell, tally);
    found += compare_register((outputs & OUT_Y) != 0u, want->y, got->y, "Y", tell, tally);
    found += compare_register((outputs & OUT_CARRY) != 0u, want->c, got->c, "carry", tell, tally);
    found += compare_register((outputs & OUT_ZERO) != 0u, want->z, got->z, "zero", tell, tally);
    found += compare_register((outputs & OUT_NEGATIVE) != 0u, want->n, got->n, "negative", tell, tally);
    return found + compare_register((outputs & OUT_OVERFLOW) != 0u, want->v, got->v, "overflow", tell, tally);
}

static bool is_chip(uint32_t address) {
    return (address & 0x400000u) == 0u && (address & 0xE000u) == 0x6000u;
}

static uint8_t machine_read(Game *g, uint32_t address) {
    if (is_chip(address)) {
        finish_chip(((Shadow *)g->host)->console->snes);
    }
    return snes_cpuRead(((Shadow *)g->host)->console->snes, address);
}

static void machine_write(Game *g, uint32_t address, uint8_t value) {
    if (is_chip(address)) {
        finish_chip(((Shadow *)g->host)->console->snes);
    }
    snes_cpuWrite(((Shadow *)g->host)->console->snes, address, value);
}

static void machine_pass_time(Game *g) {
    snes_cpuIdle(((Shadow *)g->host)->console->snes, false);
}

static void push(Cpu *cpu, uint8_t *ram, uint8_t value) {
    ram[cpu->sp--] = value;
}

static bool number_needs_argument(uint32_t number) {
    return (registry[number].takes_a);
}

static void give_up(Shadow *shadow, const char *trouble) {
    shadow->trouble = trouble;
    longjmp(shadow->stop, 1);
}

static void switch_task(Game *g, Shadow *shadow, uint32_t number) {
    Snes *snes = shadow->console->snes;
    const Cpu *cpu = snes->cpu;
    settle(snes);
    if (registry[number].task == TASK_ENDS || shadow->waits_done == shadow->wait_count) {
        longjmp(shadow->stop, 1);
    }
    const Wait *wait = &shadow->waits[shadow->waits_done];
    Tally unused = {0};
    keep(shadow, shadow->got);
    shadow->got->dp = g->dp;
    shadow->got->db = g->db;
    if (wait->number != number) {
        give_up(shadow, "it waits in another way");
    }
    if (number_needs_argument(number) && wait->argument != (uint8_t)g->a) {
        give_up(shadow, "it waits for another time");
    }
    if (compare(shadow, &wait->before, 0u, (uint16_t)shadow->entry_sp, false, &unused) != 0u) {
        shadow->trouble = "";
        longjmp(shadow->stop, 1);
    }
    shadow->waits_done++;
    console_load(shadow->console, wait->after, shadow->state_bytes);
    quiet(snes);
    g->a = cpu->a;
    g->dp = cpu->dp;
    g->db = cpu->db;
}

static void machine_call(Game *g, uint32_t number) {
    Shadow *shadow = g->host;
    const RoutineEntry *entry = &registry[number];
    Snes *snes = shadow->console->snes;
    Cpu *cpu = snes->cpu;
    uint16_t sp = cpu->sp;
    if (shadow->lost) {
        return;
    }
    if (entry->task == TASK_WAITS || entry->task == TASK_ENDS) {
        switch_task(g, shadow, number);
        return;
    }
    if (entry->task == TASK_MAY_WAIT && shadow->can_wait) {
        give_up(shadow, "it calls a routine that waits and is not in C");
    }
    if (entry->far_call) {
        push(cpu, snes->ram, cpu->k);
    }
    push(cpu, snes->ram, 0xFFu);
    push(cpu, snes->ram, 0xF0u);
    uint32_t start = runs_at(shadow, entry->address);
    cpu->k = (uint8_t)(start >> 16);
    cpu->pc = (uint16_t)start;
    cpu->a = g->a;
    cpu->mf = entry->m != 0u;
    cpu->xf = entry->x != 0u && !(entry->wide_index && (g->x > 0xFFu || g->y > 0xFFu));
    cpu->x = cpu->xf ? (uint16_t)(g->x & 0xFFu) : g->x;
    cpu->y = cpu->xf ? (uint16_t)(g->y & 0xFFu) : g->y;
    cpu->dp = g->dp;
    cpu->db = entry->db >= 0 ? (uint8_t)entry->db : g->db;
    cpu->c = g->c;
    cpu->z = g->z;
    cpu->n = g->n;
    cpu->v = g->v;
    cpu->d = false;
    shadow->lost = !run_until_return(shadow, cpu->sp, false);
    g->a = cpu->a;
    g->x = cpu->x;
    g->y = cpu->y;
    g->dp = cpu->dp;
    if (entry->db < 0 || cpu->db != (uint8_t)entry->db) {
        g->db = cpu->db;
    }
    g->c = cpu->c;
    g->z = cpu->z;
    g->n = cpu->n;
    g->v = cpu->v;
    cpu->sp = sp;
}

static const Machine machine = {machine_read, machine_write, machine_call, machine_pass_time};

static void run_in_c(Shadow *shadow, const RoutineEntry *entry) {
    Snes *snes = shadow->console->snes;
    const Cpu *cpu = snes->cpu;
    Game game = {
        .ram = snes->ram, .rom = ((Board *)snes->cart)->cart.rom, .machine = &machine, .host = shadow,
        .a = cpu->a, .x = cpu->x, .y = cpu->y, .dp = cpu->dp, .db = cpu->db,
        .c = cpu->c, .z = cpu->z, .n = cpu->n, .v = cpu->v,
    };
    shadow->runs++;
    shadow->in_c = true;
    if (setjmp(shadow->stop) == 0) {
        entry->run(&game);
        shadow->came_back = true;
        settle(snes);
    }
    shadow->in_c = false;
    keep(shadow, shadow->got);
    shadow->got->a = game.a;
    shadow->got->x = game.x;
    shadow->got->y = game.y;
    shadow->got->dp = game.dp;
    shadow->got->db = game.db;
    shadow->got->c = game.c;
    shadow->got->z = game.z;
    shadow->got->n = game.n;
    shadow->got->v = game.v;
}

static bool is_same(const Shadow *shadow, const Outcome *want, uint8_t outputs, uint16_t sp) {
    Tally unused = {0};
    bool same_end = shadow->came_back == !(shadow->cut_short || shadow->ended);
    return !shadow->lost && !shadow->trouble && same_end && shadow->waits_done == shadow->wait_count && compare(shadow, want, outputs, sp, false, &unused) == 0u;
}

static void judge(Shadow *shadow, uint32_t number, uint16_t sp) {
    Tally *tally = &shadow->tallies[number];
    bool stopped = shadow->cut_short || shadow->ended;
    uint8_t outputs = stopped ? 0u : registry[number].outputs;
    const Outcome *want = shadow->want;
    if (is_same(shadow, want, outputs, sp)) {
        tally->same++;
        return;
    }
    if (tally->different == 0u) {
        say(tally, "frame %u%s:", shadow->frame, shadow->trying ? ", random state" : "");
        if (shadow->lost) {
            say(tally, " a ROM routine it calls did not return;");
        }
        if (shadow->waits_done < shadow->wait_count) {
            want = &shadow->waits[shadow->waits_done].before;
            outputs = 0u;
            say(tally, " at wait %u:", shadow->waits_done + 1u);
        }
        if (shadow->trouble) {
            say(tally, " %s;", shadow->trouble);
        }
        if (shadow->came_back && (stopped || shadow->waits_done != shadow->wait_count)) {
            say(tally, " it came back; waited %u times not %u;", shadow->waits_done, shadow->wait_count);
        }
        compare(shadow, want, outputs, sp, true, tally);
    }
    tally->different++;
}

static void run_both(Shadow *shadow, uint32_t number) {
    Console *console = shadow->console;
    Snes *snes = console->snes;
    Tally *tally = &shadow->tallies[number];
    uint16_t sp = snes->cpu->sp;
    shadow->current = number;
    shadow->left = false;
    shadow->wait_count = 0u;
    shadow->waits_done = 0u;
    shadow->cut_short = false;
    shadow->ended = false;
    shadow->came_back = false;
    shadow->trouble = NULL;
    shadow->entry_sp = sp;
    shadow->can_wait = registry[number].task == TASK_MAY_WAIT;
    shadow->nmi = snes->nmiEnabled;
    console_save(console, shadow->state);
    quiet(snes);
    shadow->read_count = 0u;
    watching = shadow;
    snes->cpu->read = read_watched;
    bool returned = run_until_return(shadow, sp, true);
    snes->cpu->read = snes_cpuRead;
    if (returned) {
        settle(snes);
        keep(shadow, shadow->want);
        keep_registers(snes->cpu, shadow->want);
        console_load(console, shadow->state, shadow->state_bytes);
        quiet(snes);
        shadow->lost = false;
        run_in_c(shadow, &registry[number]);
        judge(shadow, number, sp);
    } else if (shadow->left) {
        tally->outside++;
    } else {
        tally->endless++;
    }
    console_load(console, shadow->state, shadow->state_bytes);
    shadow->current = NOBODY;
}

static uint32_t roll(Shadow *shadow, uint32_t sides) {
    shadow->random ^= shadow->random << 13;
    shadow->random ^= shadow->random >> 17;
    shadow->random ^= shadow->random << 5;
    return shadow->random % sides;
}

static uint8_t new_value(Shadow *shadow, uint8_t old) {
    switch (roll(shadow, 6u)) {
    case 0u: return 0u;
    case 1u: return (uint8_t)(old + 1u);
    case 2u: return (uint8_t)(old - 1u);
    case 3u: return (uint8_t)roll(shadow, 256u);
    case 4u: return (uint8_t)(1u << roll(shadow, 8u));
    default: return (uint8_t)(roll(shadow, 16u) * 2u);
    }
}

static const struct {
    uint16_t first;
    uint16_t size;
    uint16_t count;
} object_lists[] = {{0x0B48u, 0x20u, 12u}, {0x0D18u, 0x40u, 15u}, {0x10D8u, 0x40u, 9u}, {0x1318u, 0x40u, 8u}, {0x1518u, 0x30u, 16u}, {0x1818u, 0x20u, 40u}, {0x1D18u, 0x10u, 16u}};

static void take_all_slots(Shadow *shadow) {
    uint8_t *ram = shadow->console->snes->ram;
    for (uint32_t i = 0u; i < sizeof(object_lists) / sizeof(object_lists[0]); i++) {
        for (uint32_t slot = 0u; slot < object_lists[i].count; slot++) {
            ram[object_lists[i].first + slot * object_lists[i].size] |= 1u;
        }
    }
}

static void change_state(Shadow *shadow) {
    Snes *snes = shadow->console->snes;
    Cpu *cpu = snes->cpu;
    if (roll(shadow, 12u) == 0u) {
        take_all_slots(shadow);
    }
    for (uint32_t times = roll(shadow, 4u) + 1u; times > 0u && shadow->read_count > 0u; times--) {
        uint32_t at = shadow->reads[roll(shadow, shadow->read_count)];
        bool is_code = at >= RAM_CODE && at < RAM_CODE_END;
        if (!is_code && (at + STACK_BYTES < cpu->sp || at > cpu->sp + STACK_ABOVE)) {
            snes->ram[at] = new_value(shadow, snes->ram[at]);
        }
    }
    if (roll(shadow, 3u) == 0u) {
        cpu->a = (uint16_t)((cpu->a & 0xFF00u) | new_value(shadow, (uint8_t)cpu->a));
    }
    if (roll(shadow, 4u) == 0u) {
        cpu->c = !cpu->c;
    }
}

static void try_states(Shadow *shadow, uint32_t number, bool as_it_is) {
    Console *console = shadow->console;
    Tally *tally = &shadow->tallies[number];
    uint8_t *kept = malloc(shadow->state_bytes);
    if (!kept) {
        return;
    }
    console_save(console, kept);
    shadow->trying = true;
    for (uint32_t i = 0u; i < TRIES_AT_ONCE && tally->tried < shadow->tries; i++) {
        uint32_t good = tally->same;
        tally->tried++;
        if (!as_it_is || i > 0u) {
            change_state(shadow);
        }
        run_both(shadow, number);
        if (tally->same > good && roll(shadow, 2u) == 0u) {
            console_save(console, kept);
        } else {
            console_load(console, kept, shadow->state_bytes);
        }
    }
    shadow->trying = false;
    free(kept);
}

static bool can_borrow(const Shadow *shadow, uint32_t number) {
    const RoutineEntry *entry = &registry[number];
    const Cpu *cpu = shadow->console->snes->cpu;
    return (entry->page >= 0 || cpu->dp >= 0x100u);
}

static void borrow_state(Shadow *shadow) {
    Console *console = shadow->console;
    Snes *snes = console->snes;
    Cpu *cpu = snes->cpu;
    if (shadow->unseen_count == 0u) {
        return;
    }
    uint32_t place = roll(shadow, shadow->unseen_count);
    uint32_t number = shadow->unseen[place];
    const Tally *tally = &shadow->tallies[number];
    if (tally->hits > 0u || tally->tried >= shadow->tries) {
        shadow->unseen[place] = shadow->unseen[--shadow->unseen_count];
        return;
    }
    if (!can_borrow(shadow, number)) {
        return;
    }
    const RoutineEntry *entry = &registry[number];
    uint8_t *kept = malloc(shadow->state_bytes);
    if (!kept) {
        return;
    }
    console_save(console, kept);
    if (entry->far_call) {
        push(cpu, snes->ram, cpu->k);
    }
    push(cpu, snes->ram, 0xFFu);
    push(cpu, snes->ram, 0xF0u);
    uint32_t start = runs_at(shadow, entry->address);
    cpu->k = (uint8_t)(start >> 16);
    cpu->pc = (uint16_t)start;
    cpu->mf = entry->m != 0u;
    cpu->xf = entry->x != 0u;
    if (cpu->xf) {
        cpu->x &= 0xFFu;
        cpu->y &= 0xFFu;
    }
    if (entry->db >= 0) {
        cpu->db = (uint8_t)entry->db;
    } else if ((cpu->db & 0x7Fu) >= 0x40u) {
        cpu->db = LOW_BANK;
    }
    if (entry->page >= 0) {
        cpu->dp = (uint16_t)entry->page;
    }
    try_states(shadow, number, true);
    console_load(console, kept, shadow->state_bytes);
    free(kept);
}

static bool is_due(const Shadow *shadow, Tally *tally) {
    uint32_t done = tally->same + tally->different + tally->endless;
    tally->hits++;
    if (done >= shadow->limit + tally->tried || tally->endless > 2u + tally->tried || tally->hits < tally->next) {
        return false;
    }
    tally->next = done < FIRST_CHECKS ? tally->hits + 1u : tally->hits + tally->hits / 6u + 1u;
    return true;
}

static void step(Shadow *shadow) {
    Snes *snes = shadow->console->snes;
    const Cpu *cpu = snes->cpu;
    if (!cpu->intWanted && !cpu->resetWanted && !cpu->waiting) {
        uint32_t place = code_place(shadow, ((uint32_t)cpu->k << 16) | cpu->pc);
        uint32_t number = place < ROM_BYTES ? shadow->listed[place] : NOT_LISTED;
        if (number != NOT_LISTED && is_due(shadow, &shadow->tallies[number])) {
            console_save(shadow->console, shadow->base);
            run_both(shadow, number);
            if (shadow->tries > 0u) {
                try_states(shadow, number, false);
                console_load(shadow->console, shadow->base, shadow->state_bytes);
            }
        }
    }
    cpu_runOpcode(snes->cpu);
}

static void borrow_some(Shadow *shadow) {
    const Cpu *cpu = shadow->console->snes->cpu;
    if (!cpu->intWanted && !cpu->resetWanted && !cpu->waiting) {
        for (uint32_t i = 0u; i < BORROW_ROUNDS; i++) {
            borrow_state(shadow);
        }
    }
}

Shadow *shadow_new(const uint8_t *rom, uint32_t rom_size, uint32_t limit) {
    Shadow *shadow = calloc(1u, sizeof(*shadow));
    shadow->console = console_new(rom, rom_size);
    shadow->listed = malloc(ROM_BYTES * sizeof(*shadow->listed));
    shadow->switches = malloc(ROM_BYTES * sizeof(*shadow->switches));
    shadow->table_ends = calloc(ROM_BYTES, sizeof(*shadow->table_ends));
    shadow->waits = calloc(MAX_WAITS, sizeof(*shadow->waits));
    shadow->covered = calloc(ROM_BYTES, 1u);
    shadow->tallies = calloc(registry_count + 1u, sizeof(*shadow->tallies));
    shadow->want = malloc(sizeof(*shadow->want));
    shadow->got = malloc(sizeof(*shadow->got));
    shadow->limit = limit;
    shadow->code = calloc(ROM_BYTES, 1u);
    shadow->random = 0x2545F491u;
    shadow->current = NOBODY;
    memset(shadow->listed, 0xFF, ROM_BYTES * sizeof(*shadow->listed));
    memset(shadow->switches, 0xFF, ROM_BYTES * sizeof(*shadow->switches));
    for (uint32_t i = 0u; i < registry_count; i++) {
        if (registry[i].task == TASK_WAITS || registry[i].task == TASK_ENDS) {
            shadow->switches[place_of(registry[i].address)] = (uint16_t)i;
        }
        if (registry[i].run) {
            shadow->listed[place_of(registry[i].address)] = (uint16_t)i;
        }
    }
    shadow->unseen = malloc((registry_count + 1u) * sizeof(*shadow->unseen));
    shadow->state_bytes = console_save(shadow->console, NULL);
    shadow->state = malloc(shadow->state_bytes);
    shadow->base = malloc(shadow->state_bytes);
    for (uint32_t i = 0u; i < MAX_WAITS; i++) {
        shadow->waits[i].after = malloc(shadow->state_bytes);
    }
    draw_lines = false;
    return shadow;
}

void shadow_free(Shadow *shadow) {
    console_free(shadow->console);
    for (uint32_t i = 0u; i < MAX_WAITS; i++) {
        free(shadow->waits[i].after);
    }
    free(shadow->waits);
    free(shadow->switches);
    free(shadow->jumps);
    free(shadow->table_ends);
    free(shadow->listed);
    free(shadow->covered);
    free(shadow->code);
    free(shadow->tallies);
    free(shadow->want);
    free(shadow->got);
    free(shadow->state);
    free(shadow->base);
    free(shadow->unseen);
    free(shadow);
}

void shadow_skip(Shadow *shadow, uint32_t number) {
    shadow->listed[place_of(registry[number].address)] = NOT_LISTED;
}

uint8_t *shadow_ram(Shadow *shadow) {
    return shadow->console->snes->ram;
}

const uint8_t *shadow_covered(Shadow *shadow) {
    return shadow->covered;
}

void shadow_try(Shadow *shadow, uint32_t tries, uint32_t seed, const uint8_t *code, const uint64_t *jumps, uint32_t jump_count, const uint32_t *table_ends) {
    shadow->tries = tries;
    for (uint32_t i = 0u; i < registry_count; i++) {
        if (registry[i].run && shadow->listed[place_of(registry[i].address)] == i) {
            shadow->unseen[shadow->unseen_count++] = i;
        }
    }
    shadow->random = seed | 1u;
    memcpy(shadow->code, code, ROM_BYTES);
    memcpy(shadow->table_ends, table_ends, ROM_BYTES * sizeof(*shadow->table_ends));
    shadow->jump_count = 0u;
    free(shadow->jumps);
    shadow->jumps = malloc((jump_count + 1u) * sizeof(*shadow->jumps));
    if (shadow->jumps) {
        memcpy(shadow->jumps, jumps, jump_count * sizeof(*shadow->jumps));
        shadow->jump_count = jump_count;
    }
}

uint32_t shadow_current(const Shadow *shadow, uint32_t *run) {
    *run = shadow->runs;
    return shadow->in_c ? shadow->current : NOBODY;
}

void shadow_frame(Shadow *shadow, uint32_t buttons) {
    Snes *snes = shadow->console->snes;
    draw_lines = false;
    snes->input1->currentState = (uint16_t)buttons;
    while (snes->inVblank) {
        step(shadow);
    }
    uint32_t frame = snes->frames;
    uint32_t steps = 0u;
    while (!snes->inVblank && frame == snes->frames) {
        step(shadow);
        if (shadow->tries > 0u && ++steps % 1000u == 0u) {
            borrow_some(shadow);
        }
    }
    shadow->frame++;
}

void shadow_tally(const Shadow *shadow, uint32_t number, uint32_t *counts, char *message) {
    const Tally *tally = &shadow->tallies[number];
    counts[0] = tally->hits;
    counts[1] = tally->same;
    counts[2] = tally->different;
    counts[3] = tally->endless;
    counts[4] = tally->outside;
    counts[5] = tally->tried;
    memcpy(message, tally->message, MESSAGE_BYTES);
}

void shadow_ram_code(Shadow *shadow, uint32_t source, uint32_t run, uint32_t size) {
    if (shadow->block_count < MAX_BLOCKS) {
        shadow->blocks[shadow->block_count++] = (RamBlock){source, run, size};
    }
}
