#include "pico/stdlib.h"
#include "tusb_config.h"
#include "tusb.h"
#include "class/hid/hid_device.h"

#include "hardware/pio.h"
#include "hardware/clocks.h"

#include "joybus_pio.h"

#define JOYBUS_PIN      2


/**
 *  USB
 */
static inline void n64_make_report(uint16_t buttons, uint8_t hat, int8_t x, int8_t y, uint8_t out[4])
{
    out[0] = (uint8_t)(buttons & 0xFF);
    out[1] = (uint8_t)((buttons >> 8) & 0x0F) | (uint8_t)((hat & 0x0F) << 4);
    out[2] = (uint8_t)x;
    out[3] = (uint8_t)y;
}

void n64_test_press_A()
{
    if(!tud_hid_ready())
        return;
    
    uint8_t rpt[4];
    
    n64_make_report((1u << 0), 8, 0, 0, rpt);
    tud_hid_report(0, rpt, sizeof rpt);
}

/**
 * Main
 */
int main()
{
    stdio_init_all();
    
    tusb_init();
    
    JoybusPIO jb;
    
    uint sm = pio_claim_unused_sm(pio0, true);
    
    joybuspio_init(&jb, pio0, sm, JOYBUS_PIN);
    
    uint32_t poll_interval_ms = 1000;
    uint32_t last_joybus_poll_ms = to_ms_since_boot(get_absolute_time());

    while(true)
    {
        tud_task();
        
        uint32_t now = to_ms_since_boot(get_absolute_time());
        
        if(now - last_joybus_poll_ms >= poll_interval_ms)
        {
            last_joybus_poll_ms = now;
            
            joybus_putc(jb.pio, jb.sm, 8);
            joybus_putc(jb.pio, jb.sm, 0x000000FF);
            
            sleep_us(6);
            
            if(!pio_sm_is_rx_fifo_empty(jb.pio, jb.sm))
            {
                uint32_t word = pio_sm_get(jb.pio, jb.sm);
                n64_test_press_A();
            }
        }
    }
}
