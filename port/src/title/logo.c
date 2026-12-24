#include "common.h"

#define HDMA_ENABLE_REGISTER 0x420Cu
#define BG1_MAP_REGISTER 0x2107u
#define BG2_MAP_REGISTER 0x2108u
#define VRAM_MODE_REGISTER 0x2115u
#define VRAM_ADDRESS_LOW 0x2116u
#define VRAM_ADDRESS_HIGH 0x2117u
#define VRAM_DATA_LOW 0x2118u
#define VRAM_DATA_HIGH 0x2119u

#define LOGO_X_WINDOW 0x0A18u
#define LOGO_Y_WINDOW 0x0A19u
#define LOGO_SECOND_LAYER 0x0A20u
#define LOGO_LAYERS_FIRST 0x0A18u
#define LOGO_LAYERS_END 0x0A58u
#define TITLE_OBJECT 0x0D18u
#define TITLE_OBJECT_TYPE 0x0D22u
#define DEMO_NUMBER 0x1EFFC7u
#define DEMO_DATA_BUFFER 0x18406u
#define DEMO_STAGE_NUMBER 0x1840Bu
#define DEMO_DATA_BANK 0x0C0000u
#define SRAM_DEMO 0x700000u

#define LOGO_ACTIVE 0x00u
#define LOGO_INDEX 0x01u
#define LOGO_X_SUB 0x02u
#define LOGO_X 0x03u
#define LOGO_X_HIGH 0x04u
#define LOGO_Y_SUB 0x05u
#define LOGO_Y 0x06u
#define LOGO_Y_HIGH 0x07u
#define LOGO_STATE 0x08u
#define LOGO_Y_SPEED 0x09u
#define LOGO_X_SPEED 0x0Cu
#define LOGO_TIMER 0x0Fu
#define LOGO_PALETTE 0x10u
#define LOGO_FADE 0x11u
#define LOGO_REPEATS 0x13u

ROUTINE(clear_vram_tile_2000) {
    int word;
    nmi_off(g);
    screen_off(g);
    reg_write8(g, HDMA_ENABLE_REGISTER, 0u);
    reg_write8(g, VRAM_MODE_REGISTER, 0x80u);
    reg_write8(g, VRAM_ADDRESS_LOW, 0u);
    reg_write8(g, VRAM_ADDRESS_HIGH, 0x20u);
    for (word = 0; word < 0x20; word++) {
        reg_write8(g, VRAM_DATA_LOW, 0u);
        reg_write8(g, VRAM_DATA_HIGH, 0u);
    }
    set_ram8(g, WRAM_BRIGHTNESS, (uint8_t)(ram8(g, WRAM_BRIGHTNESS) & 0x7Fu));
    nmi_on(g);
}

ROUTINE(start_opening_hdma) {
    set_ram8(g, WRAM_HDMA_CHANNELS + 22u, 0x00u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 23u, 0x09u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 24u, 0x52u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 25u, 0x09u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 26u, 0x00u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 29u, 0x00u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 30u, 0x0Cu);
    set_ram8(g, WRAM_HDMA_CHANNELS + 31u, 0x62u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 32u, 0x09u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 33u, 0x00u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 36u, 0x03u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 37u, 0x11u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 38u, 0x72u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 39u, 0x09u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 40u, 0x00u);
    set_ram8(g, 0x0952u, 0x54u);
    set_ram8(g, 0x0954u, 0x54u);
    set_ram8(g, 0x0956u, 0x01u);
    set_ram8(g, 0x0958u, 0x00u);
    set_ram8(g, 0x0953u, 0x31u);
    set_ram8(g, 0x0955u, 0x31u);
    set_ram8(g, 0x0957u, 0x0Au);
    set_ram8(g, 0x0962u, 0x54u);
    set_ram8(g, 0x0964u, 0x54u);
    set_ram8(g, 0x0966u, 0x01u);
    set_ram8(g, 0x0968u, 0x00u);
    set_ram8(g, 0x0963u, 0x01u);
    set_ram8(g, 0x0965u, 0x01u);
    set_ram8(g, 0x0967u, 0x00u);
    set_ram8(g, 0x0972u, 0x54u);
    set_ram8(g, 0x0977u, 0x54u);
    set_ram8(g, 0x097Cu, 0x01u);
    set_ram8(g, 0x0981u, 0x00u);
    set_ram8(g, 0x097Du, 0x00u);
    set_ram8(g, 0x097Eu, 0x00u);
    set_ram8(g, 0x097Fu, 0x00u);
    set_ram8(g, 0x0980u, 0x00u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 21u, 0x01u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 28u, 0x01u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 35u, 0x01u);
    set_a8(g, 1u);
}

