#include "common.h"

#define SCENE_SIGNAL WRAM_SCENE_VARS
#define BIKE_TARGET OBJ_SPAWN_FLAG
#define BLINK_TIME OBJ_SPAWN_FLAG
#define BLINK_PERIOD (OBJ_SPAWN_FLAG + 1u)
#define BIKE_ATTR_KEPT OBJ_GROUP
#define DEBRIS_KIND OBJ_GROUP

static bool is_ahead(Game *g, uint16_t x) {
    return x >= obj16(g, OBJ_X);
}

static void follow_player(Game *g) {
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
}

static void change_speed(Game *g, uint8_t phase, uint16_t speed) {
    g->x = phase;
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_obj16(g, OBJ_X_SPEED, speed);
}

static void enter_from_left(Game *g) {
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) - 0x30u));
    set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_PLAYER_Y) - 10u));
}

ROUTINE(bike_scene_throw_debris) {
    uint16_t slot = g->x;
    uint16_t y = g->y;
    set_slot16(g, slot, 5u, obj16(g, OBJ_X));
    set_slot16(g, slot, 8u, obj16(g, OBJ_Y));
    random(g);
    set_slot16(g, slot, 0x1Au, (uint16_t)(table16(g, UPDATE_DEBRIS_X_SPEED, g->a & 0x0Eu) + 0x0500u));
    random(g);
    set_slot16(g, slot, 0x1Cu, table16(g, UPDATE_DEBRIS_Y_SPEED, g->a & 0x0Eu));
    set_slot16(g, slot, 0x1Eu, 0x30u);
    g->y = y;
}

ROUTINE(bike_scene_ridden_follow) {
    follow_player(g);
    if (ram16(g, WRAM_PLAYER_X) < 0x0D40u) {
        return;
    }
    for (g->y = 1u; !(g->y & 0x8000u); g->y--) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        uint16_t slot = g->x;
        count_slot(g, slot, 0x10u);
        set_slot8(g, slot, OBJ_PARAM, (uint8_t)(g->y + 7u));
        set_slot8(g, slot, OBJ_SUB_STATE, 8u);
        set_slot8(g, slot, OBJ_ATTR, 0x60u);
        set_slot16(g, slot, OBJ_SPAWN_FLAG, g->dp);
    }
    narrow_index(g);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    start_anim(g, 1u);
}

ROUTINE(bike_scene_ridden_let_go) {
    follow_player(g);
    if (ram16(g, WRAM_PLAYER_X) >= 0x0EA0u) {
        change_speed(g, 2u, 0x0C00u);
    }
    step_anim(g);
}

static void explode_bike(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
    set_ram8(g, SCENE_SIGNAL, 4u);
    play_sound_here(g, 0x29u);
    for (g->y = 2u; !(g->y & 0x8000u); g->y--) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        count_slot(g, g->x, 0x2Bu);
        set_slot8(g, g->x, OBJ_PARAM, (uint8_t)(g->y + 0x22u));
        set_slot8(g, g->x, OBJ_ATTR, 0x60u);
        bike_scene_throw_debris(g);
    }
    for (g->y = 0x0Fu; !(g->y & 0x8000u); g->y--) {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        count_slot(g, g->x, 0x2Bu);
        set_slot8(g, g->x, OBJ_PARAM, (uint8_t)((random8(g) & 1u) + 0x20u));
        set_slot8(g, g->x, OBJ_ATTR, 0x60u);
        bike_scene_throw_debris(g);
    }
    narrow_index(g);
}

ROUTINE(bike_scene_ridden_crash) {
    if (obj16(g, OBJ_X) >= 0x0FE0u) {
        explode_bike(g);
    }
    move_object_x(g);
}

ROUTINE(bike_scene_chaser_wait) {
    enter_from_left(g);
    if (ram16(g, WRAM_PLAYER_X) >= 0x0600u) {
        change_speed(g, 2u, 0x0800u);
    }
}

ROUTINE(bike_scene_chaser_catch_up) {
    if (!is_ahead(g, (uint16_t)(ram16(g, WRAM_PLAYER_X) + 0x20u))) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        find_effect_slot(g);
        if (g->z) {
            uint16_t slot = g->x;
            count_slot(g, slot, 0x14u);
            set_slot8(g, slot, OBJ_PARAM, 2u);
            set_slot16(g, slot, OBJ_SPAWN_FLAG, g->dp);
            set_obj16(g, BIKE_TARGET, slot);
            set_slot16(g, slot, OBJ_Y, obj16(g, OBJ_Y));
        }
        narrow_index(g);
    }
    move_object_x(g);
}

