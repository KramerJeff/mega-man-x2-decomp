#include "hardware.h"

#define FRAME_PASSED 0x09CFu
#define NMI_FORCED_MODE 0x09D5u
#define SPRITE_COUNT 0x1E18u
#define SPRITES_IN_RAM 0x1F6Au
#define CX4_SPRITES 0x6000u
#define RAM_SPRITES 0xC040u
#define RAM_SPRITES_BANK 0x7Fu
#define SPRITE_BYTES 0x220u
#define SPRITE_PORT 0x04u
#define SPRITE_PALETTE_PART 0x0420u
#define SPRITE_PALETTE_COLOUR 0x90u
#define SPRITE_PALETTE_BYTES 0x60u
#define LAYER_3_SCROLL 0x0992u
#define LAYER_3_FIRST 0x0973u
#define LAYER_3_SECOND 0x0978u
#define HDMA_CHANNELS 7u
#define HDMA_RECORD 7u
#define WAVE_NEXT 0x0952u
#define WAVE_NOW 0x0902u
#define WAVE_BYTES 0x50u
#define FILL_TILE 0x25DCu
#define FILL_TWO_BYTES 0x1809u
#define WORK_RAM_BANK 0x7Eu
#define ACROSS 0x80u
#define BIG_UPLOAD_FROM 0x6300u
#define BIG_UPLOAD_BYTES 0x0900u
#define FRAME_FROM 0xB000u
#define FRAME_VRAM 0x6000u
#define FRAME_BYTES 0x2800u
#define SCREEN_OFF 0x80u
#define IN_HBLANK 0x40u
#define READING_PADS 0x01u
#define NOT_A_PAD 0x000Fu
#define SOUND_PLACE 0x1Eu

ROUTINE(nmi_handler) {
    Game before = *g;
    g->dp = 0u;
    g->db = 6u;
    set_ram8(g, SPRITE_COUNT, 0u);
    add_ram8(g, FRAME_PASSED, 1);
    reg_read8(g, RDNMI);
    reg_write8(g, NMITIMEN, PAD_READ_ON);
    reg_write8(g, INIDISP, SCREEN_OFF);
    nmi_dispatch(g);
    if ((ram8(g, WRAM_FRAME_DONE) | ram8(g, WRAM_NMI_SKIP)) == 0u) {
        nmi_send_sound(g);
    }
    set_ram8(g, WRAM_FRAME_DONE, 0xFFu);
    set_ram8(g, WRAM_NMI_SKIP, 0u);
    read_joypads(g);
    *g = before;
}

static void upload_sprites(Game *g) {
    bool is_in_ram = ram16(g, SPRITES_IN_RAM) != 0u;
    reg_write8(g, DMAP0, 0u);
    reg_write8(g, A1B0, 0u);
    reg_write8(g, OAMADDL, 0u);
    reg_write8(g, OAMADDH, 0u);
    reg_write8(g, BBAD0, SPRITE_PORT);
    reg_write16(g, DAS0L, SPRITE_BYTES);
    reg_write16(g, A1T0L, is_in_ram ? RAM_SPRITES : CX4_SPRITES);
    reg_write8(g, A1B0, is_in_ram ? RAM_SPRITES_BANK : 0u);
    start_dma(g);
    reg_write8(g, A1B0, 0u);
}

static void upload_colours(Game *g, uint8_t first, uint16_t from, uint16_t size) {
    reg_write8(g, CGADD, first);
    reg_write8(g, BBAD0, COLOUR_PORT);
    reg_write16(g, A1T0L, from);
    reg_write16(g, DAS0L, size);
    start_dma(g);
}

static void upload_dirty_palettes(Game *g) {
    if (obj8(g, WRAM_PALETTE_DIRTY) != 0u) {
        upload_colours(g, 0u, WRAM_PALETTE, 0x200u);
        set_obj8(g, WRAM_PALETTE_DIRTY, 0u);
        set_obj8(g, WRAM_SPRITE_PALETTE_DIRTY, 0u);
    }
    if (obj8(g, WRAM_SPRITE_PALETTE_DIRTY) != 0u) {
        upload_colours(g, SPRITE_PALETTE_COLOUR, SPRITE_PALETTE_PART, SPRITE_PALETTE_BYTES);
        set_obj8(g, WRAM_SPRITE_PALETTE_DIRTY, 0u);
    }
}

