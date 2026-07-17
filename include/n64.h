#pragma once

#include "joybus_bits.h"

typedef struct
{
    uint8_t A;
    uint8_t B;
    uint8_t start;
    uint8_t L;
    uint8_t R;
    uint8_t Z;
    uint8_t C_up;
    uint8_t C_down;
    uint8_t C_left;
    uint8_t C_right;
    uint8_t dpad_up;
    uint8_t dpad_down;
    uint8_t dpad_left;
    uint8_t dpad_right;
    int8_t X;
    int8_t Y;
} N64;

N64 n64_decode(uint32_t rx)
{
    N64 report;
    report.A            = rx & 1;
    report.B            = (rx >> 1) & 1;
    report.Z            = (rx >> 2) & 1;
    report.start        = (rx >> 3) & 1;
    report.dpad_up      = (rx >> 4) & 1;
    report.dpad_down    = (rx >> 5) & 1;
    report.dpad_left    = (rx >> 6) & 1;
    report.dpad_right   = (rx >> 7) & 1;

    report.L            = (rx >> 10) & 1;
    report.R            = (rx >> 11) & 1;
    report.C_up         = (rx >> 12) & 1;
    report.C_down       = (rx >> 13) & 1;
    report.C_left       = (rx >> 14) & 1;
    report.C_right      = (rx >> 15) & 1;

    report.X            = (int8_t)reverse8((rx >> 16) & 0xFF);
    report.Y            = (int8_t)reverse8((rx >> 24) & 0xFF);

    return report;
}
