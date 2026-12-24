#include "helpers.h"

#define LOGO_SCALE_X 0x33u
#define LOGO_SCALE_Y 0x35u
#define LOGO_PICTURE 0x37u
#define LOGO_TURNING_BACK 0x38u
#define LOGO_TURN_FRAME 0x39u
#define LOGO_DONE_TIMER 0x3Bu
#define LOGO_DONE_FLAG 0x0D54u
#define LOGO_END_X 0xDCu
#define CX4_DMA 0x7F40u
#define CX4_PARAMS 0x7F80u

ROUTINE(update_title_logo) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: title_logo_start(g); break;
    case 2u: title_logo_slide_in(g); break;
    case 4u: title_logo_hold(g); break;
    default: break;
    }
}

ROUTINE(title_logo_start) {
    set_obj8(g, OBJ_SPRITE_SET, 1u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_ATTR, 0x31u);
    set_obj16(g, OBJ_X, 0xFFE4u);
    set_obj16(g, OBJ_Y, 0x004Fu);
    set_obj16(g, LOGO_SCALE_X, 0x1000u);
    set_obj16(g, LOGO_SCALE_Y, 0x1000u);
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj8(g, LOGO_PICTURE, 0u);
        set_obj8(g, LOGO_TURNING_BACK, 0u);
        set_obj8(g, LOGO_TURN_FRAME, 0u);
        set_obj8(g, OBJ_STATE, 2u);
        return;
    }
    set_obj8(g, OBJ_X, LOGO_END_X);
    set_obj8(g, OBJ_X + 1u, 0u);
    set_obj8(g, LOGO_DONE_TIMER, 4u);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(title_logo_slide_in) {
    title_logo_render(g);
    title_logo_turn(g);
    add_obj16(g, OBJ_X, 5);
    if ((obj8(g, OBJ_X + 1u) & 0x80u) || obj8(g, OBJ_X) <= LOGO_END_X) {
        return;
    }
    set_obj8(g, OBJ_X, LOGO_END_X);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, LOGO_SCALE_X, 0u);
    set_obj8(g, LOGO_SCALE_X + 1u, 0x10u);
    set_obj8(g, LOGO_DONE_TIMER, 4u);
    set_ram16(g, WRAM_BG3_X, 0u);
    set_ram16(g, WRAM_BG3_Y, 0u);
    set_a8(g, 4u);
    g->y = 0x12u;
    load_palette_set(g);
    g->y = 0x2Eu;
    load_palette_set(g);
    set_ram8(g, WRAM_BG3_MAP, 0x38u);
    set_ram8(g, WRAM_BG34_TILES, 3u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
}

ROUTINE(title_logo_hold) {
    title_logo_render(g);
    draw_on_screen(g);
    if (obj8(g, LOGO_DONE_TIMER) != 0u) {
        add_obj8(g, LOGO_DONE_TIMER, -1);
        if (obj8(g, LOGO_DONE_TIMER) == 0u) {
            add_ram8(g, LOGO_DONE_FLAG, 1);
        }
    }
}

ROUTINE(title_logo_turn) {
    if (obj8(g, LOGO_PICTURE) != 0u) {
        return;
    }
    g->x = (uint8_t)(obj8(g, LOGO_TURNING_BACK) * 2u);
    switch (g->x) {
    case 0u: title_logo_turn_forward(g); break;
    case 2u: title_logo_turn_back(g); break;
    default: break;
    }
}

ROUTINE(title_logo_turn_forward) {
    g->x = obj8(g, LOGO_TURN_FRAME);
    set_obj8(g, LOGO_SCALE_X + 1u, rom8(g, TITLE_LOGO_TURN_FORWARD_DATA + g->x));
    add_obj8(g, LOGO_TURN_FRAME, 1);
    if (rom8(g, TITLE_LOGO_TURN_FORWARD_DATA_2 + g->x) == 0xFFu) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        add_obj8(g, LOGO_TURNING_BACK, 1);
        add_obj8(g, LOGO_TURN_FRAME, -2);
    }
}

ROUTINE(title_logo_turn_back) {
    g->x = obj8(g, LOGO_TURN_FRAME);
    set_obj8(g, LOGO_SCALE_X + 1u, rom8(g, TITLE_LOGO_TURN_FORWARD_DATA + g->x));
    add_obj8(g, LOGO_TURN_FRAME, -1);
    if (obj8(g, LOGO_TURN_FRAME) & 0x80u) {
        set_obj8(g, LOGO_TURNING_BACK, 0u);
        set_obj8(g, LOGO_TURN_FRAME, 1u);
    }
}

ROUTINE(title_logo_load_picture) {
    reg_write8(g, CX4_DMA, (uint8_t)TITLE_LOGO_LOAD_PICTURE_DATA);
    reg_write8(g, CX4_DMA + 1u, high_byte(TITLE_LOGO_LOAD_PICTURE_DATA));
    reg_write8(g, CX4_DMA + 2u, 0x28u);
    reg_write8(g, CX4_DMA + 3u, 0u);
    reg_write8(g, CX4_DMA + 4u, 6u);
    reg_write8(g, CX4_DMA + 5u, 0u);
    reg_write8(g, CX4_DMA + 6u, 0x66u);
    set_a8(g, 0u);
    cx4_start_dma(g);
}

static void put(Game *g, uint32_t offset, uint8_t value) {
    reg_write8(g, CX4_PARAMS + offset, value);
}

static void put_long(Game *g, uint32_t offset, uint16_t value) {
    put(g, offset, (uint8_t)value);
    put(g, offset + 1u, high_byte(value));
    put(g, offset + 2u, 0u);
}

ROUTINE(title_logo_render) {
    title_logo_load_picture(g);
    put(g, 0x00u, 0u);
    put(g, 0x01u, 0u);
    put(g, 0x02u, 0u);
    put_long(g, 0x03u, 0x0018u);
    put_long(g, 0x06u, 0x0020u);
    put_long(g, 0x09u, 0x0030u);
    put_long(g, 0x0Cu, 0x0040u);
    put_long(g, 0x0Fu, obj16(g, LOGO_SCALE_X));
    put_long(g, 0x12u, obj16(g, LOGO_SCALE_Y));
    put(g, 0x15u, 0u);
    put(g, 0x17u, 0u);
    put(g, 0x16u, 0x20u);
    g->x = obj8(g, LOGO_PICTURE);
    put(g, 0x15u, rom8(g, TITLE_LOGO_RENDER_DATA + g->x));
    set_a8(g, 3u);
    g->x = 1u;
    g->y = 0u;
    cx4_load_and_run(g);
    set_a8(g, (uint8_t)(obj8(g, LOGO_PICTURE) + 6u));
    copy_cx4_picture(g);
    add_obj8(g, LOGO_PICTURE, 1);
    set_obj8(g, LOGO_PICTURE, obj8(g, LOGO_PICTURE) & 1u);
    if (obj8(g, LOGO_PICTURE) == 0u) {
        g->x = 0x10u;
        load_boss_tiles(g);
    }
    draw_on_screen(g);
}
