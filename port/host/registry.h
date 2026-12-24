#ifndef MMX2_REGISTRY_H
#define MMX2_REGISTRY_H

#include "machine.h"

typedef struct {
    uint32_t address;
    uint8_t m;
    uint8_t x;
    int16_t db;
    uint8_t far_call;
    uint8_t outputs;
    int32_t page;
    void (*run)(Game *g);
} RoutineEntry;

extern const RoutineEntry registry[];
extern const uint32_t registry_count;

#endif
