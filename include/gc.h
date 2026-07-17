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
    int8_t LA;
    int8_t RA;
} GC;

GC gc_decode(uint32_t rx, uint32_t rx2)
{
    GC report;

    report.LY           = (int8_t)reverse8((rx >> 24) & 0xFF);
    report.LX           = (int8_t)reverse8((rx >> 16) & 0xFF);
    report.dpad_up      = (rx >> 12) & 1;
    report.dpad_down    = (rx >> 13) & 1;
    report.dpad_left    = (rx >> 15) & 1;
    report.dpad_right   = (rx >> 14) & 1;
    report.Z            = (rx >> 11) & 1;
    report.R            = (rx >> 10) & 1;
    report.L            = (rx >> 9) & 1;
    report.A            = (rx >> 7) & 1;
    report.B            = (rx >> 6) & 1;
    report.X            = (rx >> 5) & 1;
    report.Y            = (rx >> 4) & 1;
    report.start        = (rx >> 3) & 1;

    report.RA           = (int8_t)reverse8((rx2 >> 24) & 0xFF);
    report.LA           = (int8_t)reverse8((rx2 >> 16) & 0xFF);
    report.CY           = (int8_t)reverse8((rx2 >>  8) & 0xFF);
    report.CX           = (int8_t)reverse8((rx2      ) & 0xFF);

    return report;
}
