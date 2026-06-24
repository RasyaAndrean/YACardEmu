#include "readers/ReaderFactory.h"

#include <spdlog/spdlog.h>

#include "readers/Readers.h"

namespace ace {

namespace {

ReaderCreation make_virtual(std::string detail) {
    ReaderCreation rc;
    rc.reader = std::make_unique<VirtualReader>();
    rc.is_virtual = true;
    rc.detail = std::move(detail);
    return rc;
}

// Build a concrete hardware reader of the given model on `transport`.
// Used once PhysicalSerial transport is available (libserialport integration);
// retained now so the construction path is centralized and tested.
[[maybe_unused]] std::unique_ptr<ICardReader> make_hardware(
    ReaderModel model, std::shared_ptr<ISerialTransport> transport) {
    switch (model) {
        case ReaderModel::SaxaHW210:
            return std::make_unique<SaxaHW210Reader>(std::move(transport));
        case ReaderModel::Generic:
            return std::make_unique<GenericRS232Reader>(std::move(transport));
        case ReaderModel::Virtual:
            return std::make_unique<VirtualReader>();
        default:
            return std::make_unique<SanwaReader>(model, std::move(transport));
    }
}

} // namespace

ReaderCreation create_reader(const Config& cfg, bool force_virtual) {
    // 1) Forced virtual paths.
    if (force_virtual || cfg.virtual_mode.enabled) {
        return make_virtual("Virtual Mode forced by configuration.");
    }
    if (cfg.hardware.reader_model == "virtual") {
        return make_virtual("reader_model = virtual.");
    }

    // 2) Discover ports. With no native enumeration compiled in yet this is
    //    empty, which deterministically routes us to the virtual fallback.
    const auto ports = enumerate_ports();

    // 3) Resolve the model. "auto" needs a detected port to guess from; with no
    //    ports we degrade to Virtual rather than failing.
    auto explicit_model = parse_reader_model(cfg.hardware.reader_model);

    if (ports.empty()) {
        std::string why = explicit_model
            ? std::string("No serial ports found for requested model '") +
                  cfg.hardware.reader_model + "'."
            : "No serial ports found to auto-detect a reader.";
        spdlog::warn("{} Falling back to Virtual Mode.", why);
        return make_virtual(why + " Using Virtual Mode.");
    }

    // 4) A port exists. Pick the configured one or the first available.
    SerialPortInfo chosen = ports.front();
    if (cfg.hardware.serial_port != "auto") {
        for (const auto& p : ports) {
            if (p.name == cfg.hardware.serial_port) { chosen = p; break; }
        }
    }

    // With no native transport yet, opening a physical port isn't possible.
    // (PhysicalSerial lands with libserialport integration.) Until then any
    // discovered port still degrades safely.
    ReaderModel model = explicit_model.value_or(ReaderModel::Generic);
    spdlog::info("Selected reader '{}' on port '{}'.", to_string(model), chosen.name);

    // Placeholder: no PhysicalSerial transport available, so fall back.
    return make_virtual(
        std::string("Hardware reader '") + std::string(to_string(model)) +
        "' selected but no physical transport is available in this build; "
        "using Virtual Mode.");
}

} // namespace ace
