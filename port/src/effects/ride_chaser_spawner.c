#include "common.h"

ROUTINE(update_ride_chaser_spawner) {
    if (ram8(g, WRAM_VEHICLE_ACTIVE) == 0u) {
        add_ram8(g, WRAM_VEHICLE_ACTIVE, 1);
        set_ram8(g, WRAM_VEHICLE_TYPE, 1u);
        set_ram8(g, WRAM_VEHICLE_STATE, 0u);
        set_ram8(g, 0x0CCAu, 0u);
        set_ram8(g, 0x0CCBu, 0u);
        set_ram8(g, 0x0CFBu, obj8(g, OBJ_PARAM));
        set_ram16(g, WRAM_VEHICLE_X, obj16(g, OBJ_X));
        set_ram16(g, WRAM_VEHICLE_Y, obj16(g, OBJ_Y));
    }
    remove_and_respawn(g);
}
