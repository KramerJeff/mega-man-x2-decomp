#include "common.h"

#define SPARKS_ALIVE (WRAM_BOSS_VARS + 67u)

ROUTINE(counted_spark_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 94u));
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_GROUP, 0x5Eu);
    add_ram8(g, SPARKS_ALIVE, 1);
    set_obj8(g, OBJ_SPRITE_SET, 0x59u);
    start_anim(g, 7u);
}

ROUTINE(counted_spark_run) {
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        add_ram8(g, SPARKS_ALIVE, -1);
        remove_object(g);
        return;
    }
    step_and_draw(g);
}

ROUTINE(counted_spark_kind_0) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: counted_spark_start(g); break;
    case 2u: counted_spark_run(g); break;
    default: break;
    }
}

ROUTINE(update_counted_spark) {
    g->x = obj8(g, OBJ_PARAM);
    if (g->x == 0u) {
        counted_spark_kind_0(g);
    }
}