ROUTINE(opening_end) {
    set_obj8(g, SCREEN_STATE, 4u);
    set_obj8(g, SCENE_STATE, 0u);
    g->y = 2u;
    sound_fade_out(g);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    prepare_scene(g);
}

ROUTINE(run_title_logo) {
    g->x = obj8(g, SCENE_STATE);
    switch (g->x) {
    case 0u: title_logo_load(g); break;
    case 2u: title_logo_move(g); break;
    case 4u: title_logo_wait(g); break;
    default: break;
    }
}

ROUTINE(title_logo_load) {
    screen_off(g);
    set_obj8(g, SCENE_STATE, 2u);
    set_a8(g, 0x1Cu);
    sound_play_song(g);
    set_obj8(g, SCENE_TIMER, 0xFFu);
    load_graphics(g, 0x46u);
    load_palettes(g, 0xCCu);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x12u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x63u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0x02u);
    reg_write8(g, BG1_MAP_REGISTER, 0x52u);
    reg_write8(g, BG2_MAP_REGISTER, 0x5Au);
    set_ram16(g, WRAM_BG1_X, 0u);
    set_ram16(g, WRAM_BG2_X, 0u);
    set_ram16(g, WRAM_BG1_Y, 0x100u);
    set_ram16(g, WRAM_BG2_Y, 0x100u);
    g->a = 0x100u;
    reset_logo_scroll(g);
    set_a8(g, 1u);
    set_ram8(g, WRAM_PLAYER_X + 1u, 1u);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
    check_intro_skip(g);
    load_title_graphics(g);
    nmi_off(g);
    set_wireframe_tilemap_long(g);
    clear_wireframe_picture_long(g);
    nmi_on(g);
    screen_on(g);
}

ROUTINE(title_logo_move) {
    set_ram8(g, LOGO_Y_WINDOW, 0u);
    set_ram8(g, WRAM_PLAYER_SAVED_Y_SPEED, 1u);
    set_ram8(g, LOGO_X_WINDOW, 1u);
    set_ram8(g, WRAM_PLAYER_MAX_FALL_SPEED + 1u, 1u);
    set_ram8(g, LOGO_SECOND_LAYER, 0u);
    set_ram8(g, WRAM_PLAYER_FACING_WORD, 0u);
    do {
        move_logo_layers(g);
        copy_logo_scroll(g);
        check_intro_skip(g);
    } while ((ram8(g, LOGO_X_WINDOW) | ram8(g, WRAM_PLAYER_MAX_FALL_SPEED + 1u)) != 0u);
    clear_objects_long(g);
    set_ram8(g, TITLE_OBJECT, 1u);
    set_ram8(g, TITLE_OBJECT_TYPE, 0x6Cu);
    load_palettes(g, 0x02u);
    restart_title_state(g, 4u);
}

static void copy_demo_from_rom(Game *g) {
    uint32_t number;
    uint32_t source;
    uint32_t count;
    uint32_t i;
    set_a8(g, ram8(g, DEMO_NUMBER - 1u));
    number = (uint32_t)ram8(g, DEMO_NUMBER) * 2u;
    count = (uint32_t)rom16(g, TITLE_LOGO_WAIT_DATA_2 + number) + 1u;
    source = rom16(g, TITLE_LOGO_WAIT_DATA + number);
    for (i = 0u; i < count; i++) {
        set_ram8(g, DEMO_DATA_BUFFER + i, rom8(g, DEMO_DATA_BANK | ((source + i) & 0xFFFFu)));
    }
}

ROUTINE(title_logo_wait) {
    uint8_t next;
    for (;;) {
        uint8_t timer = (uint8_t)(obj8(g, SCENE_TIMER) - 1u);
        set_obj8(g, SCENE_TIMER, timer);
        if (timer == 0u) {
            break;
        }
        yield_task(g);
    }
    set_obj8(g, SCREEN_STATE, 6u);
    set_obj8(g, SCENE_STATE, 0u);
    sound_stop_all(g);
    fade_out(g);
    copy_demo_from_rom(g);
    next = (uint8_t)(ram8(g, DEMO_NUMBER) + 1u);
    set_ram8(g, DEMO_NUMBER, next < 3u ? next : 0u);
    load_demo_stage(g);
}

