#include "common.h"

ROUTINE(update_scroll_right_until_text_ends) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_ram8(g, WRAM_STAGE_END, 0x80u);
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x03u) == 0u) {
        uint16_t camera = ram16(g, WRAM_CAMERA_X);
        set_ram16(g, WRAM_CAMERA_LAST_X, camera);
        set_ram16(g, WRAM_CAMERA_X, (uint16_t)(camera + 1u));
    }
}
