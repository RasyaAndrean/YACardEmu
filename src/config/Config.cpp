#include "config/Config.h"

namespace ace {

const std::vector<std::string>& valid_reader_models() {
    static const std::vector<std::string> v = {
        "auto",
        "sanwa_crp1231br10",
        "sanwa_crp1231lrnab",
        "sanwa_crs31r10hs3",
        "saxa_hw210",
        "generic",
        "virtual",
    };
    return v;
}

const std::vector<std::string>& valid_parities() {
    static const std::vector<std::string> v = {"auto", "none", "even", "odd"};
    return v;
}

const std::vector<std::string>& valid_storage_backends() {
    static const std::vector<std::string> v = {"filesystem", "sqlite"};
    return v;
}

const std::vector<std::string>& valid_log_levels() {
    static const std::vector<std::string> v = {
        "trace", "debug", "info", "warn", "error", "critical", "off"};
    return v;
}

std::string default_config_toml() {
    return
R"(# ArcadeCardEmu configuration
# Generated on first run. Edit and restart, or use the Web UI (hot-reload).
# Full reference: docs/CONFIG.md

[general]
port      = 8080      # Web UI / REST API port
log_level = "info"    # trace | debug | info | warn | error | critical | off
log_json  = false     # emit structured JSON logs (for monitoring)
log_dir   = "logs"    # daily-rotated log files land here

[hardware]
reader_model = "auto"   # auto | sanwa_crp1231br10 | sanwa_crp1231lrnab
                        # | sanwa_crs31r10hs3 | saxa_hw210 | generic | virtual
serial_port  = "auto"   # auto | COM3 | /dev/ttyUSB0 | ...
baud_rate    = 0        # 0 = derive from reader_model
parity       = "auto"   # auto | none | even | odd
stop_bits    = 1        # 1 | 2
data_bits    = 8        # 7 | 8

[storage]
cards_directory  = "cards"
images_directory = "images"
backend          = "filesystem"   # filesystem | sqlite

[virtual]
enabled           = false   # force Virtual Mode even if hardware is present
virtual_port_pair = "auto"  # auto | "COM10,COM11" | "/tmp/ttyV0,/tmp/ttyV1"
seed_demo_cards   = true    # create demo cards on first run
)";
}

} // namespace ace
