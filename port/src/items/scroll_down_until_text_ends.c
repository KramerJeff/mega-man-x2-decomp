#include "common.h"

ROUTINE(update_scroll_down_until_text_ends) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
    }
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_ram8(g, WRAM_STAGE_END, 0x80u);
    }
    uint16_t camera = ram16(g, WRAM_CAMERA_Y);
    set_ram16(g, WRAM_CAMERA_LAST_Y, camera);
    set_ram16(g, WRAM_CAMERA_Y, (uint16_t)(camera + 1u));
}