static void write_scrolls(Game *g) {
    for (uint32_t i = 0u; i < 6u; i++) {
        reg_write8(g, BG1HOFS + i, obj8(g, WRAM_BG1_X + i * 2u));
        reg_write8(g, BG1HOFS + i, obj8(g, WRAM_BG1_X + i * 2u + 1u));
    }
}

static void write_display_registers(Game *g) {
    reg_write8(g, BGMODE, obj8(g, WRAM_BG_MODE));
    reg_write8(g, CGWSEL, obj8(g, WRAM_COLOUR_SELECT));
    reg_write8(g, CGADSUB, obj8(g, WRAM_COLOUR_MATH));
    reg_write8(g, W12SEL, obj8(g, WRAM_WINDOW_BG12));
    reg_write8(g, W34SEL, obj8(g, WRAM_WINDOW_BG34));
    reg_write8(g, WOBJSEL, obj8(g, WRAM_WINDOW_OBJ));
    reg_write8(g, COLDATA, obj8(g, WRAM_FIXED_RED) | 0x20u);
    reg_write8(g, COLDATA, obj8(g, WRAM_FIXED_GREEN) | 0x40u);
    reg_write8(g, COLDATA, obj8(g, WRAM_FIXED_BLUE) | 0x80u);
    reg_write8(g, BG3SC, obj8(g, WRAM_BG3_MAP));
    reg_write8(g, BG34NBA, obj8(g, WRAM_BG34_TILES));
    reg_write8(g, MOSAIC, ram8(g, WRAM_MOSAIC));
}

static void set_layer_3_scroll(Game *g) {
    if (ram8(g, WRAM_LAYER_3_SCROLL_OFF) != 0u) {
        copy_ram(g, LAYER_3_FIRST, LAYER_3_SCROLL, 4u);
        copy_ram(g, LAYER_3_SECOND, LAYER_3_SCROLL, 4u);
    }
}

static void set_hdma_channel(Game *g, uint32_t channel, uint32_t record) {
    uint32_t registers = DMAP0 + channel * 0x10u;
    for (uint32_t i = 0u; i < 5u; i++) {
        reg_write8(g, registers + i, ram8(g, record + 1u + i));
    }
    reg_write8(g, registers + 7u, ram8(g, record + 6u));
}

static void set_hdma_channels(Game *g) {
    uint8_t enabled = 0u;
    for (uint32_t i = 0u; i < HDMA_CHANNELS; i++) {
        uint32_t record = WRAM_HDMA_CHANNELS + i * HDMA_RECORD;
        uint32_t channel = HDMA_CHANNELS - i;
        if (ram8(g, record) != 0u) {
            set_hdma_channel(g, channel, record);
            enabled |= (uint8_t)(1u << channel);
        }
    }
    set_obj8(g, WRAM_HDMA_ENABLE, enabled);
}

ROUTINE(nmi_upload_oam_palette) {
    upload_sprites(g);
    upload_dirty_palettes(g);
    reg_write8(g, HDMAEN, 0u);
    write_scrolls(g);
    write_display_registers(g);
    set_layer_3_scroll(g);
    set_hdma_channels(g);
}

static void hang(Game *g) {
    for (;;) {
        wait_a_little(g);
    }
}

static void fill_tilemaps(Game *g) {
    static const struct {
        uint16_t vram;
        uint16_t size;
    } AREAS[] = {{0x5000u, 0x1000u}, {0x5800u, 0x1000u}, {0x0800u, 0x1000u}, {0x6000u, 0x0400u}, {0x5A60u, 0x0300u}, {0x5E60u, 0x0300u}};
    uint8_t dirty = obj8(g, WRAM_TILEMAP_DIRTY);
    if (dirty == 0u) {
        return;
    }
    reg_write8(g, VMAIN, ACROSS);
    reg_write16(g, DMAP0, FILL_TWO_BYTES);
    reg_write16(g, A1T0L, FILL_TILE);
    reg_write8(g, A1B0, WORK_RAM_BANK);
    for (uint32_t i = 0u; i < sizeof(AREAS) / sizeof(AREAS[0]); i++) {
        if ((dirty >> i & 1u) != 0u) {
            reg_write16(g, VMADDL, AREAS[i].vram);
            reg_write16(g, DAS0L, AREAS[i].size);
            start_dma(g);
        }
    }
    set_obj8(g, WRAM_TILEMAP_DIRTY, dirty >> 6);
}

