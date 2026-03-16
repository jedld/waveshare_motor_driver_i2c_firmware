cmake_minimum_required(VERSION 3.13)

# Target the Pi Pico 2 (RP2350)
set(PICO_BOARD pico2 CACHE STRING "Board type")

include(pico_sdk_import.cmake)

project(pico_motor_driver_slave C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(pico_motor_driver_slave
    src/main.c
    src/pca9685.c
    src/motor_control.c
    src/i2c_slave_handler.c
)

target_include_directories(pico_motor_driver_slave PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/src
)

target_link_libraries(pico_motor_driver_slave
    pico_stdlib
    hardware_i2c
    pico_i2c_slave
    m
)

# Enable USB serial for debug output
pico_enable_stdio_usb(pico_motor_driver_slave 1)
pico_enable_stdio_uart(pico_motor_driver_slave 0)

# Generate .uf2 file for drag-and-drop flashing
pico_add_extra_outputs(pico_motor_driver_slave)
