#include "common.h"

#define PUSH_OWNER 0x37u
#define FISHERN_TYPE 0x19u
#define FISHERN_PUSHING 8u

static void push_player(Game *g) {
    uint8_t state;
    uint16_t sub;
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    state = ram8(g, WRAM_PLAYER_SUB_STATE);
    if (state == 0x10u || state == 0x12u || state == 0x4Au || state == 0x4Cu) {
        return;
    }
    if ((ram16(g, WRAM_PLAYER_X_SPEED) | ram16(g, WRAM_PLAYER_Y_SPEED)) == 0u) {
        return;
    }
    sub = ram16(g, WRAM_PLAYER_X_SUB);
    set_ram16(g, WRAM_PLAYER_X_SUB, (uint16_t)(sub - 0x0080u));
    set_ram8(g, WRAM_PLAYER_X + 1u, (uint8_t)(ram8(g, WRAM_PLAYER_X + 1u) - (sub < 0x0080u ? 1u : 0u)));
}

ROUTINE(update_fishern_push) {
    set_obj8(g, OBJ_WEAKNESS, 0u);
    g->x = obj16(g, PUSH_OWNER);
    if (peek8(g, g->x) != 0u && peek8(g, (uint32_t)g->x + OBJ_TYPE) == FISHERN_TYPE) {
        if (peek8(g, (uint32_t)g->x + OBJ_SUB_STATE) == FISHERN_PUSHING) {
            push_player(g);
            g->x &= 0xFFu;
        }
        return;
    }
    g->x &= 0xFFu;
    remove_enemy(g);
}
