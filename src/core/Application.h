#pragma once

#include <filesystem>
#include <memory>
#include <string>

#include "config/Config.h"
#include "readers/ICardReader.h"

namespace ace {

// Options parsed from the command line.
struct CliOptions {
    std::filesystem::path config_path = "config/arcadecardemu.toml";
    bool show_help = false;
    bool show_version = false;
    bool force_virtual = false; // --virtual overrides config
};

// Parse argv into CliOptions. Unknown flags set an error message (returned).
// Returns empty string on success.
std::string parse_cli(int argc, char** argv, CliOptions& out);

// Help / version text for --help and --version.
std::string help_text();
std::string version_line();

// ---------------------------------------------------------------------------
// The Application owns the runtime lifecycle for Phase 1: load config, init
// logging, decide between hardware and Virtual Mode, and report status. Later
// phases will extend it to start the reader, storage, and web server.
// ---------------------------------------------------------------------------
class Application {
public:
    explicit Application(CliOptions opts);

    // Runs the startup sequence. Returns a process exit code. Never throws:
    // all AceExceptions are caught, logged via log_error(), and turned into a
    // non-zero exit code so nothing crashes silently.
    int run();

    // Which mode the app resolved to after considering config + hardware.
    enum class Mode { Hardware, Virtual };
    Mode mode() const noexcept { return mode_; }
    const Config& config() const noexcept { return config_; }
    ICardReader* reader() const noexcept { return reader_.get(); }

private:
    // Build the reader from config via ReaderFactory, applying graceful
    // degradation to Virtual Mode when no hardware transport is available.
    void resolve_reader();

    // Bring the chosen reader online and run a short self-test (insert/read/
    // eject of a demo card) so startup proves the pipeline end-to-end.
    void smoke_test_reader();

    CliOptions opts_;
    Config     config_;
    Mode       mode_ = Mode::Virtual;
    std::unique_ptr<ICardReader> reader_;
};

} // namespace ace
