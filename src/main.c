#include "pico/stdlib.h"
#include "tusb_config.h"
#include "tusb.h"
#include "class/hid/hid_device.h"

#include "hardware/pio.h"
#include "hardware/clocks.h"

#include "joybus_pio.h"
#include "n64.h"

#include "joybus_bits.h"

#define JOYBUS_PIN_1      2
#define JOYBUS_PIN_2      2
#define JOYBUS_PIN_3      2
#define JOYBUS_PIN_4      2

#define JOYBUS_GC_PIN_1      2
#define JOYBUS_GC_PIN_2      2
#define JOYBUS_GC_PIN_3      2
#define JOYBUS_GC_PIN_4      2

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

/**
 *  USB
 */
static inline void n64_make_report(N64 report, uint8_t out[4])
{
    uint8_t hat = 8;

    if(report.dpad_up && report.dpad_right) hat = 1;
    else if(report.dpad_right && report.dpad_down) hat = 3;
    else if(report.dpad_down && report.dpad_left) hat = 5;
    else if(report.dpad_left && report.dpad_up) hat = 7;
    else if(report.dpad_up) hat = 0;
    else if(report.dpad_right) hat = 2;
    else if(report.dpad_down) hat = 4;
    else if(report.dpad_left) hat = 6;

    out[0] =
    (uint8_t)
    (
        report.A |
        (report.B << 1) |
        (report.Z << 2) |
        (report.start << 3) |
        (report.L << 4) |
        (report.R << 5) |
        (report.C_up << 6) |
        (report.C_down << 7)
    );
    out[1] = (uint8_t)
    (
        (report.C_left) |
        (report.C_right << 1) |
        (hat << 4)
    );

    int8_t hid_x = scale_n64_axis(report.X);
    int8_t hid_y = scale_n64_axis(report.Y);

    out[2] = (uint8_t)hid_x;
    out[3] = (uint8_t)invert_i8(hid_y);
}

void n64_send_report(N64 report)
{
    if(!tud_hid_ready())
        return;
    
    uint8_t rpt[4];
    
    n64_make_report(report, rpt);
    tud_hid_report(0, rpt, sizeof rpt);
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

/**
 * Main
 */
int main()
{
    tusb_init();

    JoybusPIO jb1;

    uint sm = pio_claim_unused_sm(pio0, true);

    joybuspio_init(&jb1, pio0, sm, JOYBUS_PIN_1);

    uint32_t poll_interval_ms = 10;
    uint32_t last_joybus_poll_ms = to_ms_since_boot(get_absolute_time());

    while(true)
    {
        tud_task();

        uint32_t now = to_ms_since_boot(get_absolute_time());

        if(now - last_joybus_poll_ms >= poll_interval_ms)
        {
            last_joybus_poll_ms = now;

            joybus_try_putc(jb1.pio, jb1.sm, 7);
            joybus_try_putc(jb1.pio, jb1.sm, reverse8(0x01));
        }

        while (!pio_sm_is_rx_fifo_empty(jb1.pio, jb1.sm))
        {
            uint32_t word = pio_sm_get(jb1.pio, jb1.sm);
            N64 report = decode(word);
            usb_debug_u32("word: ", (uint32_t) word);
            n64_send_report(report);
        }
    }
}
