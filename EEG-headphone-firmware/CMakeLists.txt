cmake_minimum_required(VERSION 3.16)

set(PICO_BOARD eeg_headphone)
list(APPEND PICO_BOARD_HEADER_DIRS "${CMAKE_CURRENT_LIST_DIR}/boards")

if(NOT DEFINED PICO_SDK_PATH)
    set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}")
endif()
if(NOT EXISTS "${PICO_SDK_PATH}/external/pico_sdk_import.cmake")
    message(FATAL_ERROR "Set PICO_SDK_PATH to your Pico SDK checkout (2.x).")
endif()
include("${PICO_SDK_PATH}/external/pico_sdk_import.cmake")

project(eeg_headphone C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

add_executable(eeg_headphone src/main.c src/ads1299.c src/ads1299_frame.c)
target_link_libraries(eeg_headphone pico_stdlib hardware_spi hardware_sync)
target_compile_options(eeg_headphone PRIVATE -Wall -Wextra)
pico_enable_stdio_usb(eeg_headphone 1)
pico_enable_stdio_uart(eeg_headphone 0)
pico_add_extra_outputs(eeg_headphone)
