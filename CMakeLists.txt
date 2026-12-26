# lvly — Modern C++26 zero-overhead value-handle wrapper library for LVGL v9.6+
#
# Dual-mode CMakeLists.txt:
#   1. ESP-IDF component  (when ESP_PLATFORM is set)
#   2. Host / desktop CMake static library (`lvly::lvly`) with optional headless
#      unit tests (`-DLVLY_BUILD_TESTS=ON`, default ON when built standalone).
#
# Layout auto-detection supports both:
#   - Extracted repo layout:  <repo>/src/ui/*.{h,cpp}  (INCLUDE_DIRS "src")
#   - In-place layout:        <dir>/*.{h,cpp}          (INCLUDE_DIRS "..")

if(NOT ESP_PLATFORM)
    cmake_minimum_required(VERSION 3.24)
    if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
        project(lvly VERSION 0.1.0 LANGUAGES C CXX)
    endif()
endif()

if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/src/ui/obj.cpp")
    set(LVLY_SRC_PREFIX "src/ui")
    set(LVLY_INCLUDE_DIR "src")
else()
    set(LVLY_SRC_PREFIX ".")
    set(LVLY_INCLUDE_DIR "..")
endif()

set(LVLY_SRCS
    # Core handle, callback packing, timers, containers, screens
    "${LVLY_SRC_PREFIX}/callback.cpp"
    "${LVLY_SRC_PREFIX}/container.cpp"
    "${LVLY_SRC_PREFIX}/delayed_event.cpp"
    "${LVLY_SRC_PREFIX}/obj.cpp"
    "${LVLY_SRC_PREFIX}/object.cpp"
    "${LVLY_SRC_PREFIX}/screen.cpp"

    # 1:1 LVGL widgets (header-only widgets omitted; each TU is #if LV_USE_* guarded)
    "${LVLY_SRC_PREFIX}/arc.cpp"
    "${LVLY_SRC_PREFIX}/button.cpp"
    "${LVLY_SRC_PREFIX}/canvas.cpp"
    "${LVLY_SRC_PREFIX}/image.cpp"
    "${LVLY_SRC_PREFIX}/label.cpp"
    "${LVLY_SRC_PREFIX}/roller.cpp"
    "${LVLY_SRC_PREFIX}/table.cpp"

    # Composite widgets
    "${LVLY_SRC_PREFIX}/composite/arc_button.cpp"
    "${LVLY_SRC_PREFIX}/composite/bevel_arc_button.cpp"
    "${LVLY_SRC_PREFIX}/composite/confirm_modal.cpp"
    "${LVLY_SRC_PREFIX}/composite/label_switch.cpp"
    "${LVLY_SRC_PREFIX}/composite/led_ring.cpp"
    "${LVLY_SRC_PREFIX}/composite/neon_arc_button.cpp"
    "${LVLY_SRC_PREFIX}/composite/page_menu.cpp"
    "${LVLY_SRC_PREFIX}/composite/slider_button.cpp"
    "${LVLY_SRC_PREFIX}/composite/spinbox.cpp"
)

# ==============================================================================
# Mode 1: ESP-IDF Component
# ==============================================================================
if(ESP_PLATFORM)
    idf_component_register(
        SRCS ${LVLY_SRCS}
        INCLUDE_DIRS "${LVLY_INCLUDE_DIR}"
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
    if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/tests/lv_conf.h")
        set(LV_CONF_PATH "${CMAKE_CURRENT_LIST_DIR}/tests/lv_conf.h" CACHE STRING "" FORCE)
    endif()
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
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/${LVLY_INCLUDE_DIR}>
)
target_link_libraries(lvly PUBLIC ${LVLY_LVGL_TARGET})
target_compile_options(lvly PRIVATE -Wall -Wextra -Wunused)

# ==============================================================================
# Standalone Headless Testing Strategy
# ==============================================================================
# When extracted into its own repository, `tests/` provides:
#   1. `tests/lv_conf.h`         — Headless LVGL config (LV_USE_SDL=0, SW render,
#                                  all wrapped widgets enabled). Zero SDL2 dep.
#   2. `tests/lvgl_test_base.h`  — Lightweight GTest fixture calling `lv_init()`,
#                                  creating a 360x360 memory display with a no-op
#                                  flush callback (`lv_display_flush_ready`), and
#                                  cleaning up between tests.
#   3. `lvly_tests`              — GoogleTest suite (FetchContent v1.17.0) built
#                                  with ASan + UBSan and registered via CTest.
#   4. `lvly_minimal_config_test`— Compile-only check against a stripped
#                                  `lv_conf_minimal.h` (optional widgets = 0)
#                                  verifying every `#if LV_USE_*` guard compiles
#                                  cleanly with zero warnings.
if(LVLY_BUILD_TESTS)
    include(CTest)
    if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/tests/CMakeLists.txt")
        add_subdirectory(tests)
    else()
        message(STATUS "lvly: LVLY_BUILD_TESTS is ON, but tests/CMakeLists.txt is not present yet.")
    endif()
endif()
