#include <iostream>

#include "core/Application.h"
#include "core/Logging.h"

// ---------------------------------------------------------------------------
// Entry point. Its only jobs are: parse the command line, hand off to the
// Application, and guarantee that no exception ever escapes the process
// unreported. The "no silent crash" rule starts here.
// ---------------------------------------------------------------------------
int main(int argc, char** argv) {
    ace::CliOptions opts;

    if (auto err = ace::parse_cli(argc, argv, opts); !err.empty()) {
        std::cerr << err << "\n\n" << ace::help_text();
        return 2;
    }
    if (opts.show_help) {
        std::cout << ace::help_text();
        return 0;
    }
    if (opts.show_version) {
        std::cout << ace::version_line() << "\n";
        return 0;
    }

    int code = 1;
    try {
        ace::Application app(std::move(opts));
        code = app.run();
    } catch (const std::exception& ex) {
        // Last-resort net: Application::run() is supposed to catch everything,
        // but if construction or something truly unexpected throws, we still
        // report rather than abort.
        std::cerr << "FATAL: unhandled exception: " << ex.what() << "\n";
        code = 1;
    } catch (...) {
        std::cerr << "FATAL: unknown unhandled exception.\n";
        code = 1;
    }

    ace::shutdown_logging();
    return code;
}
