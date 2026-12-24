#include "common.h"

ROUTINE(parallax_split_always_run) {
    parallax_split_swap_table(g);
    parallax_split_build_table(g);
    narrow_index(g);
    set_ram8(g, WRAM_HDMA_CHANNELS + 14u, 1u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_GROUP) ^ 1u);
}

ROUTINE(update_parallax_split_always) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: parallax_split_start(g); break;
    case 2u: parallax_split_always_run(g); break;
    case 4u: parallax_split_remove(g); break;
    default: break;
    }
}