ROUTINE(bike_scene_chaser_meet_debris) {
    uint16_t debris = obj16(g, BIKE_TARGET);
    uint16_t x = slot16(g, debris, 5u);
    g->x = debris & 0xFFu;
    g->y &= 0xFFu;
    if (!is_ahead(g, x)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        spawn_explosion(g);
        set_obj8(g, BLINK_TIME, 0x0Cu);
        set_obj8(g, BLINK_PERIOD, 0x0Cu);
        set_obj8(g, BIKE_ATTR_KEPT, obj8(g, OBJ_ATTR));
        set_obj16(g, OBJ_X_SPEED, 0x0500u);
    }
    move_object_x(g);
}

static void add_smoke(Game *g) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        count_slot(g, slot, 0x10u);
        set_slot8(g, slot, OBJ_PARAM, 0u);
        set_slot8(g, slot, OBJ_ATTR, 0x34u);
        random(g);
        set_slot16(g, slot, 5u, (uint16_t)((g->a & 0x1Fu) - 0x10u + obj16(g, OBJ_X)));
        random(g);
        set_slot16(g, slot, 8u, (uint16_t)((g->a & 0x1Fu) - 0x10u + obj16(g, OBJ_Y)));
    }
    narrow_index(g);
}

ROUTINE(bike_scene_chaser_damaged) {
    bool caught = is_ahead(g, (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x60u));
    set_obj8(g, OBJ_ATTR, obj8(g, BIKE_ATTR_KEPT));
    if (caught) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_ATTR, obj8(g, BIKE_ATTR_KEPT));
        set_obj8(g, BLINK_TIME, 0x1Eu);
        return;
    }
    add_obj8(g, BLINK_TIME, -1);
    if (obj8(g, BLINK_TIME) == 0u) {
        set_obj8(g, BLINK_TIME, obj8(g, BLINK_PERIOD));
        clear_obj_bits(g, OBJ_ATTR, 0x0Eu);
        add_obj8(g, BLINK_PERIOD, -1);
    }
    move_object_x(g);
    if (!(ram8(g, WRAM_FRAME_COUNTER) & 3u)) {
        add_smoke(g);
    }
}

ROUTINE(bike_scene_chaser_explode) {
    set_obj8(g, OBJ_ATTR, obj8(g, BIKE_ATTR_KEPT));
    if (ram8(g, WRAM_FRAME_COUNTER) & 1u) {
        clear_obj_bits(g, OBJ_ATTR, 0x0Eu);
    }
    add_obj8(g, BLINK_TIME, -1);
    if (obj8(g, BLINK_TIME) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        for (g->y = 0x0Fu; !(g->y & 0x8000u); g->y--) {
            find_effect_slot(g);
            if (!g->z) {
                break;
            }
            count_slot(g, g->x, 0x2Bu);
            g->y = random8(g) & 7u;
            set_slot8(g, g->x, OBJ_PARAM, table8(g, BIKE_SCENE_CHASER_EXPLODE_DATA, g->y));
            set_slot8(g, g->x, OBJ_ATTR, 0x20u);
            bike_scene_throw_debris(g);
        }
        narrow_index(g);
        return;
    }
    set_ram16(g, 0x0000u, 0xFFF0u);
    set_ram16(g, 0x0002u, 0xFFF0u);
    set_ram16(g, 0x0004u, 0x001Fu);
    set_ram16(g, 0x0006u, 0x001Fu);
    set_ram8(g, 0x0008u, 3u);
    set_a8(g, 3u);
    spawn_random_explosions(g);
    move_object_x(g);
}

ROUTINE(bike_scene_chaser) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: bike_scene_chaser_wait(g); break;
    case 2u: bike_scene_chaser_catch_up(g); break;
    case 4u: bike_scene_chaser_meet_debris(g); break;
    case 6u: bike_scene_chaser_damaged(g); break;
    case 8u: bike_scene_chaser_explode(g); break;
    default: break;
    }
    step_and_draw(g);
}

ROUTINE(bike_scene_ridden) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: bike_scene_ridden_follow(g); break;
    case 2u: bike_scene_ridden_crash(g); break;
    case 4u: bike_scene_chaser(g); break;
    case 6u: bike_scene_ridden_let_go(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(bike_scene_ending_bike) {
    follow_player(g);
    draw_on_screen(g);
}

ROUTINE(bike_scene_ending_partner_start) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    enter_from_left(g);
    set_obj16(g, OBJ_X_SPEED, 0x03E0u);
}

ROUTINE(bike_scene_ending_partner_pass) {
    move_object_x(g);
    if (!is_ahead(g, (uint16_t)(ram16(g, WRAM_PLAYER_X) + 0x30u))) {
        change_speed(g, 4u, 0x0220u);
    }
}

ROUTINE(bike_scene_ending_partner_drop_back) {
    move_object_x(g);
    if (is_ahead(g, (uint16_t)(ram16(g, WRAM_PLAYER_X) - 0x30u))) {
        change_speed(g, 2u, 0x0400u);
    }
}

ROUTINE(bike_scene_ending_partner) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: bike_scene_ending_partner_start(g); break;
    case 2u: bike_scene_ending_partner_pass(g); break;
    case 4u: bike_scene_ending_partner_drop_back(g); break;
    default: break;
    }
    step_and_draw(g);
}