ROUTINE(load_demo_from_sram) {
    uint32_t i;
    for (i = 0u; i < 0x1C34u; i++) {
        set_ram8(g, DEMO_DATA_BUFFER + i, mem8(g, SRAM_DEMO | (6u + i)));
    }
    load_demo_stage(g);
}

ROUTINE(load_demo_stage) {
    uint8_t stage = ram8(g, DEMO_STAGE_NUMBER);
    set_ram8(g, WRAM_STAGE, stage);
    set_a8(g, (uint8_t)(stage * 2u + 4u));
    load_graphics(g, (uint8_t)(stage * 2u + 4u));
}

ROUTINE(move_logo_layers) {
    uint16_t page = g->dp;
    for (g->dp = LOGO_LAYERS_FIRST; g->dp != LOGO_LAYERS_END; g->dp = (uint16_t)(g->dp + 0x20u)) {
        if (obj8(g, LOGO_ACTIVE) != 0u) {
            uint8_t slot;
            run_logo_layer(g);
            slot = (uint8_t)(obj8(g, LOGO_INDEX) << 3);
            g->x = slot;
            set_ram8(g, WRAM_PLAYER_STATE + slot, obj8(g, LOGO_X));
            set_ram8(g, WRAM_PLAYER_SUB_STATE + slot, obj8(g, LOGO_X_HIGH));
            set_ram8(g, WRAM_PLAYER_X + slot, obj8(g, LOGO_Y));
            set_ram8(g, WRAM_PLAYER_X + 1u + slot, obj8(g, LOGO_Y_HIGH));
        }
    }
    g->a = LOGO_LAYERS_END;
    g->dp = page;
}

ROUTINE(run_logo_layer) {
    g->x = (uint8_t)(obj8(g, LOGO_INDEX) * 2u);
    if (g->x <= 2u) {
        logo_layer_run_state(g);
    }
}

ROUTINE(logo_layer_run_state) {
    g->x = (uint8_t)(obj8(g, LOGO_STATE) * 2u);
    switch (g->x) {
    case 0x00u: logo_layer_fade_start(g); break;
    case 0x02u:
    case 0x0Au: logo_layer_wait(g); break;
    case 0x04u:
    case 0x0Cu: logo_layer_move_start(g); break;
    case 0x06u: logo_layer_move(g); break;
    case 0x08u: logo_layer_fade_back(g); break;
    case 0x0Eu: logo_layer_repeat(g); break;
    default: break;
    }
}

static void next_layer_state(Game *g) {
    set_obj8(g, LOGO_STATE, (uint8_t)(obj8(g, LOGO_STATE) + 1u));
}

static void fade_layer(Game *g, uint8_t amount) {
    set_ram8(g, WRAM_FADE_PALETTE_INDEX, obj8(g, LOGO_PALETTE));
    set_a8(g, amount);
    g->y = 0x20u;
    fade_palette_long(g);
}

ROUTINE(logo_layer_fade_start) {
    set_logo_start(g);
    set_obj8(g, LOGO_REPEATS, 4u);
    g->x = obj8(g, LOGO_INDEX);
    set_obj8(g, LOGO_TIMER, rom8(g, LOGO_LAYER_FADE_START_DATA + g->x));
    set_obj8(g, LOGO_PALETTE, rom8(g, LOGO_LAYER_FADE_START_DATA_2 + g->x));
    set_a8(g, obj8(g, LOGO_INDEX));
    if ((uint8_t)g->a == 0u) {
        set_a8(g, 2u);
        g->y = 0x20u;
        save_fade_palette(g);
    }
    fade_layer(g, 0x1Fu);
    next_layer_state(g);
}

ROUTINE(logo_layer_wait) {
    set_obj8(g, LOGO_TIMER, (uint8_t)(obj8(g, LOGO_TIMER) - 1u));
    if (obj8(g, LOGO_TIMER) == 0u) {
        next_layer_state(g);
    }
}

