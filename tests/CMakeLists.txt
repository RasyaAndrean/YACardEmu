# Catch2 v3 test suite. Enabled with -DACE_BUILD_TESTS=ON.
include(FetchContent)

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.7.1
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(Catch2)

add_executable(ace_tests
    unit/test_config_parser.cpp
    unit/test_error_handling.cpp
    unit/test_card_format.cpp
    unit/test_protocol_sanwa.cpp
    integration/test_virtual_reader.cpp
)

target_link_libraries(ace_tests PRIVATE ace_core Catch2::Catch2WithMain)

list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
include(Catch)
catch_discover_tests(ace_tests)
