#pragma once

#include "joybus_bits.h"

typedef struct
{
    uint8_t A;
    uint8_t B;
    uint8_t X;
    uint8_t Y;
    uint8_t start;
    uint8_t L;
    uint8_t R;
    uint8_t Z;
    uint8_t dpad_up;
    uint8_t dpad_down;
    uint8_t dpad_left;
    uint8_t dpad_right;
    int8_t LX;
    int8_t LY;
    int8_t CX;
    int8_t CY;
} GC;

GC decode(uint32_t rx)
{
    GC report;
    report.A            = rx & 1;
    report.B            = (rx >> 1) & 1;
    report.X            = (int8_t)reverse8((rx >> 16) & 0xFF);
    report.Z            = (rx >> 2) & 1;
    report.start        = (rx >> 3) & 1;
    report.dpad_up      = (rx >> 4) & 1;
    report.dpad_down    = (rx >> 5) & 1;
    report.dpad_left    = (rx >> 6) & 1;
    report.dpad_right   = (rx >> 7) & 1;

    report.L            = (rx >> 10) & 1;
    report.R            = (rx >> 11) & 1;

    return report;
}
