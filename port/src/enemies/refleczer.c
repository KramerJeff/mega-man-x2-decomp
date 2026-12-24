#include "helpers.h"

#define REFLECZER_PALETTE 0x33u
#define REFLECZER_TIMER 0x34u
#define FRAGMENT_COUNT 6u

ROUTINE(update_refleczer) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: refleczer_start(g); break;
    case 2u: refleczer_run(g); break;
    case 4u: refleczer_remove(g); break;
    default: break;
    }
}

ROUTINE(refleczer_start) {
    init_object(g);
    set_obj8(g, REFLECZER_PALETTE, obj8(g, OBJ_ATTR));
    start_anim(g, (uint8_t)((obj8(g, OBJ_PARAM) >> 2) + 0x0Au));
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | (uint8_t)((obj8(g, OBJ_PARAM) & 3u) << 6)));
    set_obj8(g, OBJ_HEALTH, 5u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)REFLECZER_START_HITBOX);
    set_obj8(g, REFLECZER_TIMER, 1u);
    set_obj8(g, REFLECZER_TIMER + 1u, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

static void shatter(Game *g) {
    spawn_explosion(g);
    for (int i = (int)FRAGMENT_COUNT - 1; i >= 0; i--) {
        g->x = (uint8_t)i;
        set_a8(g, rom8(g, REFLECZER_RUN_DATA + (uint32_t)i));
        spawn_fragment_37(g);
    }
    set_a8(g, 0u);
    drop_random_item(g);
}

ROUTINE(refleczer_run) {
    check_far_off_screen(g);
    if (!g->c) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | obj8(g, REFLECZER_PALETTE)));
        g->x = obj8(g, OBJ_SUB_STATE);
        switch (g->x) {
        case 0u: refleczer_wait(g); break;
        case 2u: refleczer_fire(g); break;
        default: break;
        }
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (g->z || !g->n) {
            if (!g->z) {
                set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~0x0Eu));
            }
            draw_on_screen(g);
            return;
        }
        shatter(g);
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(refleczer_wait) {
    add_obj8(g, REFLECZER_TIMER, -1);
    if (obj8(g, REFLECZER_TIMER) == 0u) {
        start_anim(g, (uint8_t)((obj8(g, OBJ_PARAM) >> 2) + 2u));
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(refleczer_fire) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        spawn_refleczer_shot(g);
        play_sound_here(g, 0x2Fu);
        set_obj8(g, REFLECZER_TIMER, 0x3Cu);
        start_anim(g, (uint8_t)((obj8(g, OBJ_PARAM) >> 2) + 0x0Au));
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(refleczer_remove) {
    remove_and_respawn(g);
}

ROUTINE(spawn_refleczer_shot) {
    find_enemy_shot_slot(g);
    if (g->z) {
        uint16_t shot = g->x;
        uint8_t kind;
        uint8_t angle;
        add_ram8(g, shot + OBJ_ACTIVE, 1);
        set_ram8(g, shot + OBJ_TYPE, 0x1Du);
        set_ram8(g, shot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram8(g, shot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_ram8(g, shot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        kind = obj8(g, OBJ_PARAM);
        set_ram8(g, shot + OBJ_PARAM, kind);
        set_ram16(g, shot + OBJ_X, (uint16_t)(obj16(g, OBJ_X) + rom16(g, SPAWN_REFLECZER_SHOT_DATA + kind * 4u)));
        set_ram16(g, shot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + rom16(g, SPAWN_REFLECZER_SHOT_DATA_2 + kind * 4u)));
        angle = rom8(g, SPAWN_REFLECZER_SHOT_DATA_3 + kind);
        g->y = angle;
        g->a = rom16(g, SINE_TABLE + angle);
        refleczer_speed_up_shot(g);
        set_ram16(g, shot + OBJ_X_SPEED, g->a);
        g->a = rom16(g, COSINE_TABLE + angle);
        refleczer_speed_up_shot(g);
        set_ram16(g, shot + OBJ_Y_SPEED, g->a);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(refleczer_speed_up_shot) {
    uint16_t speed = g->a;
    g->a = (uint16_t)((uint16_t)((speed >> 1) | (speed & 0x8000u)) + speed);
}
