# sdlpcw: the Amstrad PCW 8256 and 8512 with SDL 3.
#
#   cmake -S . -B build -G Ninja && cmake --build build
#   build/sdlpcw --help
#
# The PCW itself is esp32pcw's (../esp32pcw/components/pcw, platform
# independent), the runtime sdlemu's (../sdlemu), the Z80 and the uPD765
# esp32emu's (../esp32emu): all four cloned side by side.
cmake_minimum_required(VERSION 3.20)
project(sdlpcw C)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

set(ESP32PCW_DIR "${CMAKE_CURRENT_LIST_DIR}/../esp32pcw" CACHE PATH "esp32pcw checkout: the PCW")
if(NOT EXISTS "${ESP32PCW_DIR}/components/pcw/include/pcw.h")
    message(FATAL_ERROR "No esp32pcw at ${ESP32PCW_DIR}: clone github.com/rlucencic/esp32pcw beside sdlpcw")
endif()

add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../sdlemu" sdlemu)

file(GLOB PCW_SOURCES CONFIGURE_DEPENDS "${ESP32PCW_DIR}/components/pcw/*.c")
add_executable(sdlpcw
    src/main.c
    src/settings.c
    ${PCW_SOURCES})
target_include_directories(sdlpcw PRIVATE
    src
    "${ESP32PCW_DIR}/components/pcw/include"
    "${ESP32PCW_DIR}/components/pcw")
# The Z80 in T-states without contention (the PCW has no wait states), as
# esp32pcw's sdkconfig.defaults (CONFIG_Z80_TIMING_TSTATES)
target_compile_definitions(sdlpcw PRIVATE CONFIG_Z80_TIMING_TSTATES=1)
sdlemu_add_cores(sdlpcw z80 upd765 diskspace)
target_link_libraries(sdlpcw PRIVATE sdlemu)
target_compile_options(sdlpcw PRIVATE -Wall -Wextra -Wno-unused-parameter)

install(TARGETS sdlpcw)
