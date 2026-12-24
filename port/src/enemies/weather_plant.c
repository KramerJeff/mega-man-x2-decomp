#include "helpers.h"

#define PLANT_ATTR 0x33u
#define PLANT_SHOWN 0x34u
#define SMALL_BOX 0xCB18u
#define BIG_BOX 0xCB22u
#define PLANTS_ALIVE (WRAM_SCENE_VARS + 10u)

static void anim(Game *g, uint8_t number) {
    set_a8(g, number);
    set_anim(g);
}

static uint8_t weather(const Game *g) {
    return ram8(g, WRAM_SCENE_VARS);
}

static bool animation_over(Game *g) {
    step_anim(g);
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static void show(Game *g, uint8_t step, uint8_t number) {
    g->x = step;
    set_obj8(g, OBJ_STEP, step);
    anim(g, number);
    set_obj8(g, PLANT_SHOWN, 1u);
}

static void destroy(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
}

static void hide(Game *g) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, PLANT_SHOWN, 0u);
}

static void bury(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
    weather_plant_clear_box(g);
}

ROUTINE(update_weather_plant) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: weather_plant_start(g); break;
    case 2u: weather_plant_run(g); break;
    case 4u: weather_plant_remove(g); break;
    default: break;
    }
}

static bool cannot_grow_here(Game *g) {
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    if ((uint8_t)g->a >= 0x33u) {
        return true;
    }
    collide_terrain(g);
    return obj8(g, OBJ_FLOOR_TILE) == 0x3Fu || weather(g) == 3u;
}

ROUTINE(weather_plant_start) {
    init_object(g);
    add_obj8(g, OBJ_ATTR, 2);
    set_obj8(g, PLANT_ATTR, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_HEALTH, 0x15u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    weather_plant_set_small_box(g);
    if (cannot_grow_here(g)) {
        spawn_explosion(g);
        destroy(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, PLANT_SHOWN, 0u);
    weather_plant_clear_box(g);
    g->x = 2u;
    if (weather(g) < 2u) {
        add_obj8(g, PLANT_SHOWN, 1);
        weather_plant_set_small_box(g);
        anim(g, 0x0Eu);
        g->x = 0u;
    }
    set_obj8(g, OBJ_STEP, (uint8_t)g->x);
}

ROUTINE(weather_plant_run) {
    check_far_off_screen(g);
    if (g->c) {
        destroy(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, PLANT_ATTR));
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: weather_plant_buried(g); break;
    case 2u: weather_plant_small(g); break;
    case 4u: weather_plant_big(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            spawn_explosion(g);
            set_a8(g, 2u);
            drop_random_item(g);
            destroy(g);
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    if (obj8(g, PLANT_SHOWN) != 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(weather_plant_buried) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: weather_plant_buried_grow(g); break;
    case 2u: weather_plant_buried_wait(g); break;
    case 4u: weather_plant_buried_sink(g); break;
    default: break;
    }
}

ROUTINE(weather_plant_buried_grow) {
    if (!animation_over(g)) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    weather_plant_set_small_box(g);
    if (weather(g) == 0u) {
        show(g, 0u, 0x10u);
    } else if (weather(g) < 2u) {
        show(g, 2u, 0x0Fu);
    } else {
        bury(g);
        show(g, 4u, 0x17u);
    }
}

ROUTINE(weather_plant_buried_wait) {
    if (weather(g) < 2u) {
        show(g, 0u, 0x0Eu);
    }
}

ROUTINE(weather_plant_buried_sink) {
    if (!animation_over(g)) {
        return;
    }
    if (weather(g) < 2u) {
        show(g, 0u, 0x0Eu);
    } else {
        hide(g);
    }
}

ROUTINE(weather_plant_small) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: weather_plant_small_grow(g); break;
    case 2u: weather_plant_small_wait(g); break;
    case 4u: weather_plant_small_shrink(g); break;
    default: break;
    }
}

ROUTINE(weather_plant_small_grow) {
    if (!animation_over(g)) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    weather_plant_set_big_box(g);
    if (weather(g) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        weather_plant_set_small_box(g);
        show(g, 4u, 0x18u);
    } else {
        show(g, 2u, 0x11u);
    }
}

ROUTINE(weather_plant_small_wait) {
    if (!animation_over(g)) {
        return;
    }
    if (weather(g) == 0u) {
        show(g, 0u, 0x10u);
    } else if (weather(g) != 1u) {
        bury(g);
        show(g, 4u, 0x17u);
    }
}

ROUTINE(weather_plant_small_shrink) {
    if (!animation_over(g)) {
        return;
    }
    bury(g);
    if (weather(g) < 2u) {
        show(g, 0u, 0x0Eu);
    } else {
        hide(g);
    }
}

ROUTINE(weather_plant_big) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: weather_plant_big_nothing(g); break;
    case 2u: weather_plant_big_wait(g); break;
    case 4u: weather_plant_big_shrink(g); break;
    default: break;
    }
}

ROUTINE(weather_plant_big_wait) {
    if (animation_over(g) && weather(g) != 0u) {
        show(g, 4u, 0x18u);
    }
}

ROUTINE(weather_plant_big_nothing) {
    (void)g;
}

ROUTINE(weather_plant_big_shrink) {
    if (!animation_over(g)) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    weather_plant_set_small_box(g);
    if (weather(g) == 0u) {
        show(g, 0u, 0x10u);
    } else if (weather(g) == 1u) {
        show(g, 2u, 0x0Fu);
    } else {
        show(g, 4u, 0x17u);
    }
}

ROUTINE(weather_plant_remove) {
    add_ram8(g, PLANTS_ALIVE, -1);
    remove_object(g);
}

ROUTINE(weather_plant_clear_box) {
    set_obj16(g, OBJ_HITBOX, 0u);
}

ROUTINE(weather_plant_set_small_box) {
    set_obj16(g, OBJ_HITBOX, SMALL_BOX);
    set_a8(g, high_byte(SMALL_BOX));
}

ROUTINE(weather_plant_set_big_box) {
    set_obj16(g, OBJ_HITBOX, BIG_BOX);
    set_a8(g, high_byte(BIG_BOX));
}
