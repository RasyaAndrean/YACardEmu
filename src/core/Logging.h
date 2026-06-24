#pragma once

#include <string>
#include <string_view>
#include <filesystem>

#include "core/Error.h"

namespace ace {

// ---------------------------------------------------------------------------
// Logging configuration, populated from the [general] section of the config.
// ---------------------------------------------------------------------------
struct LoggingOptions {
    std::string level = "info";                 // trace|debug|info|warn|error|critical|off
    std::filesystem::path log_dir = "logs";     // daily-rotated files land here
    bool        json = false;                   // structured JSON output for monitoring
    bool        console = true;                  // colored console sink
};

// ---------------------------------------------------------------------------
// Initialize the global logger. Sets up a colored console sink and a
// daily-rotating file sink under log_dir. Safe to call once at startup.
//
// Throws AceException only for unrecoverable setup failures; an unwritable log
// directory degrades to console-only with a warning rather than aborting.
// ---------------------------------------------------------------------------
void init_logging(const LoggingOptions& opts);

// Convert a textual level into a validated spdlog level. Returns false (and
// leaves `out` untouched) for an unknown level so config validation can report
// it precisely.
bool parse_log_level(std::string_view text, int& out_spdlog_level);

// Log a fully-formed ErrorInfo at its own severity, including the suggestion
// and doc link. This is the single funnel every error should pass through so
// nothing is ever swallowed.
void log_error(const ErrorInfo& info);

// Flush and release sinks. Call before exit so the final lines reach disk.
void shutdown_logging() noexcept;

} // namespace ace