static void send_vram_queue(Game *g) {
    uint32_t at = 0u;
    if (obj8(g, WRAM_VRAM_QUEUE_SIZE) == 0u) {
        return;
    }
    reg_write8(g, BBAD0, TILE_PORT);
    reg_write8(g, DMAP0, 1u);
    do {
        uint32_t entry = WRAM_VRAM_QUEUE + at;
        reg_write8(g, VMAIN, ram8(g, entry));
        reg_write16(g, VMADDL, ram16(g, entry + 1u));
        reg_write16(g, DAS0L, ram16(g, entry + 3u));
        reg_write16(g, A1T0L, ram16(g, entry + 5u));
        reg_write8(g, A1B0, ram8(g, entry + 7u));
        start_dma(g);
        at += 8u;
        if (at > 0xFFu) {
            hang(g);
        }
    } while (at != obj8(g, WRAM_VRAM_QUEUE_SIZE));
    set_obj8(g, WRAM_VRAM_QUEUE_SIZE, 0u);
    set_ram8(g, WRAM_VRAM_QUEUE_LOAD, 0u);
}

static void send_tilemap_queue(Game *g) {
    uint32_t at = 0u;
    bool is_past_end = false;
    if (obj8(g, WRAM_TILEMAP_QUEUE_SIZE) == 0u) {
        return;
    }
    reg_write8(g, DMAP0, 1u);
    reg_write8(g, BBAD0, TILE_PORT);
    do {
        uint32_t entry = WRAM_TILEMAP_QUEUE + at;
        uint8_t size = ram8(g, entry + 3u);
        uint8_t data = (uint8_t)(at + 4u);
        reg_write8(g, VMAIN, ram8(g, entry));
        reg_write8(g, VMADDL, ram8(g, entry + 1u));
        reg_write8(g, VMADDH, ram8(g, entry + 2u));
        reg_write8(g, DAS0L, size);
        reg_write8(g, DAS0H, 0u);
        reg_write8(g, A1T0L, data);
        reg_write8(g, A1T0H, high_byte(WRAM_TILEMAP_QUEUE));
        reg_write8(g, A1B0, 0u);
        start_dma(g);
        at = (uint32_t)data + ram8(g, WRAM_TILEMAP_QUEUE - 1u + data) + (is_past_end ? 1u : 0u);
        if (at > 0xFFu) {
            hang(g);
        }
        is_past_end = at > obj8(g, WRAM_TILEMAP_QUEUE_SIZE);
    } while (at != obj8(g, WRAM_TILEMAP_QUEUE_SIZE));
    set_obj8(g, WRAM_TILEMAP_QUEUE_SIZE, 0u);
}

ROUTINE(nmi_upload_vram) {
    fill_tilemaps(g);
    nmi_unused_hook(g);
    send_vram_queue(g);
    send_tilemap_queue(g);
    nmi_upload_long_queue(g);
}

ROUTINE(reset_mode7_scale) {
    reg_write8(g, M7A, 0u);
    reg_write8(g, M7A, 1u);
    reg_write8(g, M7B, 0u);
    reg_write8(g, M7B, 1u);
}

ROUTINE(nmi_dispatch) {
    uint8_t mode = 4u;
    if (ram8(g, NMI_FORCED_MODE) == 0u) {
        reg_write8(g, NMITIMEN, obj8(g, WRAM_NMITIMEN));
        mode = ram8(g, WRAM_NMI_MODE);
    }
    switch (mode) {
    case 0u: nmi_mode_normal(g); break;
    case 2u: nmi_mode_same_as_normal(g); break;
    case 4u: nmi_mode_split(g); break;
    default: break;
    }
}

ROUTINE(nmi_mode_normal) {
    set_ram8(g, WRAM_IRQ_SPLIT, 0u);
    reg_write8(g, HTIMEL, 0x60u);
    reg_write8(g, VTIMEL, 0x60u);
    nmi_mode_same_as_normal(g);
}

