cmake_minimum_required(VERSION 3.28.0)

get_filename_component(CHIP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../connectedhomeip" REALPATH)
get_filename_component(GEN_DIR ${CHIP_ROOT}/zzz_generated/ REALPATH)

list(APPEND ZEPHYR_EXTRA_MODULES ${CHIP_ROOT}/config/zephyr/chip-module)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(OpenHVAC)

target_include_directories(app PRIVATE
    include
    ${GEN_DIR}/app-common
)

target_sources(app PRIVATE src/main.cpp)