ROUTINE(logo_layer_move_start) {
    set_obj8(g, LOGO_FADE, 0x1Fu);
    set_logo_start(g);
    set_obj8(g, LOGO_X_SUB, 0u);
    set_obj8(g, LOGO_Y_SUB, 0u);
    set_obj16(g, LOGO_X_SPEED, 0x03CFu);
    set_obj8(g, LOGO_X_SPEED + 2u, 0u);
    set_obj16(g, LOGO_Y_SPEED, 0xF983u);
    set_obj8(g, LOGO_Y_SPEED + 2u, 0xFFu);
    set_a8(g, 0xFFu);
    next_layer_state(g);
}

static uint32_t layer24(const Game *g, uint32_t field) {
    return obj16(g, field) | ((uint32_t)obj8(g, field + 2u) << 16);
}

static void add_layer24(Game *g, uint32_t field, uint32_t amount) {
    uint32_t sum = layer24(g, field) + amount;
    set_obj16(g, field, (uint16_t)sum);
    set_obj8(g, field + 2u, (uint8_t)(sum >> 16));
}

ROUTINE(logo_layer_move) {
    uint8_t fade;
    fade_layer(g, obj8(g, LOGO_FADE));
    fade = (uint8_t)(obj8(g, LOGO_FADE) - 2u);
    set_obj8(g, LOGO_FADE, (fade & 0x80u) != 0u ? 0u : fade);
    if ((obj8(g, LOGO_Y_SPEED + 2u) & 0x80u) != 0u) {
        add_layer24(g, LOGO_X_SUB, layer24(g, LOGO_X_SPEED));
        add_layer24(g, LOGO_Y_SUB, layer24(g, LOGO_Y_SPEED));
        add_layer24(g, LOGO_Y_SPEED, 0x50u);
        set_a8(g, obj8(g, LOGO_Y_SPEED + 2u));
        return;
    }
    set_obj8(g, LOGO_REPEATS, (uint8_t)(obj8(g, LOGO_REPEATS) - 1u));
    if (obj8(g, LOGO_REPEATS) != 0u) {
        next_layer_state(g);
    } else {
        set_obj8(g, LOGO_ACTIVE, 0u);
    }
}

ROUTINE(logo_layer_fade_back) {
    fade_layer(g, obj8(g, LOGO_FADE));
    set_obj8(g, LOGO_FADE, (uint8_t)(obj8(g, LOGO_FADE) + 3u));
    set_a8(g, obj8(g, LOGO_FADE));
    if (obj8(g, LOGO_FADE) >= 0x20u) {
        set_a8(g, 2u);
        set_obj8(g, LOGO_STATE, 2u);
    }
}

ROUTINE(logo_layer_repeat) {
    set_a8(g, 3u);
    set_obj8(g, LOGO_STATE, 3u);
}

ROUTINE(reset_logo_scroll_long) {
    reset_logo_scroll(g);
}

ROUTINE(reset_logo_scroll) {
    static const uint32_t cleared[] = {
        WRAM_PLAYER_ACTIVE, WRAM_PLAYER_SUB_STATE, WRAM_PLAYER_X_SUB, WRAM_PLAYER_X + 1u,
        WRAM_PLAYER_Y, 0x09E2u, 0x09E4u, WRAM_PLAYER_VISIBLE, 0x09E8u, WRAM_PLAYER_LAYER,
        WRAM_PLAYER_ANIM_STEP, WRAM_PLAYER_SPRITE_SET,
    };
    unsigned i;
    for (i = 0u; i < sizeof cleared / sizeof cleared[0]; i++) {
        set_ram16(g, cleared[i], 0u);
    }
}

ROUTINE(set_logo_start) {
    set_obj16(g, LOGO_X, 0xFFB1u);
    set_obj16(g, LOGO_Y, 0x0047u);
    g->a = 0x0047u;
}

ROUTINE(copy_logo_scroll_long) {
    copy_logo_scroll(g);
}

ROUTINE(copy_logo_scroll) {
    set_ram16(g, WRAM_BG1_X, ram16(g, WRAM_PLAYER_STATE));
    set_ram16(g, WRAM_BG1_Y, ram16(g, WRAM_PLAYER_X));
    set_ram16(g, WRAM_BG2_X, ram16(g, WRAM_PLAYER_Y + 1u));
    set_ram16(g, WRAM_BG2_Y, ram16(g, 0x09E5u));
    set_ram16(g, WRAM_BG3_X, ram16(g, WRAM_PLAYER_ATTR));
    g->a = ram16(g, WRAM_PLAYER_ANIM_STEP + 1u);
    set_ram16(g, WRAM_BG3_Y, g->a);
}
