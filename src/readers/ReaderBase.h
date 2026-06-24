#pragma once

#include <functional>

#include "readers/ICardReader.h"

namespace ace {

// ---------------------------------------------------------------------------
// ReaderBase — shared state-machine plumbing for concrete readers.
//
// It owns the ReaderState, the currently-inserted card, and a transport, and
// provides:
//   * transition()  — guarded state changes with logging
//   * fail()        — move to Error with an ErrorInfo recorded as last_error
//   * with_retry()  — run an operation up to max_retries times, surfacing the
//                     final ErrorInfo if all attempts fail
//
// Concrete readers (Sanwa/Saxa/Generic) implement the actual byte-level
// protocol in overridable hooks; VirtualReader bypasses protocol entirely.
// ---------------------------------------------------------------------------
class ReaderBase : public ICardReader {
public:
    ReaderBase(ReaderModel model, std::shared_ptr<ISerialTransport> transport,
               ReaderOptions opts);

    void connect() override;
    void disconnect() override;

    void insertCard(const CardData& card) override;
    void ejectCard() override;
    std::optional<CardData> readCard() override;
    void writeCard(const CardData& card) override;

    ReaderStatus getStatus() const override;
    std::optional<ErrorInfo> getLastError() const override { return last_error_; }
    ReaderModel model() const override { return model_; }

protected:
    // Protocol hooks. The default implementations are software-only (used by
    // VirtualReader). Hardware readers override these to talk over transport_.
    //
    // on_insert/on_eject/on_write may throw AceException to signal a protocol
    // failure; the base converts that into the Error state + retry handling.
    virtual void on_connect() {}
    virtual void on_insert(const CardData&) {}
    virtual void on_eject() {}
    virtual CardData on_read(const CardData& current) { return current; }
    virtual void on_write(const CardData&) {}

    void transition(ReaderState to);
    void fail(ErrorInfo info);

    // Run `op` with retry; on repeated failure records the error and rethrows.
    void with_retry(const std::string& what, const std::function<void()>& op);

    ReaderModel                        model_;
    std::shared_ptr<ISerialTransport>  transport_;
    ReaderOptions                      opts_;
    ReaderState                        state_ = ReaderState::Disconnected;
    std::optional<CardData>            current_card_;
    std::optional<ErrorInfo>           last_error_;
};

} // namespace ace
