option(LVLY_MINIMAL_CONFIG_TEST "Build minimal-config compile-guard test" OFF)

if(LVLY_MINIMAL_CONFIG_TEST)
    add_executable(lvly_minimal_config_test minimal_config_test.cpp)
    target_link_libraries(lvly_minimal_config_test PRIVATE lvly::lvly)
    target_compile_options(lvly_minimal_config_test PRIVATE -Wall -Wextra -Wunused)
    add_test(NAME lvly_minimal_config_test COMMAND lvly_minimal_config_test)
    return()
endif()

include(FetchContent)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.17.0
)
FetchContent_MakeAvailable(googletest)

add_executable(lvly_tests
    fmt_test.cpp
    lvly_test.cpp
)
target_include_directories(lvly_tests PRIVATE "${CMAKE_CURRENT_LIST_DIR}")
target_link_libraries(lvly_tests PRIVATE lvly::lvly gtest_main)
target_compile_options(lvly_tests PRIVATE -Wall -Wextra -Wunused)

if(LVLY_ENABLE_SANITIZERS AND (CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU"))
    target_compile_options(lvly PRIVATE -fno-omit-frame-pointer -fsanitize=address,undefined)
    target_compile_options(lvly_tests PRIVATE -fno-omit-frame-pointer -fsanitize=address,undefined)
    target_link_libraries(lvly_tests PRIVATE -fsanitize=address,undefined)
endif()

include(GoogleTest)
gtest_discover_tests(lvly_tests)
