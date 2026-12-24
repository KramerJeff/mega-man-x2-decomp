#include "common.h"

ROUTINE(update_tipping_beam_piece) {
    if (obj8(g, OBJ_STATE) == 0u) {
        set_tipping_beam_look(g);
        add_obj8(g, OBJ_STATE, 2);
        return;
    }
    draw_on_screen(g);
}
