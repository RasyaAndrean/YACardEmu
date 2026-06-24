#include "readers/ReaderBase.h"

#include <spdlog/spdlog.h>

#include "core/Logging.h"

namespace ace {

ReaderBase::ReaderBase(ReaderModel model, std::shared_ptr<ISerialTransport> transport,
                       ReaderOptions opts)
    : model_(model), transport_(std::move(transport)), opts_(opts) {}

void ReaderBase::transition(ReaderState to) {
    if (state_ == to) return;
    spdlog::debug("[{}] state {} -> {}", to_string(model_),
                  to_string(state_), to_string(to));
    state_ = to;
}

void ReaderBase::fail(ErrorInfo info) {
    last_error_ = info;
    log_error(info);
    transition(ReaderState::Error);
}

void ReaderBase::with_retry(const std::string& what,
                            const std::function<void()>& op) {
    int attempt = 0;
    ErrorInfo last;
    while (attempt <= opts_.max_retries) {
        try {
            op();
            if (attempt > 0) {
                spdlog::info("[{}] {} succeeded on retry {}.",
                             to_string(model_), what, attempt);
            }
            return;
        } catch (const AceException& ex) {
            last = ex.info();
            ++attempt;
            if (attempt <= opts_.max_retries) {
                spdlog::warn("[{}] {} failed (attempt {}/{}): {} — retrying.",
                             to_string(model_), what, attempt, opts_.max_retries + 1,
                             ex.info().message);
            }
        }
    }
    fail(last);
    throw AceException(last);
}

void ReaderBase::connect() {
    if (!transport_) {
        throw AceException(make_error(
            ErrorCode::ReaderNotConnected,
            std::string(to_string(model_)) + " has no serial transport assigned."));
    }
    transport_->open(default_params_for(model_));
    with_retry("connect", [&] { on_connect(); });
    last_error_.reset();
    transition(ReaderState::Idle);
    transition(ReaderState::Ready);
    spdlog::info("[{}] connected on '{}'.", to_string(model_), transport_->name());
}

void ReaderBase::disconnect() {
    if (transport_ && transport_->is_open()) {
        transport_->close();
    }
    current_card_.reset();
    transition(ReaderState::Disconnected);
}

void ReaderBase::insertCard(const CardData& card) {
    if (state_ == ReaderState::Disconnected) {
        throw AceException(make_error(
            ErrorCode::ReaderNotConnected,
            "Cannot insert a card: the reader is not connected. Call connect() first."));
    }
    with_retry("insertCard", [&] { on_insert(card); });
    current_card_ = card;
    transition(ReaderState::CardInserted);
    spdlog::info("[{}] card '{}' inserted.", to_string(model_),
                 card.name.empty() ? card.id : card.name);
}

void ReaderBase::ejectCard() {
    if (!current_card_) {
        // Idempotent: ejecting with no card is a no-op, not an error.
        transition(ReaderState::Ready);
        return;
    }
    with_retry("ejectCard", [&] { on_eject(); });
    current_card_.reset();
    transition(ReaderState::CardEjected);
    transition(ReaderState::Ready);
    spdlog::info("[{}] card ejected.", to_string(model_));
}

std::optional<CardData> ReaderBase::readCard() {
    if (!current_card_) return std::nullopt;
    transition(ReaderState::Reading);
    CardData out;
    with_retry("readCard", [&] { out = on_read(*current_card_); });
    transition(ReaderState::CardInserted);
    return out;
}

void ReaderBase::writeCard(const CardData& card) {
    if (!current_card_) {
        throw AceException(make_error(
            ErrorCode::ReaderProtocolError,
            "Cannot write: no card is present in the reader."));
    }
    transition(ReaderState::Writing);
    with_retry("writeCard", [&] { on_write(card); });
    current_card_ = card;
    transition(ReaderState::CardInserted);
    spdlog::info("[{}] card updated ({} bytes).", to_string(model_), card.track.size());
}

ReaderStatus ReaderBase::getStatus() const {
    ReaderStatus s;
    s.state = state_;
    s.card_present = current_card_.has_value();
    s.model = std::string(to_string(model_));
    s.port = transport_ ? transport_->name() : "(none)";
    s.last_error = last_error_;
    return s;
}

} // namespace ace
