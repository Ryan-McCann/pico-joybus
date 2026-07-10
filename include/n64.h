#include <stdint.h>
#include <stdbool.h>

typedef struct
{
    bool A;
    bool B;
    bool start;
    bool L;
    bool R;
    bool Z;
    bool C_up;
    bool C_down;
    bool C_left;
    bool C_right;
    bool dpad_up;
    bool dpad_down;
    bool dpad_left;
    bool dpad_right;
    int8_t X;
    int8_t Y;
} N64;

static inline void n64_init(N64* n64)
{
    n64->A = false;
    n64->B = false;
    n64->start = false;
    n64->L = false;
    n64->R = false;
    n64->Z = false;
    n64->C_up = false;
    n64->C_down = false;
    n64->C_left = false;
    n64->C_right = false;
    n64->dpad_up = false;
    n64->dpad_down = false;
    n64->dpad_left = false;
    n64->dpad_right = false;
    n64->X = 0;
    n64->Y = 0;
}
