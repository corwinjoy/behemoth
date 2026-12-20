cmake_minimum_required(VERSION 3.24)
project(behemoth LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BEHEMOTH_SANITIZE "Build with AddressSanitizer and UBSan (GCC/Clang)" OFF)

if(MSVC)
    add_compile_options(/W4 /WX /permissive-)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)  # std::getenv and friends are fine
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Werror)
    if(BEHEMOTH_SANITIZE)
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

# Rules engine: no dependencies, no I/O, no randomness.
add_library(engine STATIC engine/battle.cpp engine/masterboard.cpp engine/game.cpp engine/state_text.cpp)
target_include_directories(engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Players: search and evaluation on top of the engine.
add_library(ai STATIC ai/formations.cpp ai/battle_ai.cpp ai/estimator.cpp ai/battle_model.cpp ai/master_ai.cpp ai/standing_net.cpp ai/field_net.cpp ai/legion_info.cpp)
find_package(Threads REQUIRED)
target_link_libraries(ai PUBLIC engine Threads::Threads)  # the estimator plays its battles on several threads

add_executable(battle_lab tools/battle_lab.cpp)
target_link_libraries(battle_lab PRIVATE ai)

add_executable(legion_sim tools/legion_sim.cpp)
target_link_libraries(legion_sim PRIVATE engine)

add_executable(battle_gen tools/battle_gen.cpp)
target_link_libraries(battle_gen PRIVATE ai)

add_executable(game_sim tools/game_sim.cpp)
target_link_libraries(game_sim PRIVATE ai)

include(CTest)
if(BUILD_TESTING)
    include(FetchContent)
    FetchContent_Declare(doctest
        GIT_REPOSITORY https://github.com/doctest/doctest.git
        GIT_TAG v2.4.12
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(doctest)

    add_executable(behemoth_tests tests/test_data.cpp tests/test_battle.cpp tests/test_battle_ai.cpp
        tests/test_masterboard.cpp tests/test_game.cpp tests/test_master_ai.cpp tests/test_legion_info.cpp)
    target_link_libraries(behemoth_tests PRIVATE ai doctest::doctest)
    # Stops doctest forward-declaring std types, which current MSVC rejects (C5285).
    target_compile_definitions(behemoth_tests PRIVATE DOCTEST_CONFIG_USE_STD_HEADERS)
    add_test(NAME behemoth_tests COMMAND behemoth_tests)
endif()
