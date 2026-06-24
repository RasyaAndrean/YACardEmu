#pragma once

#include <memory>
#include <string>

#include "config/Config.h"
#include "readers/ICardReader.h"

namespace ace {

// Outcome of trying to build a reader from config.
struct ReaderCreation {
    std::unique_ptr<ICardReader> reader;
    bool        is_virtual = false;  // true if we fell back to / selected Virtual
    std::string detail;              // human summary of what was chosen and why
};

// ---------------------------------------------------------------------------
// create_reader — turn config into a live ICardReader, honoring the project's
// graceful-degradation rule:
//
//   * reader_model = "virtual"     → VirtualReader
//   * [virtual] enabled = true     → VirtualReader (forced)
//   * reader_model = "<specific>"  → that hardware reader on the resolved port;
//                                    if no port can be opened, fall back to
//                                    VirtualReader (never crash)
//   * reader_model = "auto"        → scan ports; pick the first; if none,
//                                    VirtualReader
//
// Never throws for the "no hardware" case — that's a normal fallback, not an
// error. Throws AceException only for genuinely invalid configuration that
// validation didn't already catch.
// ---------------------------------------------------------------------------
ReaderCreation create_reader(const Config& cfg, bool force_virtual);

} // namespace ace
