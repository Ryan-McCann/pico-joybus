#pragma once

#include <stdint.h>
#include <limits.h>

static uint8_t reverse8(uint8_t v)
{
    v = (v & 0xF0) >> 4 | (v & 0x0F) << 4;
    v = (v & 0xCC) >> 2 | (v & 0x33) << 2;
    v = (v & 0xAA) >> 1 | (v & 0x55) << 1;
    return v;
}

static int8_t clamp_axis(int16_t v)
{
    if (v > 127) return 127;
    if (v < -127) return -127;
    return (int8_t)v;
}

static int8_t scale_n64_axis(int8_t v)
{
    const int16_t max = 84;   // tune this; 84 gives ~0.66 -> 1.0
    const int16_t deadzone = 3;

    if (v >= -deadzone && v <= deadzone)
        return 0;

    return clamp_axis((int16_t)v * 127 / max);
}

static inline int8_t invert_i8(int8_t v)
{
    if( v == INT8_MIN) return INT8_MAX;
    return (int8_t)-v;
}
