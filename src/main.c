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


/**
 * Main
 */
int main()
{
    stdio_init_all();
    
    tusb_init();
    
    JoybusPIO jb;
    
    uint sm = pio_claim_unused_sm(pio0, true);
    
    joybus_init(&jb, pio0, sm, JOYBUS_PIN);
    
    uint32_t poll_interval_ms = 1000;
    uint32_t last_joybus_poll_ms = to_ms_since_boot(get_absolute_time());

    while(true)
    {
        tud_task();
        
        uint32_t now = to_ms_since_boot(get_absolute_time());
        
        if(now - last_joybus_poll_ms >= poll_interval_ms)
        {
            last_joybus_poll_ms = now;
            
            printf("Transmitting\n");
            joybus_switch_tx(&jb);
            
            joybus_tx_putc(jb.pio, jb.sm, 0xFF);
            
            while (!pio_interrupt_get(jb.pio, 0));
            
            pio_interrupt_clear(jb.pio, 0);
            
            sleep_us(6);
            
            printf("Receiving\n");
            joybus_switch_rx(&jb);
            
            if(!pio_sm_is_rx_fifo_empty(jb.pio, jb.sm))
            {
                uint32_t word = pio_sm_get(jb.pio, jb.sm);
                printf("%08lx\n", word);
            }
        }
    }
}
