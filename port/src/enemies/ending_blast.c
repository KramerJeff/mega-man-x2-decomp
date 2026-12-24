#include "helpers.h"

#define BLAST_TIMER 0x33u
#define BLAST_TIMER_HIGH 0x34u
#define BLAST_COUNT 0x35u
#define BLAST_FRAME 0x36u
#define BLAST_DELAY 0x37u
#define ENDING_STAGE (WRAM_SCENE_VARS + 1u)
#define WHITE 0x1Fu

static void next_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static bool timer_done(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

static bool scene_over(const Game *g) {
    return (ram8(g, ENDING_STAGE) & 0x80u) != 0u;
}

static void fill_screen_white(Game *g) {
    set_ram8(g, WRAM_COLOUR_MATH, 0xA0u);
    set_ram8(g, WRAM_FIXED_RED, WHITE);
    set_ram8(g, WRAM_FIXED_GREEN, WHITE);
    set_ram8(g, WRAM_FIXED_BLUE, WHITE);
}

ROUTINE(update_ending_blast) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: ending_flash(g); break;
    case 2u: ending_explosions(g); break;
    case 4u: ending_blast_prop(g); break;
    case 6u: ending_shake(g); break;
    case 8u: ending_glow(g); break;
    case 10u: ending_palette_steps(g); break;
    case 12u: ending_brighten(g); break;
    default: break;
    }
}

ROUTINE(ending_flash) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ending_flash_start(g); break;
    case 2u: ending_flash_run(g); break;
    case 4u: ending_blast_remove(g); break;
    default: break;
    }
}

ROUTINE(ending_flash_start) {
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    fill_screen_white(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(ending_flash_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u:
    case 2u:
    case 4u: ending_flash_blink(g); break;
    case 6u: ending_flash_wait(g); break;
    case 8u: ending_flash_finale(g); break;
    default: break;
    }
}

ROUTINE(ending_flash_blink) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ending_flash_blink_dark(g); break;
    case 2u: ending_flash_blink_bright(g); break;
    case 4u: ending_flash_blink_next(g); break;
    default: break;
    }
}

ROUTINE(ending_flash_blink_dark) {
    set_ram8(g, WRAM_COLOUR_MATH, 0x20u);
    set_obj8(g, BLAST_TIMER, 3u);
    next_step(g, 2u);
}

ROUTINE(ending_flash_blink_bright) {
    if (timer_done(g, BLAST_TIMER)) {
        set_ram8(g, WRAM_COLOUR_MATH, 0xA0u);
        set_obj8(g, BLAST_TIMER, 8u);
        next_step(g, 4u);
    }
}

ROUTINE(ending_flash_blink_next) {
    if (timer_done(g, BLAST_TIMER)) {
        add_obj8(g, OBJ_SUB_STATE, 2);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(ending_flash_wait) {
    if (obj8(g, OBJ_STEP) == 0u) {
        set_ram8(g, ENDING_STAGE, 1u);
        set_obj8(g, BLAST_TIMER, 0x78u);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    if (timer_done(g, BLAST_TIMER)) {
        set_obj8(g, BLAST_COUNT, 3u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(ending_flash_finale) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ending_flash_finale_bright(g); break;
    case 2u: ending_flash_finale_dim(g); break;
    case 4u: ending_flash_finale_repeat(g); break;
    case 6u: ending_flash_finale_hold(g); break;
    default: break;
    }
}

ROUTINE(ending_flash_finale_bright) {
    set_obj8(g, BLAST_TIMER, 8u);
    fill_screen_white(g);
    next_step(g, 2u);
}

ROUTINE(ending_flash_finale_dim) {
    if (timer_done(g, BLAST_TIMER)) {
        set_ram8(g, WRAM_COLOUR_MATH, 0x23u);
        set_obj8(g, BLAST_TIMER, 3u);
        next_step(g, 4u);
    }
}

ROUTINE(ending_flash_finale_repeat) {
    if (!timer_done(g, BLAST_TIMER)) {
        return;
    }
    if (!timer_done(g, BLAST_COUNT)) {
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    set_ram8(g, WRAM_COLOUR_MATH, 0xA0u);
    set_obj8(g, BLAST_COUNT, 3u);
    set_obj8(g, BLAST_TIMER, 0x5Au);
    next_step(g, 6u);
}

ROUTINE(ending_flash_finale_hold) {
    if (!timer_done(g, BLAST_TIMER)) {
        return;
    }
    if (scene_over(g)) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(ending_blast_remove) {
    remove_object(g);
}

ROUTINE(ending_explosions) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ending_explosions_start(g); break;
    case 2u: ending_explosions_run(g); break;
    case 4u: ending_blast_remove(g); break;
    default: break;
    }
}

ROUTINE(ending_explosions_start) {
    set_obj8(g, BLAST_COUNT, 0u);
    set_obj8(g, BLAST_TIMER, 0x23u);
    set_obj8(g, BLAST_DELAY, 1u);
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x80u));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(ending_explosions_run) {
    if (scene_over(g)) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: ending_explosions_grow(g); break;
    case 2u: ending_explosions_steady(g); break;
    default: break;
    }
    if (timer_done(g, BLAST_DELAY)) {
        g->x = obj8(g, BLAST_COUNT);
        set_obj8(g, BLAST_DELAY, rom8(g, ENDING_EXPLOSIONS_RUN_DATA + g->x));
        spawn_ending_explosion(g);
        spawn_ending_explosion(g);
        spawn_ending_explosion(g);
        play_random_explosion_sound(g);
    }
}

ROUTINE(ending_explosions_grow) {
    if (timer_done(g, BLAST_TIMER)) {
        set_obj8(g, BLAST_TIMER, 0x19u);
        add_obj8(g, BLAST_COUNT, 1);
        if (obj8(g, BLAST_COUNT) == 0x0Cu) {
            set_obj8(g, OBJ_SUB_STATE, 2u);
        }
    }
    ending_explosions_steady(g);
}

ROUTINE(ending_explosions_steady) {
    (void)g;
}

ROUTINE(ending_blast_prop) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ending_blast_prop_start(g); break;
    case 2u: ending_blast_prop_run(g); break;
    case 4u: ending_blast_remove(g); break;
    default: break;
    }
}

