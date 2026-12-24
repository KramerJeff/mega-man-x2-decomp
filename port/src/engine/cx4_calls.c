#include "hardware.h"

#define CX4_BUSY 0x40u
#define STUBS_IN_ROM 0xCCF2u
#define STUBS_IN_RAM 0x2680u
#define STUBS_SIZE 0x14Fu

static void wait_for_cx4(Game *g) {
    while ((reg_read8(g, CX4_STATUS) & CX4_BUSY) != 0u) {
        wait_a_little(g);
    }
}

static void hold_nmi(Game *g) {
    reg_write8(g, NMITIMEN, ram8(g, WRAM_NMITIMEN) & PAD_READ_ON);
}

static void allow_nmi(Game *g) {
    reg_write8(g, NMITIMEN, ram8(g, WRAM_NMITIMEN));
}

static void choose_page(Game *g) {
    reg_write8(g, CX4_PAGE, (uint8_t)g->a);
    reg_write8(g, CX4_PAGE + 1u, 0u);
}

static void load_page(Game *g) {
    choose_page(g);
    reg_write8(g, CX4_CACHE_PAGE, (uint8_t)g->x);
    wait_for_cx4(g);
}

static void run_program(Game *g) {
    reg_write8(g, CX4_RUN, (uint8_t)g->y);
    wait_for_cx4(g);
}

ROUTINE(cx4_load_and_run) {
    wait_for_cx4(g);
    hold_nmi(g);
    load_page(g);
    run_program(g);
    allow_nmi(g);
}

ROUTINE(cx4_run) {
    wait_for_cx4(g);
    choose_page(g);
    hold_nmi(g);
    run_program(g);
    allow_nmi(g);
}

ROUTINE(cx4_load_page) {
    wait_for_cx4(g);
    hold_nmi(g);
    load_page(g);
    allow_nmi(g);
}

ROUTINE(cx4_start_dma) {
    wait_for_cx4(g);
    hold_nmi(g);
    reg_write8(g, CX4_COPY_START, (uint8_t)g->a);
    wait_for_cx4(g);
    allow_nmi(g);
}

ROUTINE(cx4_run_last_page) {
    cx4_run_last_page_body(g);
}

ROUTINE(cx4_load_page_no_guard) {
    wait_for_cx4(g);
    load_page(g);
}

ROUTINE(cx4_run_no_guard) {
    wait_for_cx4(g);
    choose_page(g);
    run_program(g);
}

ROUTINE(cx4_run_last_page_body) {
    wait_for_cx4(g);
    hold_nmi(g);
    reg_write8(g, CX4_RUN, (uint8_t)g->a);
    wait_for_cx4(g);
    allow_nmi(g);
}

ROUTINE(cx4_copy_stubs) {
    g->x = STUBS_SIZE - 1u;
    cx4_copy_stub_byte(g);
}

ROUTINE(cx4_copy_stub_byte) {
    for (int32_t at = g->x; at >= 0; at--) {
        set_ram8(g, STUBS_IN_RAM + (uint32_t)at, rom8(g, STUBS_IN_ROM + (uint32_t)at));
    }
}

ROUTINE(boot_cx4) {
    g->x = 1u;
    g->y = 2u;
    fade_in_step(g);
    cx4_setup(g);
    run_cx4_self_test(g);
    g->x = 1u;
    g->y = 1u;
    fade_out_step(g);
    clear_screen(g);
    task_yield(g);
}
