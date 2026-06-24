#pragma once

#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "core/Card.h"
#include "core/Error.h"
#include "core/Serial.h"

namespace ace {

// ---------------------------------------------------------------------------
// Reader model identifiers. Mirror the config enum (valid_reader_models()).
// ---------------------------------------------------------------------------
enum class ReaderModel {
    SanwaCRP1231BR10,
    SanwaCRP1231LRNAB,
    SanwaCRS31R10HS3,
    SaxaHW210,
    Generic,
    Virtual,
};

std::string_view to_string(ReaderModel m) noexcept;

// Parse a config string ("sanwa_crp1231br10", "virtual", ...) into a model.
// Returns nullopt for "auto" or unknown values so the caller can decide.
std::optional<ReaderModel> parse_reader_model(std::string_view s) noexcept;

// The serial line defaults baked into each model's hardware. Used when the
// config leaves baud/parity on "auto"/0.
SerialParams default_params_for(ReaderModel m) noexcept;

// ---------------------------------------------------------------------------
// Reader lifecycle state machine.
//   Disconnected → Idle → Ready → CardInserted → Reading/Writing → CardEjected
// Error is reachable from any state; recover() returns to Idle.
// ---------------------------------------------------------------------------
enum class ReaderState {
    Disconnected,
    Idle,
    Ready,
    CardInserted,
    Reading,
    Writing,
    CardEjected,
    Error,
};

std::string_view to_string(ReaderState s) noexcept;

struct ReaderStatus {
    ReaderState state = ReaderState::Disconnected;
    bool        card_present = false;
    std::string model;            // human-readable model name
    std::string port;             // transport name
    std::optional<ErrorInfo> last_error; // set when state == Error
};

// Tunables for timeout/retry behavior, configurable per deployment.
struct ReaderOptions {
    std::chrono::milliseconds operation_timeout{1500};
    int                       max_retries = 2;
};

// ---------------------------------------------------------------------------
// ICardReader — the hardware abstraction every reader implements. Operations
// never throw for *expected* conditions (no card, timeout); they return a
// status/ErrorInfo so the caller can react. Truly exceptional misuse (operating
// a disconnected reader) throws AceException.
// ---------------------------------------------------------------------------
class ICardReader {
public:
    virtual ~ICardReader() = default;

    virtual void connect() = 0;
    virtual void disconnect() = 0;

    virtual void insertCard(const CardData& card) = 0;
    virtual void ejectCard() = 0;

    // Read the card currently in the reader. nullopt if no card is present.
    virtual std::optional<CardData> readCard() = 0;

    // Write/overwrite the card currently in the reader.
    virtual void writeCard(const CardData& card) = 0;

    virtual ReaderStatus getStatus() const = 0;
    virtual std::optional<ErrorInfo> getLastError() const = 0;

    virtual ReaderModel model() const = 0;
};

} // namespace ace
