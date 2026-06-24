#include "core/Error.h"

namespace ace {

std::string_view to_string(Severity s) noexcept {
    switch (s) {
        case Severity::Info:  return "INFO";
        case Severity::Warn:  return "WARN";
        case Severity::Error: return "ERROR";
        case Severity::Fatal: return "FATAL";
    }
    return "ERROR";
}

std::string_view to_string(ErrorCode code) noexcept {
    return code_id(code);
}

std::string_view code_id(ErrorCode code) noexcept {
    switch (code) {
        case ErrorCode::Ok:                     return "OK";
        case ErrorCode::Unknown:                return "ERR_UNKNOWN";

        case ErrorCode::ConfigFileNotFound:     return "ERR_CONFIG_FILE_NOT_FOUND";
        case ErrorCode::ConfigParseError:       return "ERR_CONFIG_PARSE_ERROR";
        case ErrorCode::ConfigValidationError:  return "ERR_CONFIG_VALIDATION_ERROR";
        case ErrorCode::ConfigWriteError:       return "ERR_CONFIG_WRITE_ERROR";

        case ErrorCode::SerialPortNotFound:     return "ERR_SERIAL_PORT_NOT_FOUND";
        case ErrorCode::SerialPortOpenFailed:   return "ERR_SERIAL_PORT_OPEN_FAILED";
        case ErrorCode::SerialPortReadFailed:   return "ERR_SERIAL_PORT_READ_FAILED";
        case ErrorCode::SerialPortWriteFailed:  return "ERR_SERIAL_PORT_WRITE_FAILED";
        case ErrorCode::VirtualPortUnavailable: return "ERR_VIRTUAL_PORT_UNAVAILABLE";

        case ErrorCode::ReaderModelUnknown:     return "ERR_READER_MODEL_UNKNOWN";
        case ErrorCode::ReaderNotConnected:     return "ERR_READER_NOT_CONNECTED";
        case ErrorCode::ReaderProtocolError:    return "ERR_READER_PROTOCOL_ERROR";
        case ErrorCode::ReaderTimeout:          return "ERR_READER_TIMEOUT";

        case ErrorCode::StorageDirNotFound:     return "ERR_STORAGE_DIR_NOT_FOUND";
        case ErrorCode::StorageReadFailed:      return "ERR_STORAGE_READ_FAILED";
        case ErrorCode::StorageWriteFailed:     return "ERR_STORAGE_WRITE_FAILED";
        case ErrorCode::CardFormatInvalid:      return "ERR_CARD_FORMAT_INVALID";

        case ErrorCode::WebServerBindFailed:    return "ERR_WEB_SERVER_BIND_FAILED";
    }
    return "ERR_UNKNOWN";
}

// Default doc anchor for a code. The docs site is keyed by the same id, so the
// link is derived deterministically.
static std::string doc_link_for(ErrorCode code) {
    if (code == ErrorCode::Ok) return "";
    std::string anchor;
    anchor.reserve(16);
    for (char c : code_id(code)) {
        anchor.push_back(c == '_' ? '-' : static_cast<char>(std::tolower(c)));
    }
    return "https://arcadecardemu.dev/docs/errors#" + anchor;
}

// Default severity + suggestion per code. Callers can still override the
// message, but the suggestion is what makes our errors actionable instead of
// the bare "Error occurred" YACardEmu tends to print.
static void fill_defaults(ErrorInfo& e) {
    switch (e.code) {
        case ErrorCode::ConfigFileNotFound:
            e.severity = Severity::Warn;
            e.suggestion = "A default config will be created. Edit config/arcadecardemu.toml "
                           "to customize, or pass --config <path>.";
            break;
        case ErrorCode::ConfigParseError:
            e.severity = Severity::Fatal;
            e.suggestion = "The config file is not valid TOML. Check for unbalanced quotes or "
                           "brackets near the reported line, or delete the file to regenerate it.";
            break;
        case ErrorCode::ConfigValidationError:
            e.severity = Severity::Fatal;
            e.suggestion = "Fix the offending field shown above. See docs/CONFIG.md for the list "
                           "of valid values.";
            break;
        case ErrorCode::ConfigWriteError:
            e.severity = Severity::Error;
            e.suggestion = "Check that the config directory exists and is writable.";
            break;

        case ErrorCode::SerialPortNotFound:
            e.severity = Severity::Warn;
            e.suggestion = "No matching serial port was found. Falling back to Virtual Mode. "
                           "Run with hardware connected, or set [virtual] enabled = true to silence this.";
            break;
        case ErrorCode::SerialPortOpenFailed:
            e.severity = Severity::Error;
            e.suggestion = "The port exists but could not be opened. It may be in use by another "
                           "program, or you may lack permission (try adding your user to the "
                           "'dialout' group on Linux).";
            break;
        case ErrorCode::VirtualPortUnavailable:
            e.severity = Severity::Error;
            e.suggestion = "Install com0com (Windows) or socat (Linux) to create a virtual serial "
                           "pair, or disable [virtual].";
            break;

        case ErrorCode::ReaderModelUnknown:
            e.severity = Severity::Fatal;
            e.suggestion = "Set [hardware] reader_model to one of: auto, sanwa_crp1231br10, "
                           "sanwa_crp1231lrnab, sanwa_crs31r10hs3, saxa_hw210, generic, virtual.";
            break;
        case ErrorCode::ReaderTimeout:
            e.severity = Severity::Warn;
            e.suggestion = "The reader did not respond in time. Check the cable and baud rate.";
            break;

        case ErrorCode::StorageDirNotFound:
            e.severity = Severity::Warn;
            e.suggestion = "The cards directory will be created automatically.";
            break;

        case ErrorCode::WebServerBindFailed:
            e.severity = Severity::Fatal;
            e.suggestion = "The web port is already in use. Change [general] port or stop the "
                           "process using it.";
            break;

        default:
            // Leave the caller-provided severity (defaults to Error).
            break;
    }
    e.doc_url = doc_link_for(e.code);
}

std::string ErrorInfo::summary() const {
    std::string out;
    out.reserve(message.size() + 32);
    out += code_id(code);
    out += ": ";
    out += message;
    return out;
}

ErrorInfo make_error(ErrorCode code, std::string message) {
    ErrorInfo e;
    e.code = code;
    e.message = std::move(message);
    fill_defaults(e);
    return e;
}

AceException::AceException(ErrorInfo info)
    : std::runtime_error(info.summary()), info_(std::move(info)) {}

} // namespace ace
