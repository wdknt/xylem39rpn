cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD adafruit_feather_rp2350 CACHE STRING "Pico SDK board")
include("$ENV{PICO_SDK_PATH}/pico_sdk_init.cmake")

project(rpn_mx39_keytest C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

add_executable(rpn_mx39_keytest main.c)
target_link_libraries(rpn_mx39_keytest PRIVATE pico_stdlib pico_stdio_usb)
target_compile_options(rpn_mx39_keytest PRIVATE -Wall -Wextra)
pico_enable_stdio_usb(rpn_mx39_keytest 1)
pico_enable_stdio_uart(rpn_mx39_keytest 0)
pico_add_extra_outputs(rpn_mx39_keytest)