ROUTINE(bike_scene_remove) {
    remove_object(g);
}

ROUTINE(bike_scene_rider_run) {
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    switch (g->x) {
    case 0x0u:
    case 0x4u:
    case 0x6u: bike_scene_ridden(g); break;
    case 0x2u: bike_scene_chaser(g); break;
    case 0x8u: bike_scene_ending_bike(g); break;
    case 0xAu: bike_scene_ending_partner(g); break;
    default: break;
    }
}

ROUTINE(bike_scene_rider_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_ram8(g, SCENE_SIGNAL, 0u);
    uint8_t kind = obj8(g, OBJ_PARAM);
    set_obj8(g, OBJ_LAYER, table8(g, BIKE_SCENE_RIDER_START_LAYER, kind));
    set_obj8(g, OBJ_SPRITE_SET, table8(g, BIKE_SCENE_RIDER_START_SPRITE_SET, kind));
    set_ram8(g, 0x0000u, ram8(g, WRAM_PLAYER_ATTR) & 0x40u);
    uint8_t set = table8(g, BIKE_SCENE_RIDER_START_DATA, kind);
    set_obj8(g, OBJ_ATTR, (uint8_t)(ram8(g, WRAM_SPRITE_SET_ATTR + set) | ram8(g, 0x0000u)));
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + set));
    start_anim(g, 0u);
    bike_scene_rider_run(g);
}

ROUTINE(bike_scene_rider) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: bike_scene_rider_start(g); break;
    case 2u: bike_scene_rider_run(g); break;
    case 4u: bike_scene_remove(g); break;
    default: break;
    }
}

ROUTINE(bike_scene_hit_debris_approach) {
    uint16_t other = obj16(g, BIKE_TARGET);
    uint16_t x = slot16(g, other, 5u);
    g->x = other & 0xFFu;
    g->y &= 0xFFu;
    if (is_ahead(g, x)) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    move_object_x(g);
}

ROUTINE(bike_scene_hit_debris_touch) {
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(bike_scene_hit_debris_fly_off) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    move_object(g);
}

ROUTINE(bike_scene_hit_debris_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: bike_scene_hit_debris_approach(g); break;
    case 2u: bike_scene_hit_debris_touch(g); break;
    case 4u: bike_scene_hit_debris_fly_off(g); break;
    default: break;
    }
    draw_on_screen(g);
}

static void set_up_debris(Game *g) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 33u));
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 33u));
}

ROUTINE(bike_scene_hit_debris_start) {
    set_up_debris(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0130u));
    set_obj16(g, OBJ_X_SPEED, 0xFC00u);
    set_obj8(g, OBJ_SPRITE_SET, 0x24u);
    start_anim(g, 3u);
    bike_scene_hit_debris_run(g);
}

ROUTINE(bike_scene_hit_debris) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: bike_scene_hit_debris_start(g); break;
    case 2u: bike_scene_hit_debris_run(g); break;
    case 4u: bike_scene_remove(g); break;
    default: break;
    }
}

ROUTINE(bike_scene_debris_fly) {
    if (is_ahead(g, ram16(g, WRAM_CAMERA_X))) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    move_object_x(g);
    draw_on_screen(g);
}

ROUTINE(bike_scene_debris_start) {
    set_up_debris(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x24u);
    set_obj8(g, DEBRIS_KIND, random8(g) & 3u);
    start_anim(g, (uint8_t)(obj8(g, DEBRIS_KIND) + 1u));
    g->x = obj8(g, DEBRIS_KIND);
    set_obj8(g, OBJ_LAYER, table8(g, BIKE_SCENE_DEBRIS_START_LAYER, g->x));
    set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0130u));
    random(g);
    set_obj16(g, OBJ_Y, (uint16_t)((g->a & 0x3Fu) + 0x0250u));
    g->x = (uint8_t)(obj8(g, DEBRIS_KIND) * 2u);
    set_obj16(g, OBJ_X_SPEED, table16(g, BIKE_SCENE_DEBRIS_START_X_SPEED, g->x));
    if (obj8(g, DEBRIS_KIND) == 3u) {
        play_sound_here(g, 0x2Fu);
    }
    bike_scene_debris_fly(g);
}

ROUTINE(bike_scene_debris) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: bike_scene_debris_start(g); break;
    case 2u: bike_scene_debris_fly(g); break;
    case 4u: bike_scene_remove(g); break;
    default: break;
    }
}

ROUTINE(update_bike_scene) {
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    switch (g->x) {
    case 0x0u:
    case 0x2u:
    case 0x8u:
    case 0xAu: bike_scene_rider(g); break;
    case 0x4u: bike_scene_hit_debris(g); break;
    case 0x6u: bike_scene_debris(g); break;
    default: break;
    }
}
