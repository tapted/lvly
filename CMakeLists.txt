# lvly — Modern C++26 zero-overhead value-handle wrapper library for LVGL v9.6+
#
# Dual-mode CMakeLists.txt:
#   1. ESP-IDF component  (when ESP_PLATFORM is set)
#   2. Host / desktop CMake static library (`lvly::lvly`) with optional headless
#      unit tests (`-DLVLY_BUILD_TESTS=ON`, default ON when built standalone).

if(NOT ESP_PLATFORM)
    cmake_minimum_required(VERSION 3.24)
    if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
        project(lvly VERSION 0.1.0 LANGUAGES C CXX)
    endif()
endif()

set(LVLY_SRCS
    # Core handle, callback packing, timers, containers, screens
    "src/lvly/callback.cpp"
    "src/lvly/container.cpp"
    "src/lvly/delayed_event.cpp"
    "src/lvly/fmt.cpp"
    "src/lvly/obj.cpp"
    "src/lvly/object.cpp"
    "src/lvly/screen.cpp"

    # 1:1 LVGL widgets (header-only widgets omitted; each TU is #if LV_USE_* guarded)
    "src/lvly/arc.cpp"
    "src/lvly/button.cpp"
    "src/lvly/canvas.cpp"
    "src/lvly/image.cpp"
    "src/lvly/label.cpp"
    "src/lvly/roller.cpp"
    "src/lvly/table.cpp"

    # Composite widgets
    "src/lvly/composite/arc_button.cpp"
    "src/lvly/composite/bevel_arc_button.cpp"
    "src/lvly/composite/confirm_modal.cpp"
    "src/lvly/composite/epd_menu.cpp"
    "src/lvly/composite/label_switch.cpp"
    "src/lvly/composite/led_ring.cpp"
    "src/lvly/composite/neon_arc_button.cpp"
    "src/lvly/composite/page_menu.cpp"
    "src/lvly/composite/slider_button.cpp"
    "src/lvly/composite/spinbox.cpp"
)

# ==============================================================================
# Mode 1: ESP-IDF Component
# ==============================================================================
if(ESP_PLATFORM)
    idf_component_register(
        SRCS ${LVLY_SRCS}
        INCLUDE_DIRS "src"
        REQUIRES lvgl heap
    )

    if(CMAKE_BUILD_EARLY_EXPANSION)
        return()
    endif()

    target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Wunused)
    return()
endif()

# ==============================================================================
# Mode 2: Standalone / Host CMake Library
# ==============================================================================
set(LVLY_IS_TOP_LEVEL OFF)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(LVLY_IS_TOP_LEVEL ON)
endif()

option(LVLY_BUILD_TESTS "Build lvly standalone headless unit tests" ${LVLY_IS_TOP_LEVEL})
option(LVLY_ENABLE_SANITIZERS "Enable ASan + UBSan on lvly test targets" ON)

# Resolve LVGL: reuse consumer's target if present, otherwise fetch headless LVGL v9.6.
set(LVLY_LVGL_TARGET "")
if(TARGET lvgl::lvgl)
    set(LVLY_LVGL_TARGET lvgl::lvgl)
elseif(TARGET lvgl)
    set(LVLY_LVGL_TARGET lvgl)
elseif(LVLY_BUILD_TESTS OR LVLY_IS_TOP_LEVEL)
    include(FetchContent)
    set(LV_CONF_BUILD_DISABLE_EXAMPLES ON CACHE BOOL "" FORCE)
    set(LV_CONF_BUILD_DISABLE_DEMOS ON CACHE BOOL "" FORCE)
    set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
    set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_LIST_DIR}/tests/lv_conf.h" CACHE PATH "Path to lv_conf.h")
    set(LV_BUILD_LVGL_H_SIMPLE_INCLUDE ON CACHE BOOL "" FORCE)
    FetchContent_Declare(
        lvgl
        GIT_REPOSITORY https://github.com/lvgl/lvgl.git
        GIT_TAG        v9.6.0
    )
    FetchContent_MakeAvailable(lvgl)
    target_compile_definitions(lvgl PUBLIC LV_LVGL_H_INCLUDE_SIMPLE=1)
    set(LVLY_LVGL_TARGET lvgl::lvgl)
else()
    message(FATAL_ERROR "lvly requires an existing 'lvgl' or 'lvgl::lvgl' CMake target.")
endif()

add_library(lvly STATIC ${LVLY_SRCS})
add_library(lvly::lvly ALIAS lvly)

target_compile_features(lvly PUBLIC cxx_std_26)
target_include_directories(lvly PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/src>
)
target_link_libraries(lvly PUBLIC ${LVLY_LVGL_TARGET})
target_compile_options(lvly PRIVATE -Wall -Wextra -Wunused)

if(LVLY_BUILD_TESTS)
    include(CTest)
    add_subdirectory(tests)
endif()
