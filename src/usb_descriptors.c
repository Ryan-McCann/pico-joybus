#include "tusb_config.h"
#include "tusb.h"
#include "class/hid/hid_device.h"

tusb_desc_device_t const desc_device =
{
    .bLength            = sizeof(tusb_desc_device_t),
    .bDescriptorType    = TUSB_DESC_DEVICE,
    .bcdUSB             = 0x0200,
    .bDeviceClass       = 0x00,
    .bDeviceSubClass    = 0x00,
    .bDeviceProtocol    = 0x00,
    .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,

    .idVendor           = 0xCafe,
    .idProduct          = 0x4001,
    .bcdDevice          = 0x0100,

    .iManufacturer      = 0x01,
    .iProduct           = 0x02,
    .iSerialNumber      = 0x03,

    .bNumConfigurations = 0x01
};

uint8_t const* tud_descriptor_device_cb(void)
{
    return (uint8_t const*) &desc_device;
}

static const uint8_t hid_report_descriptor[] =
{
    0x05, 0x01,             // Usage Page (Generic Desktop)
    0x09, 0x05,             // Usage (Game Pad)
    0xA1, 0x01,             // Collection (Application)
    
    // Buttons
    0x05, 0x09,             // Usage Page (Button)
    0x19, 0x01,             // Usage Minimum (Button 1)
    0x29, 0x0C,             // Usage Maximum (Button 12)
    0x15, 0x00,             // Logical Minimum (0)
    0x25, 0x01,             // Logical Maximum (1)
    0x75, 0x01,             // Report Size (1)
    0x95, 0x0C,             // Report Count (12)
    0x81, 0x02,             // Input
    
    0x05, 0x01,             // Usage Page (Generic Desktop)
    0x09, 0x39,             // Usage (Hat Switch)
    0x15, 0x00,             // Logical Min (0)
    0x25, 0x07,             // Logical Max (7)
    0x35, 0x00,             // Physical Min (0)
    0x46, 0x3B, 0x01,       // Physical Max (315)
    0x65, 0x14,             // Unit (Degrees)
    0x75, 0x04,             // Report Size (4)
    0x95, 0x01,             // Report Count (1)
    0x81, 0x42,             // Input (Data,Var,Abs,NullState) // 8 = neutral
    
    0x09, 0x30,             // Usage (X)
    0x09, 0x31,             // Usage (Y)
    0x15, 0x81,             // Logical Minimum (-127)
    0x25, 0x7F,             // Logical Maximum (+127)
    0x75, 0x08,             // Report Size (8)
    0x95, 0x02,             // Report Count (2)
    0x81, 0x02,             // Input (Data, Var, Abs) ; X, Y Bytes
    
    0xC0                    // End Collection
};

uint8_t const * tud_hid_descriptor_report_cb(uint8_t instance)
{
    (void) instance;
    return hid_report_descriptor;
}

uint16_t tud_hid_get_report_cb(uint8_t itf, uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen)
{
    (void) itf; (void) report_id; (void) report_type; (void) buffer; (void) reqlen;
    return 0;
}

void tud_hid_set_report_cb(uint8_t itf, uint8_t report_id, hid_report_type_t report_type, uint8_t const* buffer, uint16_t bufsize)
{
    (void) itf; (void) report_id; (void) report_type; (void) buffer; (void) bufsize;
}

// --- Interface numbers ---
enum {
    ITF_NUM_CDC,        // CDC control
    ITF_NUM_CDC_DATA,   // CDC data
    ITF_NUM_HID,        // your HID
    ITF_COUNT
};

// --- Endpoints ---
// FS endpoints. Avoid clashes: CDC uses 0x81 notif, 0x02 OUT, 0x82 IN.
// Move HID to 0x83 IN.
#define EPNUM_CDC_NOTIF   0x81
#define EPNUM_CDC_OUT     0x02
#define EPNUM_CDC_IN      0x82
#define EPNUM_HID         0x83  // was 0x81 before; changed to avoid CDC conflict

// --- Total length ---
#define CONFIG_TOTAL_LEN (TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN + TUD_HID_DESC_LEN)

// --- Configuration descriptor ---
uint8_t const desc_configuration[] = {
    // config number, interface count, string index, total length, attributes, power (mA)
    TUD_CONFIG_DESCRIPTOR(1, ITF_COUNT, 0, CONFIG_TOTAL_LEN, TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP, 100),
    
    // CDC: IAD (control + data), 2 interfaces
    //   itf num (control), str idx,
    //   EP notif addr, size, interval,
    //   itf num (data), str idx,
    //   EP OUT addr, EP IN addr, packet size
    TUD_CDC_DESCRIPTOR(ITF_NUM_CDC, 0, EPNUM_CDC_NOTIF, 8, EPNUM_CDC_OUT, EPNUM_CDC_IN, 64),
    
    // HID: itf num, str idx, boot proto, report desc len, EP IN addr, size, poll interval
    TUD_HID_DESCRIPTOR(ITF_NUM_HID, 0, 0, sizeof(hid_report_descriptor), EPNUM_HID, 64, 1),
};

uint8_t const * tud_descriptor_configuration_cb(uint8_t index)
{
    (void) index;
    return desc_configuration;
}

char const* string_desc[] = 
{
    (const char*)0,
    "Ryan McCann",
    "N64 Controller (HID)",
    "0001",
    "Config",
    "HID Interface"
};

static uint16_t _desc_str[32];

uint16_t const* tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    (void) langid;
    
    if(!index)
    {
        _desc_str[0] = (TUSB_DESC_STRING << 8) | (2+2);
        _desc_str[1] = 0x0409;
        return _desc_str;
    }
    
    if (index >= (sizeof(string_desc) / sizeof(string_desc[0])))
        return NULL;
    
    const char* str = string_desc[index];
    uint8_t len = 0;
    while(str[len] && len < 31)
    {
        _desc_str[1+len] = str[len];
        len++;
    }
    
    _desc_str[0] = (TUSB_DESC_STRING << 8) | (2*(1+len));
    
    return _desc_str;
}
