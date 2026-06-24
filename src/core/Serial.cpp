#include "core/Serial.h"

#include <condition_variable>
#include <deque>
#include <mutex>

namespace ace {

namespace {

// ---------------------------------------------------------------------------
// A thread-safe byte queue shared by one direction of a loopback pair. One
// transport writes into it, the peer reads out of it.
// ---------------------------------------------------------------------------
class ByteChannel {
public:
    void push(std::span<const uint8_t> data) {
        {
            std::lock_guard lk(m_);
            buf_.insert(buf_.end(), data.begin(), data.end());
        }
        cv_.notify_all();
    }

    std::vector<uint8_t> pull(size_t max, std::chrono::milliseconds timeout) {
        std::unique_lock lk(m_);
        if (buf_.empty()) {
            cv_.wait_for(lk, timeout, [&] { return !buf_.empty(); });
        }
        std::vector<uint8_t> out;
        const size_t n = std::min(max, buf_.size());
        out.reserve(n);
        for (size_t i = 0; i < n; ++i) {
            out.push_back(buf_.front());
            buf_.pop_front();
        }
        return out;
    }

    size_t size() const {
        std::lock_guard lk(m_);
        return buf_.size();
    }

private:
    mutable std::mutex      m_;
    std::condition_variable cv_;
    std::deque<uint8_t>     buf_;
};

// ---------------------------------------------------------------------------
// LoopbackTransport — reads from its `in` channel, writes to its `out` channel.
// A pair shares two channels crossed over so each end talks to the other.
// ---------------------------------------------------------------------------
class LoopbackTransport : public ISerialTransport {
public:
    LoopbackTransport(std::shared_ptr<ByteChannel> in,
                      std::shared_ptr<ByteChannel> out, std::string name)
        : in_(std::move(in)), out_(std::move(out)), name_(std::move(name)) {}

    void open(const SerialParams&) override { open_ = true; }
    void close() override { open_ = false; }
    bool is_open() const override { return open_; }

    void write(std::span<const uint8_t> data) override {
        if (!open_) {
            throw AceException(make_error(ErrorCode::SerialPortWriteFailed,
                                          "Loopback port '" + name_ + "' is not open."));
        }
        out_->push(data);
    }

    std::vector<uint8_t> read(size_t max, std::chrono::milliseconds timeout) override {
        if (!open_) {
            throw AceException(make_error(ErrorCode::SerialPortReadFailed,
                                          "Loopback port '" + name_ + "' is not open."));
        }
        return in_->pull(max, timeout);
    }

    size_t available() const override { return in_->size(); }
    std::string name() const override { return name_; }

private:
    std::shared_ptr<ByteChannel> in_;
    std::shared_ptr<ByteChannel> out_;
    std::string                  name_;
    bool                         open_ = false;
};

} // namespace

std::vector<SerialPortInfo> enumerate_ports() {
    // Native serial enumeration (libserialport) is integrated in a later step.
    // Until then we return no physical ports, which deterministically routes the
    // app into Virtual Mode instead of failing — the "graceful degradation"
    // guarantee. The function signature is stable so the factory never changes.
    return {};
}

LoopbackPair make_loopback_pair() {
    auto a2b = std::make_shared<ByteChannel>();
    auto b2a = std::make_shared<ByteChannel>();
    LoopbackPair pair;
    pair.a = std::make_shared<LoopbackTransport>(b2a, a2b, "virtual:loopback.a");
    pair.b = std::make_shared<LoopbackTransport>(a2b, b2a, "virtual:loopback.b");
    return pair;
}

} // namespace ace
