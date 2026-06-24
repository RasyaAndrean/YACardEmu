#pragma once

#include <string>
#include <string_view>
#include <stdexcept>

namespace ace {

// ---------------------------------------------------------------------------
// Severity of a diagnostic. Mirrors common log levels so it maps cleanly onto
// spdlog when an error is reported.
// ---------------------------------------------------------------------------
enum class Severity {
    Info,
    Warn,
    Error,
    Fatal,
};

std::string_view to_string(Severity s) noexcept;

// ---------------------------------------------------------------------------
// Structured error codes. Every failure path in ArcadeCardEmu produces one of
// these so logs and the future Diagnostics UI can key off a stable identifier
// rather than a free-form string.
//
// The numeric values are grouped by subsystem in blocks of 100 so new codes can
// be added without reshuffling:
//   0       generic / unknown
//   100-199 configuration
//   200-299 serial / transport
//   300-399 hardware / reader
//   400-499 storage
//   500-599 web server
// ---------------------------------------------------------------------------
enum class ErrorCode {
    Ok = 0,
    Unknown = 1,

    // --- Configuration (100) ---
    ConfigFileNotFound        = 100,
    ConfigParseError          = 101,
    ConfigValidationError     = 102,
    ConfigWriteError          = 103,

    // --- Serial / transport (200) ---
    SerialPortNotFound        = 200,
    SerialPortOpenFailed      = 201,
    SerialPortReadFailed      = 202,
    SerialPortWriteFailed     = 203,
    VirtualPortUnavailable    = 204,

    // --- Hardware / reader (300) ---
    ReaderModelUnknown        = 300,
    ReaderNotConnected        = 301,
    ReaderProtocolError       = 302,
    ReaderTimeout             = 303,

    // --- Storage (400) ---
    StorageDirNotFound        = 400,
    StorageReadFailed         = 401,
    StorageWriteFailed        = 402,
    CardFormatInvalid         = 403,

    // --- Web (500) ---
    WebServerBindFailed       = 500,
};

std::string_view to_string(ErrorCode code) noexcept;

// Stable string identifier, e.g. "ERR_SERIAL_PORT_NOT_FOUND". This is what gets
// surfaced to users and the API so it can be searched in the docs.
std::string_view code_id(ErrorCode code) noexcept;

// ---------------------------------------------------------------------------
// A fully described error: what happened, how bad it is, and what the user can
// do about it. Built once and threaded through logging / API responses.
// ---------------------------------------------------------------------------
struct ErrorInfo {
    ErrorCode   code     = ErrorCode::Unknown;
    Severity    severity = Severity::Error;
    std::string message;          // human-readable, specific
    std::string suggestion;       // actionable next step ("" if none)
    std::string doc_url;          // link to online docs ("" if none)

    // Convenience: "ERR_X: message" for compact one-line logging.
    std::string summary() const;
};

// Build an ErrorInfo with a sensible default severity, suggestion and doc link
// for the given code. Callers may override message/suggestion afterwards.
ErrorInfo make_error(ErrorCode code, std::string message);

// ---------------------------------------------------------------------------
// Exception type carrying an ErrorInfo. Thrown for failures that should unwind
// to a handler rather than be returned. main() catches this at the top level so
// nothing ever crashes silently.
// ---------------------------------------------------------------------------
class AceException : public std::runtime_error {
public:
    explicit AceException(ErrorInfo info);
    const ErrorInfo& info() const noexcept { return info_; }

private:
    ErrorInfo info_;
};

} // namespace ace
