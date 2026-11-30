# Laser Escape Room - build script
# Build:  cmake -S . -B build   then   cmake --build build --config Release
cmake_minimum_required(VERSION 3.20)
project(LaserEscapeRoom LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# GLFW 3.4 (window, input, OpenGL context) - downloaded automatically by CMake
# ---------------------------------------------------------------------------
include(FetchContent)
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(glfw)

# OpenGL comes with the graphics driver / Windows SDK (opengl32.lib)
find_package(OpenGL REQUIRED)

# ---------------------------------------------------------------------------
# Common compiler settings, applied to our own targets only
# ---------------------------------------------------------------------------
function(set_project_warnings target)
    if (MSVC)
        target_compile_options(${target} PRIVATE /W3 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
    if (WIN32)
        # NOMINMAX: stop windows.h from defining min/max macros
        # _USE_MATH_DEFINES: lets <cmath> define M_PI on MSVC
        target_compile_definitions(${target} PRIVATE NOMINMAX _USE_MATH_DEFINES)
    endif()
    if (APPLE)
        target_compile_definitions(${target} PRIVATE GL_SILENCE_DEPRECATION)
    endif()
endfunction()

# ---------------------------------------------------------------------------
# game_core: pure logic (laser maths, collision, levels). NO OpenGL here,
# so it can be unit tested.
# ---------------------------------------------------------------------------
add_library(game_core STATIC
    src/core/collision.cpp
    src/core/effects.cpp
    src/core/laser.cpp
    src/core/levels.cpp
    src/core/question.cpp
    src/core/explanation.cpp
)
target_include_directories(game_core PUBLIC src)
set_project_warnings(game_core)

# ---------------------------------------------------------------------------
# The game executable
# ---------------------------------------------------------------------------
add_executable(laser_escape
    src/main.cpp
    src/gfx/view.cpp
    src/gfx/draw.cpp
    src/gfx/props.cpp
    src/gfx/lighting.cpp
    src/gfx/laser_render.cpp
    src/gfx/debug_draw.cpp
    src/ui/hud.cpp
    src/ui/screens.cpp
    src/game/camera.cpp
    src/game/interaction.cpp
    src/game/game.cpp
    src/audio/audio.cpp
)
target_include_directories(laser_escape PRIVATE src third_party)
target_link_libraries(laser_escape PRIVATE game_core glfw OpenGL::GL)
if (NOT WIN32)
    # miniaudio needs the dynamic loader and threads on Linux/macOS
    find_package(Threads REQUIRED)
    target_link_libraries(laser_escape PRIVATE Threads::Threads ${CMAKE_DL_LIBS} m)
endif()
set_project_warnings(laser_escape)

# Copy assets/ next to the executable after every build, so sounds are found
# no matter which folder the game is started from.
add_custom_command(TARGET laser_escape POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:laser_escape>/assets
    COMMENT "Copying assets next to the executable"
)

# ---------------------------------------------------------------------------
# Tests (ctest). Links only game_core: no window, no OpenGL needed.
# ---------------------------------------------------------------------------
enable_testing()
add_executable(test_laser tests/test_laser.cpp)
target_link_libraries(test_laser PRIVATE game_core)
set_project_warnings(test_laser)
add_test(NAME laser_tests COMMAND test_laser)

add_executable(test_collision tests/test_collision.cpp)
target_link_libraries(test_collision PRIVATE game_core)
set_project_warnings(test_collision)
add_test(NAME collision_tests COMMAND test_collision)

add_executable(test_interaction tests/test_interaction.cpp src/game/interaction.cpp)
target_include_directories(test_interaction PRIVATE src)
target_link_libraries(test_interaction PRIVATE game_core)
set_project_warnings(test_interaction)
add_test(NAME interaction_tests COMMAND test_interaction)

add_executable(test_layout tests/test_layout.cpp)
target_link_libraries(test_layout PRIVATE game_core)
set_project_warnings(test_layout)
add_test(NAME layout_tests COMMAND test_layout)

add_executable(test_level2 tests/test_level2.cpp)
target_link_libraries(test_level2 PRIVATE game_core)
set_project_warnings(test_level2)
add_test(NAME level2_tests COMMAND test_level2)

add_executable(test_effects tests/test_effects.cpp)
target_link_libraries(test_effects PRIVATE game_core)
set_project_warnings(test_effects)
add_test(NAME effects_tests COMMAND test_effects)

add_executable(test_game tests/test_game.cpp src/game/game.cpp)
target_include_directories(test_game PRIVATE src)
target_link_libraries(test_game PRIVATE game_core)
set_project_warnings(test_game)
add_test(NAME game_tests COMMAND test_game)

# Camera maths has no OpenGL either, so it is tested the same way.
add_executable(test_camera tests/test_camera.cpp src/game/camera.cpp)
target_include_directories(test_camera PRIVATE src)
set_project_warnings(test_camera)
add_test(NAME camera_tests COMMAND test_camera)
