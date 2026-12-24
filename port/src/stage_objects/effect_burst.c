#include "common.h"

#define BURSTS_LEFT OBJ_PARAM
#define BURST_HEIGHT OBJ_STEP

static uint8_t signed_half(uint8_t value) {
    uint8_t half = value >> 1;
    return (value & 1u) ? (uint8_t)(0u - half) : half;
}

ROUTINE(update_effect_burst) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        if (ram8(g, WRAM_CHECKPOINT) != 0u) {
            remove_object(g);
            return;
        }
        set_obj8(g, BURSTS_LEFT, 0x0Au);
        set_obj8(g, BURST_HEIGHT, 0u);
    }
    for (g->y = 3u; g->y != 0u; g->y = (g->y - 1u) & 0xFFu) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t slot = g->x;
        count_slot(g, slot, 0x03u);
        set_slot8(g, slot, OBJ_PARAM, (uint8_t)((random8(g) & 0x3Fu) + 0x10u));
        set_slot8(g, slot, 0x1Cu, random8(g) & 0x7Fu);
        set_slot8(g, slot, 0x1Du, 0u);
        set_slot8(g, slot, 8u, (uint8_t)(signed_half(random8(g) & 0x1Fu) + obj8(g, BURST_HEIGHT)));
        set_slot8(g, slot, 9u, 2u);
        random(g);
        uint16_t spread = g->a & 0x3Fu;
        uint16_t half = spread >> 1;
        if (spread & 1u) {
            half = (uint16_t)(0u - half);
        }
        set_slot16(g, slot, 5u, (uint16_t)(half + 0x80u));
    }
    narrow_index(g);
    add_obj8(g, BURSTS_LEFT, -1);
    if (obj8(g, BURSTS_LEFT) == 0u) {
        play_sound_centred(g, 0x2Fu);
        remove_object(g);
        return;
    }
    if (obj8(g, BURSTS_LEFT) & 1u) {
        add_obj8(g, BURST_HEIGHT, 6);
    }
}
