#pragma once
#include <stdint.h>

typedef enum {
    DIR_NONE = 0,
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

void      input_init();
void      input_update();
uint8_t   input_getMask();
uint8_t   input_getFreshMask();
Direction input_getDirection();
bool      input_heldFor(uint8_t bit, uint32_t ms); // true if bit held >= ms
