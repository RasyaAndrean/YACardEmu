#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "config/Config.h"
#include "core/Error.h"

namespace ace {

// Result of loading a config: the parsed Config plus any non-fatal notes
// (e.g. "file not found, defaults used") that the caller should log.
struct ConfigLoadResult {
    Config                   config;
    bool                     created_default = false; // a new file was written
    std::vector<std::string> notes;                   // informational messages
};

// ---------------------------------------------------------------------------
// Load and validate config from `path`.
//
//  * If the file does not exist: a commented default file is written to `path`
//    and its values are returned (created_default = true). This is the
//    zero-config first-run path.
//  * If the file exists but is malformed TOML: throws AceException with
//    ErrorCode::ConfigParseError, including the toml++ line/column.
//  * If a field has an invalid value (bad enum, out-of-range port, ...): throws
//    AceException with ErrorCode::ConfigValidationError listing every problem.
//
// Validation collects ALL errors before throwing so the user can fix them in
// one pass instead of whack-a-mole.
// ---------------------------------------------------------------------------
ConfigLoadResult load_config(const std::filesystem::path& path);

// Validate an already-populated Config. Returns the list of human-readable
// problems (empty == valid). Exposed separately so the future Web UI can
// validate edits before applying them (hot-reload).
std::vector<std::string> validate_config(const Config& cfg);

} // namespace ace
