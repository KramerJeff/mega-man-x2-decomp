#include "common.h"

#define PART_MODE 0x00u
#define STARTED 0x01u
#define STEP 0x02u
#define POSITION_X 0x05u
#define POSITION_Y 0x08u
#define SHOT_KIND 0x0Bu
#define ANIMATION_FLAGS 0x0Fu
#define ATTR 0x11u
#define LAYER 0x12u
#define TILE_BASE 0x16u
#define TILE_HIGH 0x18u
#define SPEED_X 0x1Au
#define SPEED_Y 0x1Cu
#define GLOW_DATA 0x33u
#define GLOW_SET 0x35u
#define GLOW_LEVEL 0x36u

#define HERO_PAGE 0x0D18u
#define SHOT_1_STATE 0x0D98u
#define SHOT_2_STATE 0x0DD8u
#define SHOT_3_STATE 0x0E18u

static void animation(Game *g, uint8_t number) {
    set_a8(g, number);
    set_anim(g);
}

static void set_hero_step(Game *g, uint8_t step) {
    set_a8(g, step);
    set_obj8(g, STEP, step);
}

static void start_part(Game *g, uint8_t attr, uint8_t layer) {
    set_obj8(g, TILE_BASE, 0x3Au);
    set_a8(g, attr);
    set_obj8(g, ATTR, attr);
    set_obj8(g, LAYER, layer);
    set_obj8(g, TILE_HIGH, 0u);
    set_obj8(g, STARTED, (uint8_t)(obj8(g, STARTED) + 1u));
}

static void start_hero(Game *g) {
    uint8_t hunters;
    set_obj16(g, POSITION_X, 0x0140u);
    set_obj16(g, POSITION_Y, 0x0080u);
    set_obj16(g, SPEED_X, 0xFC00u);
    set_obj16(g, SPEED_Y, 0u);
    set_obj8(g, TILE_BASE, 0x3Au);
    hunters = ram8(g, WRAM_HUNTER_STATE) & ram8(g, WRAM_HUNTER_STATE + 1u) & ram8(g, WRAM_HUNTER_STATE + 2u);
    g->x = (hunters & 0x80u) != 0u ? 0x30u : 0x32u;
    set_obj8(g, ATTR, (uint8_t)g->x);
    set_obj8(g, LAYER, 0u);
    set_obj8(g, TILE_HIGH, 0u);
    set_obj8(g, STARTED, (uint8_t)(obj8(g, STARTED) + 1u));
    set_obj8(g, STEP, 0u);
    animation(g, 6u);
}

