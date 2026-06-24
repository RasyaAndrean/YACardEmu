#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>

#include "config/Config.h"
#include "config/ConfigLoader.h"

using namespace ace;

namespace {
// Write `contents` to a unique temp file and return its path.
std::filesystem::path write_temp(const std::string& name, const std::string& contents) {
    auto dir = std::filesystem::temp_directory_path() / "ace_tests";
    std::filesystem::create_directories(dir);
    auto path = dir / name;
    std::ofstream out(path, std::ios::binary);
    out << contents;
    return path;
}
} // namespace

TEST_CASE("default config validates cleanly", "[config]") {
    Config cfg; // in-code defaults
    REQUIRE(validate_config(cfg).empty());
}

TEST_CASE("first run writes a default and uses it", "[config]") {
    auto dir = std::filesystem::temp_directory_path() / "ace_tests_firstrun";
    std::filesystem::remove_all(dir);
    auto path = dir / "arcadecardemu.toml";

    auto result = load_config(path);
    REQUIRE(result.created_default);
    REQUIRE(std::filesystem::exists(path));
    REQUIRE(result.config.general.port == 8080);
    REQUIRE(result.config.hardware.reader_model == "auto");
}

TEST_CASE("valid file parses into the right values", "[config]") {
    auto path = write_temp("good.toml", R"(
[general]
port = 9090
log_level = "debug"

[hardware]
reader_model = "sanwa_crs31r10hs3"
baud_rate = 38400
parity = "even"

[storage]
backend = "sqlite"
)");
    auto result = load_config(path);
    REQUIRE(result.config.general.port == 9090);
    REQUIRE(result.config.general.log_level == "debug");
    REQUIRE(result.config.hardware.reader_model == "sanwa_crs31r10hs3");
    REQUIRE(result.config.hardware.baud_rate == 38400);
    REQUIRE(result.config.storage.backend == "sqlite");
}

TEST_CASE("invalid enum value is rejected with a clear message", "[config]") {
    auto path = write_temp("badmodel.toml", R"(
[hardware]
reader_model = "nonexistent_reader"
)");
    REQUIRE_THROWS_AS(load_config(path), AceException);
    try {
        load_config(path);
    } catch (const AceException& e) {
        REQUIRE(e.info().code == ErrorCode::ConfigValidationError);
        REQUIRE(e.info().message.find("reader_model") != std::string::npos);
    }
}

TEST_CASE("malformed TOML reports a parse error", "[config]") {
    auto path = write_temp("broken.toml", "[general\nport = = 8080\n");
    REQUIRE_THROWS_AS(load_config(path), AceException);
    try {
        load_config(path);
    } catch (const AceException& e) {
        REQUIRE(e.info().code == ErrorCode::ConfigParseError);
    }
}

TEST_CASE("out-of-range and bad bits collect multiple problems", "[config]") {
    Config cfg;
    cfg.general.port = 0;
    cfg.hardware.stop_bits = 3;
    cfg.hardware.data_bits = 5;
    auto problems = validate_config(cfg);
    REQUIRE(problems.size() >= 3);
}
