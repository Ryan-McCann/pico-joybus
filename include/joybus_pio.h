#ifndef JOYBUS_PIO_H
#define JOYBUS_PIO_H

#include "hardware/pio.h"
#include "hardware/clocks.h"

#include "joybus_tx.pio.h"
#include "joybus_rx.pio.h"

typedef struct
{
    PIO pio;
    uint sm;
    uint pin;
    uint tx_offset;
    uint rx_offset;
} JoybusPIO;

static inline void joybus_init(JoybusPIO* jb, PIO pio, uint sm, uint pin)
{
    jb->pio = pio;
    jb->sm = sm;
    jb->pin = pin;
    
    jb->tx_offset = pio_add_program(pio, &joybus_tx_program);
    jb->rx_offset = pio_add_program(pio, &joybus_rx_program);
}

static inline void joybus_switch_tx(JoybusPIO *jb)
{
    pio_sm_set_enabled(jb->pio, jb->sm, false);
    joybus_tx_init(jb->pio, jb->sm, jb->tx_offset, jb->pin, clock_get_hz(clk_sys));
    pio_sm_set_enabled(jb->pio, jb->sm, true);
}

static inline void joybus_switch_rx(JoybusPIO *jb)
{
    pio_sm_set_enabled(jb->pio, jb->sm, false);
    joybus_rx_init(jb->pio, jb->sm, jb->rx_offset, jb->pin, clock_get_hz(clk_sys));
    pio_sm_set_enabled(jb->pio, jb->sm, true);
}
#endif
