cmake_minimum_required(VERSION 3.24)
project(behemoth LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BEHEMOTH_SANITIZE "Build with AddressSanitizer and UBSan (GCC/Clang)" OFF)

if(MSVC)
    add_compile_options(/W4 /WX /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Werror)
    if(BEHEMOTH_SANITIZE)
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

# Rules engine. Header-only until M1 adds sources.
add_library(engine INTERFACE)
target_include_directories(engine INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

include(CTest)
if(BUILD_TESTING)
    include(FetchContent)
    FetchContent_Declare(doctest
        GIT_REPOSITORY https://github.com/doctest/doctest.git
        GIT_TAG v2.4.12
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(doctest)

    add_executable(behemoth_tests tests/test_data.cpp)
    target_link_libraries(behemoth_tests PRIVATE engine doctest::doctest)
    # Stops doctest forward-declaring std types, which current MSVC rejects (C5285).
    target_compile_definitions(behemoth_tests PRIVATE DOCTEST_CONFIG_USE_STD_HEADERS)
    add_test(NAME behemoth_tests COMMAND behemoth_tests)
endif()