ROUTINE(last_scene_hero) {
    if (obj8(g, STARTED) == 0u) {
        start_hero(g);
        return;
    }
    g->x = obj8(g, STEP);
    switch (g->x) {
    case 0u: last_scene_hero_enter(g); break;
    case 2u: last_scene_hero_first_shot(g); break;
    case 4u: last_scene_hero_second_shot(g); break;
    case 6u: last_scene_hero_third_shot(g); break;
    case 8u: last_scene_hero_pose(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(last_scene_hero_enter) {
    step_anim(g);
    move_object(g);
    g->a = obj16(g, POSITION_X);
    g->c = g->a >= 0x0028u;
    if (g->c) {
        return;
    }
    set_ram8(g, 0x0D58u, 0u);
    set_ram8(g, 0x0E58u, 0u);
    set_obj8(g, ATTR, obj8(g, ATTR) | 0x40u);
    animation(g, 3u);
    set_hero_step(g, 2u);
}

static bool frame_marked(Game *g) {
    step_anim(g);
    return (obj8(g, ANIMATION_FLAGS) & 0x40u) != 0u;
}

static void shot_sound(Game *g, uint8_t number) {
    set_a8(g, number);
    sound_queue_at_object_long(g);
}

ROUTINE(last_scene_hero_first_shot) {
    if (!frame_marked(g)) {
        return;
    }
    shot_sound(g, 0x75u);
    bump8(g, SHOT_1_STATE, 1);
    set_ram8(g, 0x0DA3u, 0u);
    bump8(g, WRAM_SCENE_VARS + 1u, 1);
    set_hero_step(g, 4u);
}

ROUTINE(last_scene_hero_second_shot) {
    if (!frame_marked(g)) {
        return;
    }
    shot_sound(g, 0x75u);
    bump8(g, SHOT_2_STATE, 1);
    set_ram8(g, 0x0DE3u, 1u);
    bump8(g, WRAM_SCENE_VARS + 1u, 1);
    set_hero_step(g, 6u);
}

ROUTINE(last_scene_hero_third_shot) {
    uint8_t flags;
    step_anim(g);
    flags = obj8(g, ANIMATION_FLAGS);
    set_a8(g, flags);
    if ((flags & 0x80u) != 0u) {
        set_hero_step(g, 8u);
        animation(g, 0u);
    } else if (flags == 0x40u) {
        shot_sound(g, 0x76u);
        bump8(g, SHOT_3_STATE, 1);
        set_a8(g, 2u);
        set_ram8(g, 0x0E23u, 2u);
        bump8(g, WRAM_SCENE_VARS + 1u, 1);
    }
}

ROUTINE(last_scene_hero_pose) {
    step_anim(g);
}

ROUTINE(last_scene_hero_trail) {
    if (obj8(g, STARTED) == 0u) {
        start_part(g, ram8(g, 0x0D29u), 2u);
        animation(g, 7u);
        return;
    }
    last_scene_follow_hero(g);
    draw_on_screen(g);
}

ROUTINE(last_scene_hero_flicker) {
    uint8_t frame;
    if (obj8(g, STARTED) == 0u) {
        start_part(g, 0x34u, 2u);
        animation(g, 0x0Eu);
        return;
    }
    last_scene_follow_hero(g);
    frame = ram8(g, WRAM_FRAME_COUNTER);
    set_a8(g, frame >> 1);
    g->c = (frame & 1u) != 0u;
    if (g->c) {
        draw_on_screen(g);
    }
}

ROUTINE(last_scene_shot) {
    if (obj8(g, STARTED) == 0u) {
        uint16_t away;
        set_obj8(g, TILE_BASE, 0x3Au);
        set_obj8(g, ATTR, 0x74u);
        set_obj8(g, LAYER, 0u);
        set_obj8(g, TILE_HIGH, 0u);
        g->x = (uint8_t)(obj8(g, SHOT_KIND) << 1);
        away = (uint16_t)(0u - rom16(g, LAST_SCENE_SHOT_DATA + g->x));
        set_obj16(g, POSITION_X, (uint16_t)(away + ram16(g, 0x0D1Du)));
        set_obj16(g, POSITION_Y, (uint16_t)(rom16(g, LAST_SCENE_SHOT_DATA_2 + g->x) + ram16(g, 0x0D20u)));
        g->a = rom16(g, LAST_SCENE_SHOT_DATA_3 + g->x);
        set_obj16(g, SPEED_X, g->a);
        set_obj16(g, SPEED_Y, 0u);
        set_obj8(g, STARTED, (uint8_t)(obj8(g, STARTED) + 1u));
        g->x = obj8(g, SHOT_KIND);
        animation(g, rom8(g, LAST_SCENE_SHOT_DATA_4 + g->x));
        return;
    }
    check_far_off_screen(g);
    if (!g->c) {
        move_object(g);
        step_anim(g);
        draw_on_screen(g);
        return;
    }
    set_a8(g, obj8(g, SHOT_KIND));
    if ((uint8_t)g->a == 0u) {
        set_ram8(g, SHOT_1_STATE, 0u);
        return;
    }
    set_a8(g, (uint8_t)(g->a - 1u));
    set_ram8(g, (uint8_t)g->a == 0u ? SHOT_2_STATE : SHOT_3_STATE, 0u);
}

static void text_fade_result(Game *g, uint8_t done) {
    set_a8(g, done);
    g->z = done == 0u;
}

ROUTINE(fade_last_scene_text) {
    uint32_t source;
    uint8_t from;
    uint8_t step;
    unsigned i;
    bump8(g, WRAM_SCENE_VARS + 3u, -1);
    if (ram8(g, WRAM_SCENE_VARS + 3u) != 0u) {
        text_fade_result(g, 0u);
        return;
    }
    set_ram8(g, WRAM_SCENE_VARS + 3u, 4u);
    set_obj8(g, 0x10u, (uint8_t)FADE_LAST_SCENE_TEXT_DATA);
    set_obj8(g, 0x11u, (uint8_t)(FADE_LAST_SCENE_TEXT_DATA >> 8));
    set_obj8(g, 0x12u, 5u);
    g->x = ram8(g, WRAM_SCENE_VARS + 2u);
    from = rom8(g, FADE_LAST_SCENE_TEXT_DATA_2 + g->x);
    source = ((uint32_t)obj8(g, 0x12u) << 16) | obj16(g, 0x10u);
    for (i = 0u; i < 0x20u; i++) {
        set_ram8(g, WRAM_PALETTE + 64u + i, mem8(g, source + from));
        from++;
    }
    g->x = 0x20u;
    g->y = from;
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    bump8(g, WRAM_SCENE_VARS + 2u, 1);
    step = ram8(g, WRAM_SCENE_VARS + 2u);
    if (step == 7u) {
        text_fade_result(g, 1u);
        return;
    }
    if (step == 1u) {
        set_a8(g, 0x1Du);
        sound_queue_centred_long(g);
    }
    text_fade_result(g, 0u);
}

ROUTINE(last_scene_follow_hero) {
    set_obj16(g, POSITION_X, ram16(g, 0x0D1Du));
    g->a = ram16(g, 0x0D20u);
    set_obj16(g, POSITION_Y, g->a);
    step_anim(g);
}

ROUTINE(ending_glow_load_palette) {
    uint16_t source;
    g->x = (uint8_t)((uint8_t)(obj8(g, GLOW_SET) << 3) + obj8(g, GLOW_LEVEL));
    set_obj8(g, GLOW_DATA, rom8(g, ENDING_GLOW_LOAD_PALETTE_DATA_2 + g->x));
    set_ram8(g, 0x0012u, 5u);
    g->x = (uint16_t)((obj16(g, GLOW_SET) & 0xFFu) << 1);
    source = rom16(g, ENDING_GLOW_LOAD_PALETTE_DATA + g->x);
    set_ram16(g, 0x0010u, source);
    g->a = (uint16_t)(((obj16(g, GLOW_LEVEL) & 0xFFu) << 5) + ram16(g, 0x0010u));
    set_ram16(g, 0x0010u, g->a);
    g->x = 0x9Eu;
    g->y = 0x1Eu;
    copy_ending_palette(g);
}

ROUTINE(copy_ending_palette) {
    uint16_t to = g->x;
    uint8_t from = (uint8_t)g->y;
    do {
        uint32_t source = ((uint32_t)ram8(g, 0x0012u) << 16) | ram16(g, 0x0010u);
        g->a = mem16(g, source + from);
        set_ram16(g, WRAM_PALETTE + to, g->a);
        to = (uint8_t)(to - 2u);
        from = (uint8_t)(from - 2u);
    } while ((from & 0x80u) == 0u);
    g->x = to;
    g->y = from;
    set_a8(g, 1u);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
}

ROUTINE(spawn_ending_explosion) {
    g->x = (uint8_t)(obj8(g, GLOW_SET) << 2);
    set_obj16(g, OBJ_X, (uint16_t)(rom16(g, SPAWN_ENDING_EXPLOSION_DATA + g->x) + ram16(g, WRAM_CAMERA_X)));
    set_ram16(g, 0x0000u, 0u);
    set_ram16(g, 0x0002u, 0xFFE9u);
    set_ram16(g, 0x0004u, rom16(g, SPAWN_ENDING_EXPLOSION_DATA_2 + g->x));
    set_ram16(g, 0x0006u, 0x002Fu);
    g->a = 0x002Fu;
    spawn_effect_near(g);
}
