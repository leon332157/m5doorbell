# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(PICO_BOARD pico_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(pm5doorbell C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(receiver
        receiver/reciver.c
        )
target_include_directories(receiver PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/include # for our common lwipopts
        )
target_link_libraries(receiver
        pico_cyw43_arch_lwip_poll
        pico_lwip_mdns
        pico_stdlib
        )

pico_add_extra_outputs(receiver)
pico_enable_stdio_usb(receiver 1)

add_executable(sender 
sender/sender.c
)

target_include_directories(sender PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/include # for our common lwipopts
        )
target_link_libraries(sender
        pico_cyw43_arch_lwip_poll
        pico_lwip_mdns
        pico_stdlib

        )

        pico_add_extra_outputs(sender)
        pico_enable_stdio_usb(sender 1)
