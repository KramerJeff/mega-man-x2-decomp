#include "common.h"

#define IRQ_VECTOR_LOW 0x1FF4u
#define IRQ_IDLE_ADDRESS 0x23C0u
#define NMI_AND_JOYPAD 0x81u
#define SOUND_STOP_MUSIC 0xF1u

static void run_screens_for_ever(Game *g) {
    for (;;) {
        g->x = obj8(g, MAIN_STATE);
        switch (g->x) {
        case 0u: run_attract_mode(g); break;
        case 2u: run_title_menu(g); break;
        case 4u: run_title_screen(g); break;
        default: break;
        }
        yield_task(g);
    }
}

ROUTINE(main_loop) {
    set_obj8(g, MAIN_STATE, 0u);
    set_obj8(g, SCREEN_STATE, 0u);
    set_obj8(g, SCENE_STATE, 0u);
    set_obj8(g, SCENE_PHASE, 0u);
    run_screens_for_ever(g);
}

ROUTINE(run_title_screen) {
    run_wireframe_logo(g);
}

ROUTINE(check_intro_skip) {
    wait_frames(g, 1u);
    if ((obj8(g, PAD_PRESSED_HIGH) & PAD_START) != 0u) {
        leave_attract_mode(g);
        stop_split_screen(g);
        restart_title_state(g, 2u);
        run_screens_for_ever(g);
    }
}

ROUTINE(stop_split_screen_long) {
    stop_split_screen(g);
}

ROUTINE(stop_split_screen) {
    set_ram16(g, IRQ_VECTOR_LOW, IRQ_IDLE_ADDRESS);
    g->a = IRQ_IDLE_ADDRESS;
    set_a8(g, NMI_AND_JOYPAD);
    set_ram8(g, WRAM_NMITIMEN, NMI_AND_JOYPAD);
    nmi_on(g);
}

ROUTINE(run_attract_mode) {
    g->x = obj8(g, SCREEN_STATE);
    switch (g->x) {
    case 0u: attract_mode_start(g); break;
    case 2u: run_opening(g); break;
    case 4u: run_title_logo(g); break;
    case 6u: run_demo(g); break;
    default: break;
    }
    g->x = obj8(g, SCREEN_STATE);
    if (g->x != 0u && (obj8(g, PAD_PRESSED_HIGH) & PAD_START) != 0u) {
        leave_attract_mode(g);
    }
}

ROUTINE(leave_attract_mode) {
    set_a8(g, SOUND_STOP_MUSIC);
    sound_queue(g);
    restart_title_state(g, 2u);
}
