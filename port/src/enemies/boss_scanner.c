#include "helpers.h"

#define SCANNER_COUNT 0x33u
#define SCAN_SOUNDS_LEFT 0x34u
#define LEAVE_TIMER 0x36u
#define LEAVE_FLICKER 0x37u
#define SCANNER_BUSY (WRAM_SCENE_VARS + 5u)

static void flicker_out(Game *g) {
    uint8_t mask;
    add_obj8(g, LEAVE_TIMER, -1);
    if (obj8(g, LEAVE_TIMER) == 0u) {
        mask = obj8(g, LEAVE_FLICKER);
        if (mask & 0x80u) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        set_obj8(g, LEAVE_FLICKER, (uint8_t)(mask | 0x80u));
        set_obj8(g, LEAVE_TIMER, 0x20u);
    }
    mask = obj8(g, LEAVE_FLICKER);
    if (!(mask & 0x80u)) {
        if ((mask & ram8(g, WRAM_FRAME_COUNTER)) != 0u) {
            draw_on_screen(g);
        }
    } else if ((mask & 0x0Fu & ram8(g, WRAM_FRAME_COUNTER)) == 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(update_boss_scanner) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: boss_scanner_start(g); break;
    case 2u: boss_scanner_run(g); break;
    case 4u: scanner_remove(g); break;
    default: break;
    }
}

ROUTINE(boss_scanner_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    start_anim(g, 0x0Au);
    set_obj8(g, SCANNER_COUNT, 2u);
    set_ram8(g, SCANNER_BUSY, 2u);
    set_obj8(g, LEAVE_TIMER, 0x18u);
    set_obj8(g, LEAVE_FLICKER, 7u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(boss_scanner_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: scanner_appear(g); break;
    case 2u: boss_scanner_scan(g); break;
    case 4u: boss_scanner_leave(g); break;
    default: break;
    }
}

ROUTINE(boss_scanner_scan) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: scanner_scan_freeze(g); break;
    case 0x2u: scanner_scan_darken(g); break;
    case 0x4u: scanner_scan_flash(g); break;
    case 0x6u: boss_scanner_scan_read(g); break;
    case 0x8u: scanner_scan_unfreeze(g); break;
    case 0xAu: boss_scanner_scan_end(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(boss_scanner_scan_read) {
    step_anim(g);
    scanner_play_scan_sound(g);
    add_obj8(g, SCAN_SOUNDS_LEFT, -1);
    if (obj8(g, SCAN_SOUNDS_LEFT) == 0u) {
        set_obj8(g, OBJ_STEP, 8u);
    }
}

ROUTINE(boss_scanner_scan_end) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_ram8(g, SCANNER_BUSY, 0u);
        set_obj8(g, LEAVE_TIMER, 0x20u);
        set_obj8(g, LEAVE_FLICKER, 3u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(boss_scanner_leave) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: scanner_scatter_parts(g); break;
    case 2u: scanner_wait_scatter(g); break;
    case 4u: scanner_leave_done(g); break;
    default: break;
    }
    flicker_out(g);
}
