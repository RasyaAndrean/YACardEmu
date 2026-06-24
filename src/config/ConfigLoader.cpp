#include "config/ConfigLoader.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <system_error>

#define TOML_EXCEPTIONS 0
#include <toml++/toml.hpp>

namespace ace {

namespace {

bool contains(const std::vector<std::string>& vs, const std::string& v) {
    return std::find(vs.begin(), vs.end(), v) != vs.end();
}

std::string join(const std::vector<std::string>& vs) {
    std::string out;
    for (size_t i = 0; i < vs.size(); ++i) {
        if (i) out += ", ";
        out += vs[i];
    }
    return out;
}

// Pull a value of type T from `tbl[key]` if present, leaving `dst` untouched
// otherwise. Type mismatches are recorded as problems rather than silently
// ignored, so a `port = "abc"` is caught instead of falling back to default.
template <typename T>
void read_field(const toml::table& tbl, std::string_view key, T& dst,
                std::string_view section, std::vector<std::string>& problems) {
    const auto node = tbl.get(key);
    if (!node) return; // absent: keep default
    if (auto val = node->value<T>()) {
        dst = *val;
    } else {
        std::ostringstream os;
        os << "[" << section << "] " << key << ": wrong type (expected "
           << (std::is_same_v<T, std::string> ? "string"
               : std::is_same_v<T, bool>      ? "boolean"
                                              : "integer")
           << ").";
        problems.emplace_back(os.str());
    }
}

void parse_into(const toml::table& root, Config& cfg) {
    std::vector<std::string> ignored; // type problems surfaced again by validate()

    if (auto g = root["general"].as_table()) {
        // toml stores integers as int64; read into a wide temp then narrow.
        int64_t port = cfg.general.port;
        read_field(*g, "port", port, "general", ignored);
        cfg.general.port = static_cast<uint16_t>(port);
        read_field(*g, "log_level", cfg.general.log_level, "general", ignored);
        read_field(*g, "log_json",  cfg.general.log_json,  "general", ignored);
        read_field(*g, "log_dir",   cfg.general.log_dir,   "general", ignored);
    }
    if (auto h = root["hardware"].as_table()) {
        int64_t baud = cfg.hardware.baud_rate;
        int64_t stop = cfg.hardware.stop_bits;
        int64_t data = cfg.hardware.data_bits;
        read_field(*h, "reader_model", cfg.hardware.reader_model, "hardware", ignored);
        read_field(*h, "serial_port",  cfg.hardware.serial_port,  "hardware", ignored);
        read_field(*h, "baud_rate",    baud, "hardware", ignored);
        read_field(*h, "parity",       cfg.hardware.parity, "hardware", ignored);
        read_field(*h, "stop_bits",    stop, "hardware", ignored);
        read_field(*h, "data_bits",    data, "hardware", ignored);
        cfg.hardware.baud_rate = static_cast<int>(baud);
        cfg.hardware.stop_bits = static_cast<int>(stop);
        cfg.hardware.data_bits = static_cast<int>(data);
    }
    if (auto s = root["storage"].as_table()) {
        read_field(*s, "cards_directory",  cfg.storage.cards_directory,  "storage", ignored);
        read_field(*s, "images_directory", cfg.storage.images_directory, "storage", ignored);
        read_field(*s, "backend",          cfg.storage.backend,          "storage", ignored);
    }
    if (auto v = root["virtual"].as_table()) {
        read_field(*v, "enabled",           cfg.virtual_mode.enabled,           "virtual", ignored);
        read_field(*v, "virtual_port_pair", cfg.virtual_mode.virtual_port_pair, "virtual", ignored);
        read_field(*v, "seed_demo_cards",   cfg.virtual_mode.seed_demo_cards,   "virtual", ignored);
    }
}

} // namespace

std::vector<std::string> validate_config(const Config& cfg) {
    std::vector<std::string> p;

    if (cfg.general.port == 0) {
        p.emplace_back("[general] port: must be between 1 and 65535 (got 0).");
    }
    if (!contains(valid_log_levels(), cfg.general.log_level)) {
        p.emplace_back("[general] log_level: '" + cfg.general.log_level +
                       "' is not valid. Use one of: " + join(valid_log_levels()) + ".");
    }

    if (!contains(valid_reader_models(), cfg.hardware.reader_model)) {
        p.emplace_back("[hardware] reader_model: '" + cfg.hardware.reader_model +
                       "' is not valid. Use one of: " + join(valid_reader_models()) + ".");
    }
    if (!contains(valid_parities(), cfg.hardware.parity)) {
        p.emplace_back("[hardware] parity: '" + cfg.hardware.parity +
                       "' is not valid. Use one of: " + join(valid_parities()) + ".");
    }
    if (cfg.hardware.baud_rate < 0) {
        p.emplace_back("[hardware] baud_rate: must be 0 (auto) or positive.");
    }
    if (cfg.hardware.stop_bits != 1 && cfg.hardware.stop_bits != 2) {
        p.emplace_back("[hardware] stop_bits: must be 1 or 2 (got " +
                       std::to_string(cfg.hardware.stop_bits) + ").");
    }
    if (cfg.hardware.data_bits != 7 && cfg.hardware.data_bits != 8) {
        p.emplace_back("[hardware] data_bits: must be 7 or 8 (got " +
                       std::to_string(cfg.hardware.data_bits) + ").");
    }

    if (!contains(valid_storage_backends(), cfg.storage.backend)) {
        p.emplace_back("[storage] backend: '" + cfg.storage.backend +
                       "' is not valid. Use one of: " + join(valid_storage_backends()) + ".");
    }
    if (cfg.storage.cards_directory.empty()) {
        p.emplace_back("[storage] cards_directory: must not be empty.");
    }

    return p;
}

ConfigLoadResult load_config(const std::filesystem::path& path) {
    ConfigLoadResult result;

    std::error_code ec;
    const bool exists = std::filesystem::exists(path, ec);

    // ---- First run: write a commented default and use it ------------------
    if (!exists) {
        std::filesystem::create_directories(path.parent_path(), ec);
        std::ofstream out(path, std::ios::binary);
        if (!out) {
            throw AceException(make_error(
                ErrorCode::ConfigWriteError,
                "Could not create default config at '" + path.string() + "'."));
        }
        out << default_config_toml();
        out.close();
        result.created_default = true;
        result.notes.emplace_back(
            "No config found; wrote a default to '" + path.string() + "'.");
        // result.config already holds the in-code defaults, which match the file.
        return result;
    }

    // ---- Parse existing file ----------------------------------------------
    auto parsed = toml::parse_file(path.string());
    if (!parsed) {
        const auto& err = parsed.error();
        std::ostringstream os;
        os << "Failed to parse '" << path.string() << "' at line "
           << err.source().begin.line << ", column " << err.source().begin.column
           << ": " << err.description();
        throw AceException(make_error(ErrorCode::ConfigParseError, os.str()));
    }

    parse_into(parsed.table(), result.config);

    // ---- Validate ----------------------------------------------------------
    auto problems = validate_config(result.config);
    if (!problems.empty()) {
        std::ostringstream os;
        os << problems.size() << " problem(s) in '" << path.string() << "':";
        for (const auto& pr : problems) {
            os << "\n  - " << pr;
        }
        throw AceException(make_error(ErrorCode::ConfigValidationError, os.str()));
    }

    return result;
}

} // namespace ace
