cmake_minimum_required(VERSION 3.25)

project(ArcadeCardEmu
    VERSION 0.1.0
    DESCRIPTION "Superior arcade magnetic card reader emulator"
    LANGUAGES CXX
)

# ----------------------------------------------------------------------------
# Global settings
# ----------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Put all binaries in a predictable place so the app can find ./config, ./cards, ./logs
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
endif()

# Export compile_commands.json for tooling / clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ----------------------------------------------------------------------------
# Options
# ----------------------------------------------------------------------------
option(ACE_BUILD_TESTS "Build the Catch2 test suite" OFF)
option(ACE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# ----------------------------------------------------------------------------
# Dependencies (fetched at configure time)
# ----------------------------------------------------------------------------
include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

# spdlog - logging
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.15.1
    GIT_SHALLOW    TRUE
)
set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_TESTS   OFF CACHE BOOL "" FORCE)

# toml++ - TOML config parsing (header-only)
FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG        v3.4.0
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(spdlog tomlplusplus)

# ----------------------------------------------------------------------------
# Core library (everything except the entry point, so tests can link it)
# ----------------------------------------------------------------------------
add_library(ace_core STATIC
    src/config/Config.cpp
    src/config/ConfigLoader.cpp
    src/core/Logging.cpp
    src/core/Error.cpp
    src/core/Crc32.cpp
    src/core/Card.cpp
    src/core/Serial.cpp
    src/core/Application.cpp
    src/readers/ICardReader.cpp
    src/readers/ReaderBase.cpp
    src/readers/SanwaProtocol.cpp
    src/readers/Readers.cpp
    src/readers/ReaderFactory.cpp
)

find_package(Threads REQUIRED)

target_include_directories(ace_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_link_libraries(ace_core
    PUBLIC
        spdlog::spdlog
        tomlplusplus::tomlplusplus
        Threads::Threads
)

# Warnings
if(MSVC)
    target_compile_options(ace_core PRIVATE /W4 /permissive-)
    if(ACE_WARNINGS_AS_ERRORS)
        target_compile_options(ace_core PRIVATE /WX)
    endif()
else()
    target_compile_options(ace_core PRIVATE -Wall -Wextra -Wpedantic)
    if(ACE_WARNINGS_AS_ERRORS)
        target_compile_options(ace_core PRIVATE -Werror)
    endif()
endif()

# Embed version info for the app to report
target_compile_definitions(ace_core PUBLIC
    ACE_VERSION="${PROJECT_VERSION}"
    ACE_NAME="${PROJECT_NAME}"
)

# ----------------------------------------------------------------------------
# Main executable
# ----------------------------------------------------------------------------
add_executable(ArcadeCardEmu src/main.cpp)
target_link_libraries(ArcadeCardEmu PRIVATE ace_core)

# ----------------------------------------------------------------------------
# Tests
# ----------------------------------------------------------------------------
if(ACE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# ----------------------------------------------------------------------------
# Summary
# ----------------------------------------------------------------------------
message(STATUS "================ ArcadeCardEmu ================")
message(STATUS "  Version       : ${PROJECT_VERSION}")
message(STATUS "  Build type    : ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ standard  : ${CMAKE_CXX_STANDARD}")
message(STATUS "  Build tests   : ${ACE_BUILD_TESTS}")
message(STATUS "==============================================")
