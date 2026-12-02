# The Godot extension: the rules engine and the AI as a class GDScript can use.
#
#   cmake -S gui/extension -B build/gui -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/gui -j
#
# godot-cpp is taken from GODOT_CPP_DIR if given, otherwise downloaded.
cmake_minimum_required(VERSION 3.24)
project(behemoth_gd LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(GODOT_CPP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.tools/godot-cpp" CACHE PATH "godot-cpp checkout (branch 4.5)")
if(EXISTS "${GODOT_CPP_DIR}/CMakeLists.txt")
    add_subdirectory("${GODOT_CPP_DIR}" godot-cpp EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(godot-cpp GIT_REPOSITORY https://github.com/godotengine/godot-cpp.git GIT_TAG 4.5 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(godot-cpp)
endif()

set(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
add_library(behemoth_gd SHARED
    behemoth_gd.cpp
    ${ROOT}/engine/battle.cpp ${ROOT}/engine/masterboard.cpp ${ROOT}/engine/game.cpp
    ${ROOT}/ai/battle_ai.cpp ${ROOT}/ai/estimator.cpp ${ROOT}/ai/battle_model.cpp ${ROOT}/ai/master_ai.cpp
    ${ROOT}/ai/standing_net.cpp ${ROOT}/ai/legion_info.cpp)
target_include_directories(behemoth_gd PRIVATE ${ROOT})
target_link_libraries(behemoth_gd PRIVATE godot-cpp)
set_target_properties(behemoth_gd PROPERTIES
    PREFIX "" OUTPUT_NAME "behemoth_gd.${CMAKE_SYSTEM_NAME}"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../bin"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../bin")
