#include "common.h"

#define TELEPORT_TIMER OBJ_DAMAGE
#define TELEPORT_DELAY OBJ_GROUP

ROUTINE(update_boss_teleporter) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj16(g, OBJ_HITBOX, (uint16_t)UPDATE_BOSS_TELEPORTER_HITBOX);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: boss_teleporter_wait(g); break;
    case 2u: boss_teleporter_land(g); break;
    case 4u: boss_teleporter_jitter(g); break;
    case 6u: boss_teleporter_send(g); break;
    default: break;
    }
}

ROUTINE(boss_teleporter_wait) {
    uint8_t bit = rom8(g, BOSS_TELEPORTER_WAIT_DATA + obj8(g, OBJ_PARAM));
    if ((bit & ram8(g, WRAM_REMATCHES_WON)) != 0u || ram8(g, WRAM_PLAYER_CONTACT_IMMUNE) != 0u) {
        return;
    }
    g->x = 0x09D8u;
    check_overlap(g);
    if (!g->c) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y));
    player_enter_door(g);
}

ROUTINE(boss_teleporter_land) {
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 0x04u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, TELEPORT_TIMER, 0u);
        uint16_t camera = ram16(g, WRAM_CAMERA_X);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, camera);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, camera);
    }
}

static void jitter_player(Game *g) {
    uint16_t offset = obj8(g, TELEPORT_TIMER);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        offset = (uint16_t)(0u - offset);
    }
    set_ram16(g, WRAM_PLAYER_X, (uint16_t)(offset + obj16(g, OBJ_X)));
}

ROUTINE(boss_teleporter_jitter) {
    add_obj8(g, TELEPORT_TIMER, 1);
    if (obj8(g, TELEPORT_TIMER) < 0x18u) {
        jitter_player(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, TELEPORT_DELAY, 0x18u);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 0u);
    boss_teleporter_spawn_flash(g);
}

ROUTINE(boss_teleporter_send) {
    add_obj8(g, TELEPORT_DELAY, -1);
    if (obj8(g, TELEPORT_DELAY) != 0u) {
        jitter_player(g);
        return;
    }
    set_ram8(g, WRAM_CHECKPOINT, obj8(g, OBJ_PARAM));
    set_ram8(g, WRAM_STAGE_END, 0x80u);
}

ROUTINE(boss_teleporter_spawn_flash) {
    find_effect_slot(g);
    if (g->z) {
        set_slot8(g, g->x, OBJ_ACTIVE, (uint8_t)(slot8(g, g->x, OBJ_ACTIVE) + 1u));
        set_slot8(g, g->x, OBJ_TYPE, 0x10u);
        set_slot8(g, g->x, OBJ_PARAM, 0x2Cu);
        set_slot8(g, g->x, OBJ_SUB_STATE, 0x1Au);
        set_slot8(g, g->x, OBJ_ATTR, 0x30u);
    }
}
