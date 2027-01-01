cmake_minimum_required(VERSION 3.20)
project(MazeRunner3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_NO_SYSTEM_FROM_IMPORTED ON)

option(MAZERUNNER_BUILD_APP "Build the SDL3 MazeRunner3 game executable" ON)
option(MAZERUNNER_BUILD_TESTS "Build standalone core/AI unit tests (no SDL3 dependency)" ON)

# Decoupled Engine + PathFinding simulation library (builds identically on Linux GCC and Windows MSVC)
add_library(MazeRunnerCore STATIC
    src/Engine/Maze.cpp
    src/Engine/InputBuffer.cpp
    src/Engine/Engine.cpp
    src/Engine/DefaultMaps.cpp
    src/Engine/PathFinding/BacktrackingSolver.cpp
    src/Engine/PathFinding/BranchAndBoundSolver.cpp
    src/Engine/PathFinding/CatcherCoordinator.cpp
)

target_include_directories(MazeRunnerCore PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Include"
)

if(MSVC)
    target_compile_options(MazeRunnerCore PRIVATE /W4)
else()
    target_compile_options(MazeRunnerCore PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(MAZERUNNER_BUILD_APP)
    # Use vendored SDL3 if present (Windows dev bundle), otherwise fall back to system SDL3 (Linux).
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/SDL3/cmake/SDL3Config.cmake")
        list(PREPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/SDL3/cmake")
    endif()

    find_package(SDL3 REQUIRED)

    add_executable(MazeRunner3
        src/Window/SdlRenderer.cpp
        src/Application.cpp
    )

    target_link_libraries(MazeRunner3 PRIVATE
        MazeRunnerCore
        SDL3::SDL3
    )

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/SDL3/include")
        target_include_directories(MazeRunner3 BEFORE PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/SDL3/include"
        )
    endif()

    if(MSVC)
        target_compile_options(MazeRunner3 PRIVATE /W4)
    else()
        target_compile_options(MazeRunner3 PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    if(WIN32)
        add_custom_command(TARGET MazeRunner3 POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:SDL3::SDL3>
                $<TARGET_FILE_DIR:MazeRunner3>
            COMMENT "Copying SDL3 runtime DLL to output directory"
        )
    endif()
endif()

if(MAZERUNNER_BUILD_TESTS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/EngineTests.cpp")
    enable_testing()
    add_executable(MazeRunnerTests
        tests/EngineTests.cpp
    )
    target_link_libraries(MazeRunnerTests PRIVATE MazeRunnerCore)

    if(MSVC)
        target_compile_options(MazeRunnerTests PRIVATE /W4)
    else()
        target_compile_options(MazeRunnerTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME EngineAndAiTests COMMAND MazeRunnerTests)
endif()
