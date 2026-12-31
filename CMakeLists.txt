cmake_minimum_required(VERSION 3.28.0)

get_filename_component(CHIP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../connectedhomeip" REALPATH)
get_filename_component(GEN_DIR ${CHIP_ROOT}/zzz_generated/ REALPATH)
get_filename_component(ZAP_COMMON ${CHIP_ROOT}/examples/lighting-app/lighting-common REALPATH)

list(APPEND ZEPHYR_EXTRA_MODULES ${CHIP_ROOT}/config/zephyr/chip-module)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(OpenThermoMatter)

include(${CHIP_ROOT}/config/zephyr/app/enable-gnu-std.cmake)
include(${CHIP_ROOT}/src/app/chip_data_model.cmake)

target_include_directories(app PRIVATE
    include
    ${GEN_DIR}/app-common
)

target_sources(app PRIVATE src/main.cpp)

chip_configure_data_model(app
    ZAP_FILE ${ZAP_COMMON}/lighting-app.zap
)