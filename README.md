# Pico Joybus USB Adapter

Firmware for interfacing Nintendo 64 and GameCube controllers with a computer over USB using a Raspberry Pi Pico-family microcontroller.

The project implements the timing-sensitive Joybus protocol using programmable I/O (PIO), then translates controller responses into USB HID gamepad reports using TinyUSB.

## Features

- Separate PIO implementations for N64 and GameCube communication.
- Independent HID interfaces for the two controller types.
- Mapping of controller buttons, directional pads and analog inputs into HID reports.
- Nominal 10 ms controller polling interval in the current firmware.
- USB CDC diagnostic helpers for development and troubleshooting.

## Architecture

```text
N64 controller      → PIO 0 → Decode N64 response      ┐
                                                        ├→ TinyUSB HID → Host PC
GameCube controller → PIO 1 → Decode GameCube response ┘
```

PIO handles the wire protocol independently of the main application loop. The C application schedules polls, reads received data from the PIO FIFOs, decodes controller states, and constructs reports for the USB host.

| Path | Purpose |
| --- | --- |
| `src/joybus.pio` | N64 PIO protocol implementation |
| `src/joybus_gc.pio` | GameCube PIO protocol implementation |
| `src/main.c` | Controller polling and HID report mapping |
| `src/usb_descriptors.c` | USB device and HID descriptor definitions |
| `include/` | Protocol data structures and configuration |
| `CMakeLists.txt` | Pico SDK build configuration |

## Building

Requirements: Raspberry Pi Pico SDK (including its submodules), CMake, a compatible Arm embedded toolchain, and the build tool required by your CMake generator.

```sh
git clone https://github.com/Ryan-McCann/pico-joybus.git
cd pico-joybus
cmake -S . -B build -DPICO_SDK_PATH=/path/to/pico-sdk
cmake --build build
```

Select the appropriate `PICO_BOARD` for your target if required. The build currently links `pico_cyw43_arch_none`, so check board/SDK compatibility before targeting a non-wireless Pico. Flash the generated UF2 using the board's BOOTSEL mode once the build succeeds.

## Hardware and testing

The current application initializes one N64 interface on GPIO 2 and one GameCube interface on GPIO 3. Before connecting a controller, verify its connector pinout, power requirements, common ground and signal voltage against the hardware in use. GPIO assignments alone are not a complete wiring diagram.

After flashing, use a host gamepad tester to check enumeration, buttons, D-pad directions and analog axis behavior individually.

## Development status

Experimental firmware. The current loop initializes one controller interface of each type; additional port definitions do not imply that multiple controllers of each type are implemented. Currently only a standard N64 controller has been fully tested. Full controller/accessory compatibility and analog mappings should be validated on hardware.
