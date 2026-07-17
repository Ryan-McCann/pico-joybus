#ifndef TUSB_CONFIG_H
#define TUSB_CONFIG_H

#define CFG_TUD_CDC                 1
#define CFG_TUD_CDC_EP_BUFSIZE      64

#define CFG_TUD_CDC_RX_BUFSIZE      256
#define CFG_TUD_CDC_TX_BUFSIZE      256

// MCU & OS (Pico SDK usually sets CFG_TUSB_OS, but this fallback is fine)
#define CFG_TUSB_MCU OPT_MCU_RP2040
#ifndef CFG_TUSB_OS
#define CFG_TUSB_OS  OPT_OS_NONE
#endif

// Enable only the DEVICE stack
#define CFG_TUD_ENABLED 1
#define CFG_TUH_ENABLED 0

// --- Root hub ports (this is what the assert is about) ---
#define CFG_TUSB_RHPORT0_MODE (OPT_MODE_DEVICE | OPT_MODE_FULL_SPEED)
#define CFG_TUSB_RHPORT1_MODE 0

// Endpoint 0 & HID settings
#define CFG_TUD_ENDPOINT0_SIZE 64
#define CFG_TUD_HID            2
#define CFG_TUD_HID_EP_BUFSIZE 64

// TinyUSB buffer placement/alignment
#define CFG_TUSB_MEM_SECTION
#define CFG_TUSB_MEM_ALIGN __attribute__((aligned(4)))

#endif // TUSB_CONFIG_H