ROUTINE(nmi_mode_same_as_normal) {
    if ((ram8(g, WRAM_FRAME_DONE) | ram8(g, WRAM_NMI_SKIP)) == 0u) {
        nmi_upload_oam_palette(g);
        nmi_upload_vram(g);
        nmi_upload_big(g);
        reg_write8(g, HDMAEN, obj8(g, WRAM_HDMA_ENABLE));
        if (obj8(g, WRAM_HDMA_ENABLE) != 0u) {
            copy_ram(g, WAVE_NOW, WAVE_NEXT, WAVE_BYTES);
            g->db = 0u;
        }
    }
    reg_write8(g, INIDISP, obj8(g, WRAM_BRIGHTNESS));
    reg_write8(g, TM, obj8(g, WRAM_MAIN_LAYERS));
    reg_write8(g, TS, obj8(g, WRAM_SUB_LAYERS));
}

ROUTINE(nmi_mode_split) {
    nmi_upload_oam_palette(g);
    nmi_upload_vram(g);
    reg_write8(g, NMITIMEN, 0xB1u);
    reg_write8(g, INIDISP, 0x0Fu);
    reg_write8(g, TM, 4u);
    set_ram8(g, WRAM_IRQ_SPLIT, 0x80u);
    reg_write8(g, HTIMEL, 0x88u);
    reg_write8(g, VTIMEL, 0x47u);
    for (uint32_t i = 0u; i < 6u; i++) {
        reg_write8(g, BG1HOFS + i, 0u);
        reg_write8(g, BG1HOFS + i, 0u);
    }
}

ROUTINE(nmi_upload_big) {
    if (ram8(g, WRAM_BIG_UPLOAD) == 0u) {
        return;
    }
    set_ram8(g, WRAM_BIG_UPLOAD, 0u);
    reg_write8(g, VMAIN, ACROSS);
    reg_write16(g, VMADDL, ram16(g, WRAM_BIG_UPLOAD_VRAM));
    reg_write8(g, DMAP0, 1u);
    reg_write8(g, BBAD0, TILE_PORT);
    reg_write16(g, A1T0L, BIG_UPLOAD_FROM);
    reg_write8(g, A1B0, 0u);
    reg_write16(g, DAS0L, BIG_UPLOAD_BYTES);
    start_dma(g);
}

ROUTINE(irq_idle) {
    hang(g);
}

ROUTINE(nmi_send_sound) {
    uint8_t at = ram8(g, WRAM_SOUND_QUEUE_START);
    uint8_t counter = ram8(g, WRAM_SOUND_COUNTER);
    uint8_t command;
    uint8_t value;
    if (at == ram8(g, WRAM_SOUND_QUEUE_END) || reg_read8(g, APUIO2) != counter) {
        return;
    }
    set_ram8(g, WRAM_SOUND_COUNTER, (uint8_t)(counter + 1u));
    value = ram8(g, WRAM_SOUND_QUEUE + 1u + at);
    command = ram8(g, WRAM_SOUND_QUEUE + at);
    reg_write8(g, APUIO1, value);
    if (command >= 0xF0u) {
        reg_write8(g, APUIO2, 0u);
        reg_write8(g, APUIO3, command < 0xFEu ? value : 2u);
    }
    reg_write8(g, APUIO0, command);
    set_ram8(g, WRAM_SOUND_QUEUE_START, (at + 2u) & SOUND_PLACE);
}

ROUTINE(nmi_upload_long_queue) {
    uint32_t at = 0u;
    if (obj16(g, WRAM_VRAM_LONG_QUEUE_SIZE) == 0u) {
        return;
    }
    reg_write8(g, DMAP0, 1u);
    reg_write8(g, BBAD0, TILE_PORT);
    do {
        uint32_t entry = WRAM_VRAM_LONG_QUEUE + at;
        uint8_t size = ram8(g, entry + 3u);
        reg_write8(g, VMAIN, ram8(g, entry));
        reg_write16(g, VMADDL, ram16(g, entry + 1u));
        reg_write16(g, DAS0L, size);
        reg_write16(g, A1T0L, (uint16_t)(entry + 4u));
        reg_write8(g, A1B0, WORK_RAM_BANK);
        start_dma(g);
        at += 4u + size;
        if (at >= 0x800u) {
            hang(g);
        }
    } while (at != obj16(g, WRAM_VRAM_LONG_QUEUE_SIZE));
    set_obj16(g, WRAM_VRAM_LONG_QUEUE_SIZE, 0u);
}

