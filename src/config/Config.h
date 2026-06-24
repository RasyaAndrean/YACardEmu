#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace ace {

// ---------------------------------------------------------------------------
// Strongly-typed mirror of arcadecardemu.toml. Each section is a nested struct
// so the rest of the codebase passes around `const Config&` instead of poking
// at a TOML table directly.
//
// Defaults defined here are the "zero-config first run" values: with no file on
// disk the app comes up in Virtual Mode on port 8080.
// ---------------------------------------------------------------------------

struct GeneralConfig {
    uint16_t    port = 8080;
    std::string log_level = "info";   // trace|debug|info|warn|error|critical|off
    bool        log_json = false;
    std::string log_dir = "logs";
};

struct HardwareConfig {
    std::string reader_model = "auto"; // auto | sanwa_crp1231br10 | sanwa_crp1231lrnab
                                       // | sanwa_crs31r10hs3 | saxa_hw210 | generic | virtual
    std::string serial_port = "auto";  // auto | COM3 | /dev/ttyUSB0 | ...
    int         baud_rate = 0;          // 0 = derive from model
    std::string parity = "auto";        // auto | none | even | odd
    int         stop_bits = 1;          // 1 | 2
    int         data_bits = 8;          // 7 | 8
};

struct StorageConfig {
    std::string cards_directory = "cards";
    std::string images_directory = "images";
    std::string backend = "filesystem"; // filesystem | sqlite
};

struct VirtualConfig {
    bool        enabled = false;            // force Virtual Mode regardless of hardware
    std::string virtual_port_pair = "auto"; // auto | "COM10,COM11" | "/tmp/ttyV0,/tmp/ttyV1"
    bool        seed_demo_cards = true;     // create demo cards on first run
};

struct Config {
    GeneralConfig  general;
    HardwareConfig hardware;
    StorageConfig  storage;
    VirtualConfig  virtual_mode;
};

// Accepted enumerations, exposed so both the validator and error messages can
// reference a single source of truth.
const std::vector<std::string>& valid_reader_models();
const std::vector<std::string>& valid_parities();
const std::vector<std::string>& valid_storage_backends();
const std::vector<std::string>& valid_log_levels();

// Render the default config as a TOML document (with explanatory comments).
// Used to seed config/arcadecardemu.toml on first run.
std::string default_config_toml();

} // namespace ace
