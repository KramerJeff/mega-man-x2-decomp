#include "helpers.h"

#define FIRST_X 0x0000u
#define FIRST_Y 0x0002u
#define SECOND_X 0x0004u
#define SECOND_Y 0x0006u
#define DISTANCE 0x0000u

static uint16_t gap(uint16_t a, uint16_t b) {
    uint16_t between = (uint16_t)(a - b);
    return between < 0x8000u ? between : (uint16_t)-between;
}

ROUTINE(estimate_distance) {
    uint16_t across = gap(ram16(g, FIRST_X), ram16(g, SECOND_X));
    uint16_t down = gap(ram16(g, FIRST_Y), ram16(g, SECOND_Y));
    bool is_wide = (int16_t)(uint16_t)(down - across) < 0;
    uint16_t far = is_wide ? across : down;
    uint16_t near = is_wide ? down : across;
    uint32_t halvings = 0u;
    uint16_t square;
    uint16_t target;
    for (; far > 0xFFu; halvings++) {
        far >>= 1;
        near >>= 1;
    }
    square = (uint16_t)(far * far);
    target = (uint16_t)(square + (near & 0xFFu) * (near & 0xFFu));
    do {
        uint32_t sum = (uint32_t)square + far;
        square = (uint16_t)(sum + far + (sum >> 16) + 1u);
        far++;
    } while (square < target);
    set_ram16(g, DISTANCE, (uint16_t)((uint32_t)(far - 1u) << halvings));
}

ROUTINE(square_root) {
    uint16_t left = g->a;
    uint16_t root = 0u;
    while (left >= 2u * root) {
        left = (uint16_t)(left - 2u * root);
        root++;
    }
    set_obj16(g, DISTANCE, root);
}

ROUTINE(unused_return_ccf1) {
    (void)g;
}