static void wait_for_hblank(Game *g) {
    while ((reg_read8(g, HVBJOY) & IN_HBLANK) == 0u) {
        wait_a_little(g);
    }
}

static void draw_split_bottom(Game *g) {
    reg_write8(g, INIDISP, SCREEN_OFF);
    reg_write8(g, TM, obj8(g, WRAM_MAIN_LAYERS));
    reg_write8(g, TS, obj8(g, WRAM_SUB_LAYERS));
    reg_write8(g, BGMODE, obj8(g, WRAM_BG_MODE));
    reg_write8(g, COLDATA, obj8(g, WRAM_FIXED_RED));
    reg_write8(g, BG3SC, obj8(g, WRAM_BG3_MAP));
    reg_write8(g, BG34NBA, obj8(g, WRAM_BG34_TILES));
    read_joypads(g);
    irq_upload_frame(g);
    irq_upload_palette(g);
    irq_set_scroll(g);
}

ROUTINE(irq_split_screen) {
    Game before = *g;
    bool is_bottom = (ram8(g, WRAM_IRQ_HALF) & 1u) != 0u;
    g->dp = 0u;
    g->db = 6u;
    reg_read8(g, TIMEUP);
    wait_for_hblank(g);
    if (is_bottom) {
        draw_split_bottom(g);
    } else {
        reg_write8(g, INIDISP, obj8(g, WRAM_BRIGHTNESS));
        add_ram8(g, WRAM_FRAME_DONE, 1);
    }
    reg_write8(g, HTIMEL, 0x80u);
    reg_write8(g, HTIMEH, 0u);
    add_ram8(g, WRAM_IRQ_HALF, 1);
    reg_write8(g, VTIMEL, (ram8(g, WRAM_IRQ_HALF) & 1u) != 0u ? 0xBEu : 0x0Eu);
    reg_write8(g, VTIMEH, 0u);
    *g = before;
}

ROUTINE(irq_upload_palette) {
    if (obj8(g, WRAM_PALETTE_DIRTY) == 0u) {
        return;
    }
    reg_write8(g, DMAP0, 0u);
    reg_write8(g, A1B0, 0u);
    upload_colours(g, 0u, WRAM_PALETTE, 0x200u);
    set_obj8(g, WRAM_PALETTE_DIRTY, 0u);
}

ROUTINE(irq_set_scroll) {
    write_scrolls(g);
}

ROUTINE(irq_upload_frame) {
    if (ram8(g, WRAM_SURFACE_UPLOAD) == 0u) {
        return;
    }
    set_ram8(g, WRAM_SURFACE_UPLOAD, 0u);
    reg_write8(g, VMAIN, 0x84u);
    reg_write16(g, VMADDL, FRAME_VRAM);
    reg_write8(g, DMAP0, 1u);
    reg_write8(g, BBAD0, TILE_PORT);
    reg_write16(g, A1T0L, FRAME_FROM);
    reg_write8(g, A1B0, WORK_RAM_BANK);
    reg_write16(g, DAS0L, FRAME_BYTES);
    start_dma(g);
}

ROUTINE(nmi_unused_hook) {
    (void)g;
}

static void read_pad(Game *g, uint32_t port, uint32_t held, uint32_t last, uint32_t pressed) {
    uint16_t before = obj16(g, held);
    uint16_t now = reg_read16(g, port);
    if ((now & NOT_A_PAD) != 0u) {
        now = 0u;
    }
    set_obj16(g, last, before);
    set_obj16(g, held, now);
    set_obj16(g, pressed, (now ^ before) & now);
}

ROUTINE(read_joypads) {
    while ((reg_read8(g, HVBJOY) & READING_PADS) != 0u) {
        wait_a_little(g);
    }
    if (ram8(g, WRAM_PAD1_OFF) == 0u) {
        read_pad(g, JOY1L, WRAM_PAD1_HELD, WRAM_PAD1_LAST, WRAM_PAD1_PRESSED);
    }
    read_pad(g, JOY2L, WRAM_PAD2_HELD, WRAM_PAD2_LAST, WRAM_PAD2_PRESSED);
}
