#include "helpers.h"

#define CRYSTAL_ATTR 0x33u
#define CRYSTAL_UNUSED 0x34u
#define CRYSTAL_COLOURS 0x36u
#define CRYSTAL_FLASH 0x39u
#define SHOT_TYPES 0x23u

static void anim(Game *g, uint8_t number) {
    set_a8(g, number);
    set_anim(g);
}

static void apply_attr(Game *g) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, CRYSTAL_ATTR));
}

ROUTINE(update_weather_crystal) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: weather_crystal_start(g); break;
    case 2u: weather_crystal_run(g); break;
    case 4u: weather_crystal_destroyed(g); break;
    case 6u: weather_crystal_still(g); break;
    default: break;
    }
}

ROUTINE(weather_crystal_start) {
    init_object(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, CRYSTAL_ATTR, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_HEALTH, 0x40u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)WEATHER_CRYSTAL_START_HITBOX);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, CRYSTAL_UNUSED, 0u);
    set_obj8(g, CRYSTAL_FLASH, 0u);
    anim(g, 0u);
    weather_crystal_default_colour(g);
    weather_crystal_run(g);
}

static void react_to_shot(Game *g) {
    uint8_t weather;
    uint8_t type = ram8(g, WRAM_HIT_SHOT_TYPE);
    g->x = type;
    if (!((uint8_t)(type - SHOT_TYPES) & 0x80u)) {
        return;
    }
    weather = rom8(g, WEATHER_CRYSTAL_RUN_DATA_2 + type);
    if (weather & 0x80u) {
        return;
    }
    set_a8(g, weather);
    set_ram8(g, 0x0000u, weather);
    queue_weather(g);
    weather_crystal_set_colour(g);
    set_obj8(g, CRYSTAL_FLASH, 0x3Cu);
}

ROUTINE(weather_crystal_run) {
    apply_attr(g);
    if (obj8(g, CRYSTAL_FLASH) != 0u) {
        add_obj8(g, CRYSTAL_FLASH, -1);
    } else {
        weather_crystal_default_colour(g);
    }
    set_obj8(g, OBJ_CONTACT, obj8(g, OBJ_CONTACT) | 0x80u);
    push_player_out(g);
    touch_player(g);
    take_shot_hits(g);
    if (!g->z) {
        uint8_t health;
        react_to_shot(g);
        health = obj8(g, OBJ_HEALTH) & 0x7Fu;
        if (health == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
        } else {
            g->x = health >> 5;
            anim(g, rom8(g, WEATHER_CRYSTAL_RUN_DATA + g->x));
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        }
    }
    step_anim(g);
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    draw_on_screen(g);
}

ROUTINE(weather_crystal_destroyed) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: weather_crystal_shatter(g); break;
    case 2u: weather_crystal_debris(g); break;
    default: break;
    }
}

ROUTINE(weather_crystal_shatter) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    g->y = 0x36u;
    for (int i = 0; i < 5; i++) {
        spawn_debris(g);
    }
    g->y = 0x37u;
    for (int i = 0; i < 5; i++) {
        spawn_debris(g);
    }
    anim(g, 4u);
    play_sound_here(g, 0x2Cu);
    set_a8(g, 9u);
    drop_random_item(g);
    weather_crystal_debris(g);
}

ROUTINE(weather_crystal_debris) {
    check_far_off_screen(g);
    if (g->c) {
        remove_object(g);
        return;
    }
    draw_on_screen(g);
}

ROUTINE(weather_crystal_still) {
    apply_attr(g);
    draw_on_screen(g);
}

static void load_colours(Game *g, uint8_t first) {
    uint32_t colours;
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    set_obj16(g, CRYSTAL_COLOURS, (uint16_t)WEATHER_CRYSTAL_SET_COLOUR_DATA);
    set_obj8(g, CRYSTAL_COLOURS + 2u, 5u);
    colours = 0x050000u | (uint16_t)WEATHER_CRYSTAL_SET_COLOUR_DATA;
    set_ram16(g, 0x0000u, 0x0010u);
    g->x = 0u;
    g->y = first;
    do {
        set_ram16(g, WRAM_PALETTE + 416u + g->x, mem16(g, colours + g->y));
        g->x = (uint8_t)(g->x + 2u);
        g->y = (uint8_t)(g->y + 2u);
        set_ram16(g, 0x0000u, (uint16_t)(ram16(g, 0x0000u) - 1u));
    } while (ram16(g, 0x0000u) != 0u);
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
}

ROUTINE(weather_crystal_default_colour) {
    load_colours(g, 0u);
}

ROUTINE(weather_crystal_set_colour) {
    uint8_t first = 0u;
    uint8_t type = ram8(g, WRAM_HIT_SHOT_TYPE);
    g->x = type;
    if ((uint8_t)(type - SHOT_TYPES) & 0x80u) {
        uint8_t weather = rom8(g, WEATHER_CRYSTAL_RUN_DATA_2 + type);
        if (!(weather & 0x80u)) {
            g->x = weather >> 1;
            first = rom8(g, WEATHER_CRYSTAL_SET_COLOUR_DATA_2 + g->x);
        }
    }
    load_colours(g, first);
}
