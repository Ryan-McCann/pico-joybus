#include "pico/stdlib.h"
#include "tusb_config.h"
#include "tusb.h"
#include "class/hid/hid_device.h"

#include "hardware/pio.h"
#include "hardware/clocks.h"

#include "joybus_pio.h"
#include "joybus_gc_pio.h"
#include "n64.h"
#include "gc.h"

#include "joybus_bits.h"

#define JOYBUS_PIN_1      2
#define JOYBUS_PIN_2      2
#define JOYBUS_PIN_3      2
#define JOYBUS_PIN_4      2

#define JOYBUS_GC_PIN_1      3
#define JOYBUS_GC_PIN_2      2
#define JOYBUS_GC_PIN_3      2
#define JOYBUS_GC_PIN_4      2

enum
{
    HID_INSTANCE_N64 = 0,
    HID_INSTANCE_GC
};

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

static void usb_debug_bytes
(
    const char *label,
    const void *data,
    size_t length
)
{
    const uint8_t *bytes = (const uint8_t *)data;
    char msg[128];

    int written = snprintf(msg, sizeof(msg), "%s:", label);

    for (size_t i = 0; i < length && written > 0 && (size_t)written < sizeof(msg); i++)
    {
        int result = snprintf(
            msg + written,
            sizeof(msg) - (size_t)written,
                            " %02X",
                            bytes[i]
        );

        if (result < 0)
            return;

        written += result;
    }

    if ((size_t)written < sizeof(msg) - 2)
    {
        msg[written++] = '\r';
        msg[written++] = '\n';
        msg[written] = '\0';
    }

    if (tud_cdc_connected())
    {
        tud_cdc_write(msg, (uint32_t)written);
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

typedef struct __attribute__((packed))
{
    uint8_t buttons;
    uint8_t hat;
    uint8_t lx;
    uint8_t ly;
    uint8_t cx;
    uint8_t cy;
    uint8_t lt;
    uint8_t rt;
} gc_hid_report_t;

static inline void gc_make_report(GC report, gc_hid_report_t *out)
{
    *out = (gc_hid_report_t){0};
    out->hat = 8;

    if(report.dpad_up && report.dpad_right) out->hat = 1;
    else if(report.dpad_right && report.dpad_down) out->hat = 3;
    else if(report.dpad_down && report.dpad_left) out->hat = 5;
    else if(report.dpad_left && report.dpad_up) out->hat = 7;
    else if(report.dpad_up) out->hat = 0;
    else if(report.dpad_right) out->hat = 2;
    else if(report.dpad_down) out->hat = 4;
    else if(report.dpad_left) out->hat = 6;

    out->buttons =
        (report.A           << 0) |
        (report.B           << 1) |
        (report.X           << 2) |
        (report.Y           << 3) |
        (report.start       << 4) |
        (report.Z           << 5) |
        (report.L           << 6) |
        (report.R           << 7);

    out->lx = report.LX;
    out->ly = 255u - report.LY;

    out->cx = report.CX;
    out->cx = 255u - report.CY;

    out->lt = report.LA;
    out->rt = report.RA;
}

void n64_send_report(N64 report)
{
    if(!tud_hid_n_ready(HID_INSTANCE_N64))
        return;
    
    uint8_t rpt[4];
    
    n64_make_report(report, rpt);
    tud_hid_n_report(HID_INSTANCE_N64, 0, rpt, sizeof rpt);
}

void gc_send_report(GC report)
{
    if(!tud_hid_n_ready(HID_INSTANCE_GC))
        return;

    gc_hid_report_t rpt;

    gc_make_report(report, &rpt);

    tud_hid_n_report(HID_INSTANCE_GC, 0, &rpt, sizeof(rpt));
}

static void reset_joybus_sm(PIO pio, uint sm, uint entry)
{
    pio_sm_set_enabled(pio, sm, false);

    pio_sm_clear_fifos(pio, sm);
    pio_sm_restart(pio, sm);

    pio_sm_exec(pio, sm, pio_encode_jmp(entry));
    pio_sm_set_enabled(pio, sm, true);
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
    JoybusGCPIO jbgc1;

    uint sm = pio_claim_unused_sm(pio0, true);
    uint sm2 = pio_claim_unused_sm(pio1, true);

    joybuspio_init(&jb1, pio0, sm, JOYBUS_PIN_1);
    joybuspio_gc_init(&jbgc1, pio1, sm2, JOYBUS_GC_PIN_1);

    uint32_t poll_interval_ms = 10;
    uint32_t last_joybus_poll_ms = to_ms_since_boot(get_absolute_time());

    joybus_try_putc(jb1.pio, jb1.sm, 7);
    joybus_try_putc(jb1.pio, jb1.sm, reverse8(0xFF));

    uint32_t reset = ((uint32_t)reverse8(0x42)      ) |
                     ((uint32_t)reverse8(0x00) <<  8) |
                     ((uint32_t)reverse8(0x00) << 16);

    joybus_try_putc(jbgc1.pio, jbgc1.sm, 23);
    joybus_gc_try_putc(jbgc1.pio, jbgc1.sm, reset);

    sleep_us(1000);

    reset_joybus_sm(jb1.pio, jb1.sm, jb1.offset);
    reset_joybus_sm(jbgc1.pio, jbgc1.sm, jbgc1.offset);

    while(true)
    {
        tud_task();

        uint32_t now = to_ms_since_boot(get_absolute_time());

        if(now - last_joybus_poll_ms >= poll_interval_ms)
        {
            last_joybus_poll_ms = now;

            joybus_try_putc(jb1.pio, jb1.sm, 7);
            joybus_try_putc(jb1.pio, jb1.sm, reverse8(0x01));

            joybus_gc_try_putc(jbgc1.pio, jbgc1.sm, 23);

            uint32_t command = ((uint32_t)reverse8(0x40)      ) |
                               ((uint32_t)reverse8(0x03) << 8 ) |
                               ((uint32_t)reverse8(0x00) << 16);

            joybus_gc_try_putc(jbgc1.pio, jbgc1.sm, command);
        }

        while (!pio_sm_is_rx_fifo_empty(jb1.pio, jb1.sm))
        {
            uint32_t word = pio_sm_get(jb1.pio, jb1.sm);
            N64 report = n64_decode(word);
            n64_send_report(report);
        }

        while (pio_sm_get_rx_fifo_level(jbgc1.pio, jbgc1.sm) >= 2)
        {
            uint32_t word1 = pio_sm_get(jbgc1.pio, jbgc1.sm);
            uint32_t word2 = pio_sm_get(jbgc1.pio, jbgc1.sm);

            GC report = gc_decode(word1, word2);
            gc_send_report(report);
        }
    }
}
