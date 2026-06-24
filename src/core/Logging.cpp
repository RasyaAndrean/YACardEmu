#include "core/Logging.h"

#include <vector>
#include <system_error>

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/daily_file_sink.h>

namespace ace {

namespace {

// Map our textual level to spdlog's enum. Kept here rather than relying on
// spdlog::from_str so we control the exact accepted spelling set.
bool to_spdlog_level(std::string_view text, spdlog::level::level_enum& out) {
    if (text == "trace")    { out = spdlog::level::trace;    return true; }
    if (text == "debug")    { out = spdlog::level::debug;    return true; }
    if (text == "info")     { out = spdlog::level::info;     return true; }
    if (text == "warn"     ||
        text == "warning")  { out = spdlog::level::warn;     return true; }
    if (text == "error")    { out = spdlog::level::err;      return true; }
    if (text == "critical" ||
        text == "fatal")    { out = spdlog::level::critical; return true; }
    if (text == "off")      { out = spdlog::level::off;      return true; }
    return false;
}

} // namespace

bool parse_log_level(std::string_view text, int& out_spdlog_level) {
    spdlog::level::level_enum lvl;
    if (!to_spdlog_level(text, lvl)) return false;
    out_spdlog_level = static_cast<int>(lvl);
    return true;
}

void init_logging(const LoggingOptions& opts) {
    std::vector<spdlog::sink_ptr> sinks;

    if (opts.console) {
        auto console = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        sinks.push_back(console);
    }

    // Try to attach a daily-rotating file sink. If the directory can't be made
    // writable we degrade to console-only rather than aborting startup.
    bool file_ok = false;
    std::string file_warning;
    try {
        std::error_code ec;
        std::filesystem::create_directories(opts.log_dir, ec);
        if (ec) {
            file_warning = "Could not create log directory '" + opts.log_dir.string() +
                           "': " + ec.message();
        } else {
            const auto path = (opts.log_dir / "arcadecardemu.log").string();
            // Rotate at 00:00 every day, keep nothing pruned automatically.
            auto file = std::make_shared<spdlog::sinks::daily_file_sink_mt>(path, 0, 0);
            sinks.push_back(file);
            file_ok = true;
        }
    } catch (const std::exception& ex) {
        file_warning = std::string("Could not open log file: ") + ex.what();
    }

    auto logger = std::make_shared<spdlog::logger>("ace", sinks.begin(), sinks.end());

    if (opts.json) {
        // Minimal structured layout: one JSON object per line.
        logger->set_pattern(
            R"({"ts":"%Y-%m-%dT%H:%M:%S.%e%z","level":"%l","logger":"%n","msg":"%v"})");
    } else {
        // [2026-06-21 12:00:00.123] [ace] [info] message
        logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%n] [%^%l%$] %v");
    }

    spdlog::level::level_enum lvl;
    if (!to_spdlog_level(opts.level, lvl)) {
        lvl = spdlog::level::info; // caller validates earlier; this is a safety net
    }
    logger->set_level(lvl);
    logger->flush_on(spdlog::level::warn);

    spdlog::set_default_logger(logger);
    spdlog::flush_every(std::chrono::seconds(3));

    if (!file_warning.empty()) {
        spdlog::warn("{} Logging to console only.", file_warning);
    } else if (file_ok) {
        spdlog::debug("File logging active in '{}'.", opts.log_dir.string());
    }
}

void log_error(const ErrorInfo& info) {
    // Pick the spdlog level matching our severity.
    auto emit = [&](auto&& fmt_call) { fmt_call(); };
    const std::string head = std::string(code_id(info.code)) + ": " + info.message;

    switch (info.severity) {
        case Severity::Info:  spdlog::info("{}", head);  break;
        case Severity::Warn:  spdlog::warn("{}", head);  break;
        case Severity::Error: spdlog::error("{}", head); break;
        case Severity::Fatal: spdlog::critical("{}", head); break;
    }
    (void)emit;

    if (!info.suggestion.empty()) {
        spdlog::info("  → Suggested fix: {}", info.suggestion);
    }
    if (!info.doc_url.empty()) {
        spdlog::info("  → Docs: {}", info.doc_url);
    }
}

void shutdown_logging() noexcept {
    try {
        spdlog::shutdown();
    } catch (...) {
        // Nothing useful to do during teardown.
    }
}

} // namespace ace