ROUTINE(ending_blast_prop_start) {
    init_object(g);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj16(g, OBJ_X, 0x07B0u);
    set_obj16(g, OBJ_Y, 0x0369u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(ending_blast_prop_run) {
    if (scene_over(g)) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(ending_shake) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ending_shake_start(g); break;
    case 2u: ending_shake_run(g); break;
    case 4u: ending_blast_remove(g); break;
    default: break;
    }
}

ROUTINE(ending_shake_start) {
    set_obj8(g, BLAST_COUNT, 1u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(ending_shake_run) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, BLAST_TIMER, 0x3Cu);
        set_a8(g, 0x3Cu);
        g->x = obj8(g, BLAST_COUNT);
        g->y = 1u;
        start_shake_y_with(g);
        return;
    }
    if (scene_over(g)) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if (timer_done(g, BLAST_TIMER)) {
        if (obj8(g, BLAST_COUNT) != 4u) {
            add_obj8(g, BLAST_COUNT, 1);
        }
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(ending_glow) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ending_palette_start(g); break;
    case 2u: ending_glow_run(g); break;
    case 4u: ending_blast_remove(g); break;
    default: break;
    }
}

ROUTINE(ending_palette_start) {
    set_obj8(g, BLAST_TIMER, 1u);
    set_obj8(g, BLAST_COUNT, 0u);
    set_obj8(g, BLAST_FRAME, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(ending_glow_run) {
    if (scene_over(g)) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: ending_glow_rise(g); break;
    case 2u: ending_glow_peak(g); break;
    case 4u: ending_glow_fall(g); break;
    default: break;
    }
}

ROUTINE(ending_glow_rise) {
    if (!timer_done(g, BLAST_TIMER)) {
        return;
    }
    ending_glow_load_palette(g);
    set_obj8(g, BLAST_FRAME, (uint8_t)((obj8(g, BLAST_FRAME) + 1u) & 0x07u));
    if (obj8(g, BLAST_FRAME) != 0u) {
        return;
    }
    add_obj8(g, BLAST_COUNT, 1);
    if (obj8(g, BLAST_COUNT) == 3u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(ending_glow_peak) {
    if (!timer_done(g, BLAST_TIMER)) {
        return;
    }
    ending_glow_load_palette(g);
    add_obj8(g, BLAST_FRAME, 1);
    if (obj8(g, BLAST_FRAME) == 4u) {
        set_obj8(g, BLAST_FRAME, 2u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(ending_glow_fall) {
    if (!timer_done(g, BLAST_TIMER)) {
        return;
    }
    ending_glow_load_palette(g);
    add_obj8(g, BLAST_FRAME, -1);
    if (obj8(g, BLAST_FRAME) & 0x80u) {
        set_obj8(g, BLAST_FRAME, 0u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(ending_palette_steps) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ending_palette_start(g); break;
    case 2u: ending_palette_steps_run(g); break;
    case 4u: ending_blast_remove(g); break;
    default: break;
    }
}

ROUTINE(ending_palette_steps_run) {
    if (!timer_done(g, BLAST_TIMER)) {
        return;
    }
    set_obj8(g, BLAST_TIMER, 0x4Fu);
    set_ram8(g, 0x0012u, 5u);
    set_ram16(g, 0x0010u, (uint16_t)(obj8(g, BLAST_FRAME) * 16u + (uint16_t)ENDING_PALETTE_STEPS_RUN_DATA));
    g->x = 0x50u;
    g->y = 0x0Eu;
    copy_ending_palette(g);
    add_obj8(g, BLAST_FRAME, 1);
    if (obj8(g, BLAST_FRAME) == 8u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(ending_brighten) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ending_brighten_start(g); break;
    case 2u: ending_brighten_run(g); break;
    case 4u: ending_blast_remove(g); break;
    default: break;
    }
}

ROUTINE(ending_brighten_start) {
    set_obj8(g, BLAST_TIMER, 0u);
    set_obj8(g, BLAST_TIMER_HIGH, 0u);
    set_obj8(g, BLAST_COUNT, 1u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(ending_brighten_run) {
    uint16_t level;
    if (!timer_done(g, BLAST_COUNT)) {
        return;
    }
    set_obj8(g, BLAST_COUNT, 0x32u);
    set_ram16(g, 0x0000u, obj16(g, BLAST_TIMER));
    g->x = 0u;
    g->y = 0x0100u;
    palette_add_long(g);
    set_ram16(g, 0x0000u, (uint16_t)(obj16(g, BLAST_TIMER) >> 1));
    g->x = 0x0120u;
    g->y = 0x0140u;
    palette_add_long(g);
    level = (uint16_t)(obj16(g, BLAST_TIMER) + 1u);
    set_obj16(g, BLAST_TIMER, level);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (level == 0x000Fu) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}
