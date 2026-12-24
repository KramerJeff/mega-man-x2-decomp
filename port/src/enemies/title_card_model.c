#include "helpers.h"

#define CARD_TURN_B 0x33u
#define CARD_TURN_A 0x35u
#define CARD_SCALE 0x39u
#define CARD_TIMER 0x3Cu
#define CARD_TURN_STEP 0x0200u
#define LARGEST_SCALE 0x7Au

static void next_phase(Game *g) {
    add_obj8(g, OBJ_SUB_STATE, 2);
}

ROUTINE(update_title_card_model) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: title_card_model_start(g); break;
    case 2u: title_card_model_run(g); break;
    case 4u: title_card_model_remove(g); break;
    default: break;
    }
}

ROUTINE(title_card_model_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: title_card_model_start_upload_a(g); break;
    case 2u: title_card_model_start_upload_b(g); break;
    case 4u: title_card_model_start_render(g); break;
    default: break;
    }
}

ROUTINE(title_card_model_start_upload_a) {
    play_sound_here(g, 0x5Cu);
    add_ram8(g, WRAM_LAYER_3_SCROLL_OFF, 1);
    for (uint32_t i = 0u; i < 9u; i++) {
        set_obj8(g, CARD_TURN_B + i, 0u);
    }
    g->y = 0xA6u;
    queue_uploads_long(g);
    set_ram16(g, WRAM_PALETTE + 2u, 0x7A00u);
    set_ram16(g, WRAM_PALETTE + 4u, 0x001Au);
    set_ram16(g, WRAM_PALETTE + 6u, 0x0140u);
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0100u));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y));
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(title_card_model_start_upload_b) {
    g->y = 0xA8u;
    queue_uploads_long(g);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(title_card_model_start_render) {
    queue_two_big_sprites(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(title_card_model_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x00u: title_card_model_show(g); break;
    case 0x02u: title_card_model_fly_in(g); break;
    case 0x04u: title_card_model_show_message(g); break;
    case 0x06u: title_card_model_spin_a(g); break;
    case 0x08u: title_card_model_wait(g); break;
    case 0x0Au: title_card_model_spin_b(g); break;
    case 0x0Cu: title_card_model_wait(g); break;
    case 0x0Eu: title_card_model_flash_begin(g); break;
    case 0x10u: title_card_model_flash_step(g); break;
    default: break;
    }
    queue_two_big_sprites(g);
    scroll_big_sprite_to_object(g);
}

ROUTINE(title_card_model_show) {
    set_ram8(g, WRAM_MAIN_LAYERS, 4u);
    set_obj8(g, CARD_TIMER, 0x80u);
    set_obj8(g, CARD_TIMER + 1u, 0u);
    next_phase(g);
}

ROUTINE(title_card_model_fly_in) {
    uint32_t height;
    add_obj16(g, OBJ_X, -1);
    height = obj8(g, OBJ_Y_SUB) | ((uint32_t)obj16(g, OBJ_Y) << 8);
    height += 0xC0u;
    set_obj8(g, OBJ_Y_SUB, (uint8_t)height);
    set_obj16(g, OBJ_Y, (uint16_t)(height >> 8));
    title_card_model_grow(g);
    add_obj16(g, CARD_TIMER, -1);
    if (obj16(g, CARD_TIMER) == 0u) {
        set_obj8(g, CARD_TIMER, 0x30u);
        next_phase(g);
    }
}

static bool timer_ran_out(Game *g) {
    add_obj8(g, CARD_TIMER, -1);
    return obj8(g, CARD_TIMER) == 0u;
}

ROUTINE(title_card_model_show_message) {
    if (timer_ran_out(g)) {
        next_phase(g);
        set_a8(g, 0x95u);
        start_message(g);
    }
}

ROUTINE(title_card_model_wait) {
    if (timer_ran_out(g)) {
        next_phase(g);
    }
}

static void finish_turn(Game *g) {
    if (g->z) {
        set_obj8(g, CARD_TIMER, 0x30u);
        next_phase(g);
    }
}

ROUTINE(title_card_model_spin_a) {
    title_card_model_turn_a(g);
    finish_turn(g);
}

ROUTINE(title_card_model_spin_b) {
    title_card_model_turn_b(g);
    finish_turn(g);
}

ROUTINE(title_card_model_flash_begin) {
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x94u);
    next_phase(g);
}

ROUTINE(title_card_model_flash_step) {
    add_ram8(g, WRAM_FIXED_RED, 1);
    add_ram8(g, WRAM_FIXED_GREEN, 1);
    add_ram8(g, WRAM_FIXED_BLUE, 1);
    if ((ram8(g, WRAM_FIXED_BLUE) & 0x1Fu) == 0x1Fu) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(title_card_model_remove) {
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    remove_object(g);
}

static void turn(Game *g, uint32_t angle) {
    g->a = (uint16_t)((obj16(g, angle) + CARD_TURN_STEP) & 0x7FFFu);
    set_obj16(g, angle, g->a);
    g->z = g->a == 0u;
}

ROUTINE(title_card_model_turn_a) {
    turn(g, CARD_TURN_A);
}

ROUTINE(title_card_model_turn_b) {
    turn(g, CARD_TURN_B);
}

ROUTINE(title_card_model_grow) {
    uint32_t scale = obj8(g, CARD_SCALE) | ((uint32_t)obj16(g, CARD_SCALE + 1u) << 8);
    scale += 0x100u;
    set_obj16(g, CARD_SCALE + 1u, (uint16_t)(scale >> 8));
    if (obj8(g, CARD_SCALE + 1u) > LARGEST_SCALE) {
        set_obj8(g, CARD_SCALE + 1u, LARGEST_SCALE);
    }
}
