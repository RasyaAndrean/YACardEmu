#include "core/Application.h"

#include <spdlog/spdlog.h>

#include "config/ConfigLoader.h"
#include "core/Error.h"
#include "core/Logging.h"
#include "readers/ReaderFactory.h"

namespace ace {

std::string version_line() {
    return std::string(ACE_NAME) + " v" + ACE_VERSION;
}

std::string help_text() {
    return version_line() + " — superior arcade card reader emulator\n\n"
        "Usage: ArcadeCardEmu [options]\n\n"
        "Options:\n"
        "  -c, --config <path>   Path to TOML config (default: config/arcadecardemu.toml)\n"
        "      --virtual         Force Virtual Mode (no physical hardware required)\n"
        "  -h, --help            Show this help and exit\n"
        "  -v, --version         Show version and exit\n\n"
        "On first run with no config, a commented default is written and the app\n"
        "starts in Virtual Mode. See docs/CONFIG.md for the full reference.\n";
}

std::string parse_cli(int argc, char** argv, CliOptions& out) {
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto need_value = [&](const char* name) -> std::string {
            if (i + 1 >= argc) return std::string("Option ") + name + " requires a value.";
            return {};
        };

        if (a == "-h" || a == "--help") {
            out.show_help = true;
        } else if (a == "-v" || a == "--version") {
            out.show_version = true;
        } else if (a == "--virtual") {
            out.force_virtual = true;
        } else if (a == "-c" || a == "--config") {
            if (auto err = need_value("--config"); !err.empty()) return err;
            out.config_path = argv[++i];
        } else {
            return "Unknown option '" + a + "'. Run with --help for usage.";
        }
    }
    return {};
}

Application::Application(CliOptions opts) : opts_(std::move(opts)) {}

void Application::resolve_reader() {
    // Delegate the full decision (forced-virtual, explicit model, auto-detect,
    // graceful fallback) to the factory. It never throws for "no hardware".
    ReaderCreation rc = create_reader(config_, opts_.force_virtual);
    reader_ = std::move(rc.reader);
    mode_ = rc.is_virtual ? Mode::Virtual : Mode::Hardware;
    spdlog::info("Reader selection: {}", rc.detail);
}

void Application::smoke_test_reader() {
    if (!reader_) return;

    // Bring the reader online. A connect failure on real hardware is reported
    // but does not abort the process.
    try {
        reader_->connect();
    } catch (const AceException& ex) {
        log_error(ex.info());
        spdlog::warn("Reader did not come online; continuing without it.");
        return;
    }

    // For Virtual Mode (and only when demo seeding is on) prove the pipeline
    // with a throwaway card: insert → read-back → eject.
    if (mode_ == Mode::Virtual && config_.virtual_mode.seed_demo_cards) {
        CardData demo;
        demo.id = "demo";
        demo.name = "Demo Card";
        demo.game = "(built-in demo)";
        demo.track = {0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x02, 0x03, 0x04};
        try {
            reader_->insertCard(demo);
            auto read_back = reader_->readCard();
            const bool ok = read_back && read_back->track == demo.track;
            reader_->ejectCard();
            spdlog::info("Reader self-test: insert/read/eject {}.",
                         ok ? "OK" : "MISMATCH");
        } catch (const AceException& ex) {
            log_error(ex.info());
        }
    }

    const auto st = reader_->getStatus();
    spdlog::info("Reader status   : {} on '{}'", to_string(st.state), st.port);
}

int Application::run() {
    try {
        // 1) Load + validate config (may write a default on first run).
        ConfigLoadResult loaded = load_config(opts_.config_path);
        config_ = loaded.config;

        // 2) Bring logging up using the loaded settings.
        LoggingOptions lopt;
        lopt.level = config_.general.log_level;
        lopt.log_dir = config_.general.log_dir;
        lopt.json = config_.general.log_json;
        init_logging(lopt);

        spdlog::info("====================================================");
        spdlog::info("  {}", version_line());
        spdlog::info("====================================================");

        for (const auto& note : loaded.notes) {
            spdlog::info("{}", note);
        }
        if (loaded.created_default) {
            spdlog::info("Edit '{}' to customize, then restart.",
                         opts_.config_path.string());
        } else {
            spdlog::info("Loaded config from '{}'.", opts_.config_path.string());
        }

        // 3) Resolve and bring up the reader (HAL + transport + state machine).
        resolve_reader();

        if (mode_ == Mode::Virtual) {
            spdlog::info("Operating mode  : VIRTUAL (no physical hardware required)");
        } else {
            spdlog::info("Operating mode  : HARDWARE ({})", config_.hardware.reader_model);
        }
        spdlog::info("Web UI port     : {}", config_.general.port);
        spdlog::info("Cards directory : {}", config_.storage.cards_directory);
        spdlog::info("Storage backend : {}", config_.storage.backend);

        // 4) Prove the reader pipeline works end-to-end.
        smoke_test_reader();

        spdlog::info("Startup complete. (Phase 2: hardware abstraction online — "
                     "storage engine and web server arrive in later phases.)");

        // Phase 1 deliverable ends here: a clean, validated, logged startup.
        // Subsequent phases will block in an event loop instead of returning.
        return 0;
    }
    catch (const AceException& ex) {
        // Logging may or may not be initialized yet. log_error routes through
        // spdlog's default logger, which prints to console even before
        // init_logging() (spdlog ships a default stdout logger).
        log_error(ex.info());
        const bool fatal = ex.info().severity == Severity::Fatal;
        return fatal ? 1 : 0;
    }
    catch (const std::exception& ex) {
        // Anything not already wrapped: wrap it so the user still gets a code.
        auto err = make_error(ErrorCode::Unknown,
                              std::string("Unexpected error: ") + ex.what());
        log_error(err);
        return 1;
    }
}

} // namespace ace
