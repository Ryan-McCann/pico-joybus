cmake_minimum_required(VERSION 3.10)

include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(pico-joybus LANGUAGES C CXX ASM)

pico_sdk_init()

add_executable(${PROJECT_NAME}
    src/main.c
    src/usb_descriptors.c
)

pico_generate_pio_header(${PROJECT_NAME} ${CMAKE_CURRENT_LIST_DIR}/src/joybus.pio)
pico_generate_pio_header(${PROJECT_NAME} ${CMAKE_CURRENT_LIST_DIR}/src/joybus_gc.pio)

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/include ${CMAKE_CURRENT_BINARY_DIR})

set(TUSB_CFG "${CMAKE_CURRENT_LIST_DIR}/include/tusb_config.h")

target_compile_definitions(${PROJECT_NAME} PUBLIC PICO_TUSB_CONFIG_HEADER="${TUSB_CFG}")

target_link_libraries(${PROJECT_NAME}
    pico_stdlib
    tinyusb_device
    tinyusb_board
    hardware_pio
    pico_cyw43_arch_none
)

pico_enable_stdio_usb(${PROJECT_NAME} 0)
pico_enable_stdio_uart(${PROJECT_NAME} 1)

pico_add_extra_outputs(${PROJECT_NAME})
