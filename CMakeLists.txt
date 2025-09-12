cmake_minimum_required(VERSION 3.10)

project(pico-joybus LANGUAGES C)

add_executable(pico-joybus main.c)

install(TARGETS pico-joybus RUNTIME DESTINATION bin)
