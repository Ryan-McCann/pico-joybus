#include "pico/stdlib.h"
#include "tusb_config.h"
#include "tusb.h"
#include "class/hid/hid_device.h"

#include "hardware/pio.h"
#include "hardware/clocks.h"

#include "joybus_pio.h"
#include "n64.h"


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

static void usb_debug(const char *msg)
{
    if (tud_cdc_connected())
    {
        tud_cdc_write_str(msg);
        tud_cdc_write_str("\r\n");
        tud_cdc_write_flush();
    }
}

static void usb_debug_u32(const char *label, uint32_t value)
{
    char msg[64];
    snprintf(msg, sizeof(msg), "%s: 0x%08lx\r\n", label, (unsigned long)value);

    if (tud_cdc_connected())
    {
        tud_cdc_write_str(msg);
        tud_cdc_write_flush();
    }
}

static void wait_for_cdc(void)
{
    while (!tud_cdc_connected())
    {
        tud_task();
        sleep_ms(1);
    }

    // Give screen/cat/picocom a tiny moment to settle
    sleep_ms(5000);

    tud_cdc_write_str("CDC connected\r\n");
    tud_cdc_write_flush();
}

static uint8_t reverse8(uint8_t v)
{
    v = (v & 0xF0) >> 4 | (v & 0x0F) << 4;
    v = (v & 0xCC) >> 2 | (v & 0x33) << 2;
    v = (v & 0xAA) >> 1 | (v & 0x55) << 1;
    return v;
}

/**
 * Main
 */
int main()
{
    tusb_init();

    wait_for_cdc();

    usb_debug("Booted");
    usb_debug("Before PIO init");

    JoybusPIO jb;

    uint sm = pio_claim_unused_sm(pio0, true);

    joybuspio_init(&jb, pio0, sm, JOYBUS_PIN);

    uint32_t poll_interval_ms = 1000;
    uint32_t last_joybus_poll_ms = to_ms_since_boot(get_absolute_time());

    usb_debug("After PIO init");

    N64 n64;
    n64_init(&n64);

    while(true)
    {
        tud_task();

        uint32_t now = to_ms_since_boot(get_absolute_time());

        if(now - last_joybus_poll_ms >= poll_interval_ms)
        {
            last_joybus_poll_ms = now;

            joybus_try_putc(jb.pio, jb.sm, 7);
            joybus_try_putc(jb.pio, jb.sm, reverse8(0x01));

            while (!pio_sm_is_rx_fifo_empty(jb.pio, jb.sm))
            {
                uint32_t word = pio_sm_get(jb.pio, jb.sm);
                usb_debug_u32("rx", reverse8(word));
            }
        }
    }
}
