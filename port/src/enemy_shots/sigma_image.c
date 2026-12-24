#include "common.h"

#define IMAGE_SIDE 0x37u
#define IMAGE_TIMER 0x38u
#define IMAGE_COUNT 0x39u
#define IMAGE_HOME_X 0x3Eu
#define IMAGES_ARRIVED (WRAM_SCENE_VARS + 13u)
#define INTRO_CENTRE 0x0EC0u

static void spawn_pair(Game *g, uint16_t kind) {
    uint8_t side;
    add_obj8(g, IMAGE_TIMER, -1);
    if (obj8(g, IMAGE_TIMER) != 0u) {
        return;
    }
    set_obj8(g, IMAGE_TIMER, 0x0Fu);
    for (side = 0u; side < 2u; side++) {
        set_a8(g, 0x2Fu);
        g->x = kind;
        g->y = side;
        sigma_spawn_shot(g);
    }
    add_obj8(g, IMAGE_COUNT, -1);
    if (obj8(g, IMAGE_COUNT) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(update_sigma_image) {
    g->x = obj8(g, OBJ_PARAM);
    switch (g->x) {
    case 0u: sigma_flash(g); break;
    case 2u: sigma_trail_image(g); break;
    case 4u: sigma_leaving_image(g); break;
    case 6u: sigma_leaving_images(g); break;
    case 8u: sigma_joining_images(g); break;
    case 10u: sigma_joining_image(g); break;
    case 12u: sigma_intro_image(g); break;
    default: break;
    }
}

ROUTINE(sigma_flash) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sigma_flash_start(g); break;
    case 2u: sigma_flash_run(g); break;
    case 4u: sigma_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(sigma_flash_start) {
    sigma_shot_set_defaults(g);
    start_anim(g, 3u);
}

ROUTINE(sigma_flash_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: sigma_flash_open(g); break;
    case 2u: sigma_flash_wait(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(sigma_flash_open) {
    step_anim(g);
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_ram8(g, IMAGES_ARRIVED, 1u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(sigma_flash_wait) {
    if (ram8(g, IMAGES_ARRIVED) & 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(sigma_shot_remove) {
    remove_enemy(g);
}

ROUTINE(sigma_trail_image) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sigma_trail_image_start(g); break;
    case 2u: sigma_trail_image_fade(g); break;
    case 4u: sigma_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(sigma_trail_image_start) {
    sigma_shot_set_defaults(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, IMAGE_TIMER, 0x0Au);
    start_anim(g, 4u);
}

ROUTINE(sigma_trail_image_fade) {
    add_obj8(g, IMAGE_TIMER, -1);
    if (obj8(g, IMAGE_TIMER) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    sigma_image_flicker(g);
}

ROUTINE(sigma_leaving_image) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sigma_leaving_image_start(g); break;
    case 2u: sigma_leaving_image_fly(g); break;
    case 4u: sigma_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(sigma_leaving_image_start) {
    sigma_shot_set_defaults(g);
    set_obj8(g, OBJ_LAYER, 6u);
    g->x = obj8(g, IMAGE_SIDE);
    set_obj16(g, OBJ_X_SPEED, g->x != 0u ? 0xF800u : 0x0800u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, IMAGE_TIMER, 0x18u);
    start_anim(g, 4u);
    draw_on_screen(g);
}

ROUTINE(sigma_leaving_image_fly) {
    move_object(g);
    add_obj8(g, IMAGE_TIMER, -1);
    if (obj8(g, IMAGE_TIMER) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    sigma_image_flicker(g);
}

ROUTINE(sigma_leaving_images) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sigma_image_spawner_start(g); break;
    case 2u: sigma_leaving_images_run(g); break;
    case 4u: sigma_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(sigma_image_spawner_start) {
    sigma_shot_set_defaults(g);
    set_obj8(g, IMAGE_COUNT, 2u);
    set_obj8(g, IMAGE_TIMER, 1u);
}

ROUTINE(sigma_leaving_images_run) {
    spawn_pair(g, 4u);
}

ROUTINE(sigma_joining_images) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sigma_image_spawner_start(g); break;
    case 2u: sigma_joining_images_run(g); break;
    case 4u: sigma_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(sigma_joining_images_run) {
    spawn_pair(g, 0x0Au);
}

ROUTINE(sigma_joining_image) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sigma_joining_image_start(g); break;
    case 2u: sigma_joining_image_fly(g); break;
    case 4u: sigma_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(sigma_joining_image_start) {
    bool left;
    sigma_shot_set_defaults(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj16(g, IMAGE_HOME_X, obj16(g, OBJ_X));
    left = obj8(g, IMAGE_SIDE) != 0u;
    set_obj16(g, OBJ_X_SPEED, left ? 0xF800u : 0x0800u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    add_obj16(g, OBJ_X, left ? 0x80 : -0x80);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    start_anim(g, 0x0Au);
    draw_on_screen(g);
}

ROUTINE(sigma_joining_image_fly) {
    move_object(g);
    if (obj16(g, OBJ_X) == obj16(g, IMAGE_HOME_X)) {
        set_ram8(g, IMAGES_ARRIVED, (uint8_t)(ram8(g, IMAGES_ARRIVED) + 1u));
        set_obj8(g, OBJ_STATE, 4u);
    }
    sigma_image_flicker(g);
}

ROUTINE(sigma_intro_image) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: sigma_intro_image_start(g); break;
    case 2u: sigma_intro_image_fly(g); break;
    case 4u: sigma_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(sigma_intro_image_start) {
    uint8_t side;
    uint16_t speed;
    sigma_shot_set_defaults(g);
    set_obj8(g, OBJ_LAYER, 6u);
    side = obj8(g, IMAGE_SIDE) & 1u;
    set_ram16(g, 0x0000u, side);
    set_obj16(g, OBJ_X, (uint16_t)((side != 0u ? 0x0060u : 0xFFA0u) + INTRO_CENTRE));
    speed = rom16(g, SIGMA_INTRO_IMAGE_START_DATA + (obj8(g, IMAGE_SIDE) & 0xFEu));
    if (side != 0u) {
        speed = negate16(speed);
    }
    g->x = side;
    set_obj16(g, OBJ_X_SPEED, speed);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    g->y &= 0xFFu;
    start_anim(g, 0u);
    draw_on_screen(g);
}

ROUTINE(sigma_intro_image_fly) {
    uint16_t apart;
    move_object(g);
    apart = (uint16_t)(INTRO_CENTRE - obj16(g, OBJ_X));
    if (apart & 0x8000u) {
        apart = negate16(apart);
    }
    g->a = apart;
    if (apart < 8u) {
        set_obj16(g, OBJ_X, INTRO_CENTRE);
        g->a = INTRO_CENTRE;
        set_ram8(g, IMAGES_ARRIVED, (uint8_t)(ram8(g, IMAGES_ARRIVED) - 1u));
        set_obj8(g, OBJ_STATE, 4u);
    }
    draw_on_screen(g);
}

ROUTINE(sigma_shot_set_defaults) {
    set_obj8(g, OBJ_LAYER, 0u);
    set_power(g, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(sigma_image_flicker) {
    bool odd = (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
    g->x = obj8(g, IMAGE_SIDE);
    g->c = odd;
    if (odd == (g->x == 0u)) {
        draw_on_screen(g);
    }
}
