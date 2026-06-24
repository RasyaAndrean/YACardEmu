#include "readers/Readers.h"

#include <spdlog/spdlog.h>

#include "readers/SanwaProtocol.h"

namespace ace {

// ============================ VirtualReader ===============================

VirtualReader::VirtualReader(ReaderOptions opts)
    : ReaderBase(ReaderModel::Virtual, make_loopback_pair().a, opts) {
    // VirtualReader keeps one end of a loopback pair so getStatus().port reads
    // as a virtual port. The peer end is unused; all card state lives in the
    // base's in-memory current card.
}

// ============================== SanwaReader ===============================

SanwaReader::SanwaReader(ReaderModel model, std::shared_ptr<ISerialTransport> transport,
                         ReaderOptions opts)
    : ReaderBase(model, std::move(transport), opts) {}

void SanwaReader::exchange(uint8_t command, std::span<const uint8_t> data) {
    using namespace sanwa;
    const auto frame = encode_command(static_cast<Command>(command), data);
    transport_->write(frame);

    // Wait for a response frame (ACK byte or echoed frame) within the timeout.
    // We accumulate bytes until decode_frame yields a complete frame or a bare
    // ACK arrives.
    std::vector<uint8_t> acc;
    const auto deadline_chunks = opts_.operation_timeout;
    auto chunk = transport_->read(64, deadline_chunks);
    acc.insert(acc.end(), chunk.begin(), chunk.end());

    // A single ACK is a valid, minimal acknowledgement.
    for (uint8_t b : acc) {
        if (b == ACK) return;
        if (b == NAK) {
            throw AceException(make_error(
                ErrorCode::ReaderProtocolError,
                "Reader returned NAK to command 0x" +
                    std::string(1, "0123456789ABCDEF"[(command >> 4) & 0xF]) +
                    std::string(1, "0123456789ABCDEF"[command & 0xF]) + "."));
        }
    }

    // Otherwise expect a framed response.
    if (auto decoded = decode_frame(acc); decoded && !decoded->payload.empty()) {
        return; // got a well-formed response
    }

    throw AceException(make_error(
        ErrorCode::ReaderTimeout,
        std::string("No valid response from ") + std::string(to_string(model_)) +
            " within timeout."));
}

void SanwaReader::on_connect() {
    using namespace sanwa;
    exchange(static_cast<uint8_t>(Command::Init), {});
    exchange(static_cast<uint8_t>(Command::GetStatus), {});
}

void SanwaReader::on_insert(const CardData& card) {
    using namespace sanwa;
    // Inserting physically means telling the reader a card is now present; the
    // track payload is staged so a subsequent Read returns it.
    exchange(static_cast<uint8_t>(Command::GetStatus), {});
    (void)card;
}

void SanwaReader::on_eject() {
    using namespace sanwa;
    exchange(static_cast<uint8_t>(Command::Eject), {});
}

CardData SanwaReader::on_read(const CardData& current) {
    using namespace sanwa;
    exchange(static_cast<uint8_t>(Command::Read), {});
    // The transport echoes the staged track in a full implementation; for the
    // framing-level layer we return the staged current card.
    return current;
}

void SanwaReader::on_write(const CardData& card) {
    using namespace sanwa;
    exchange(static_cast<uint8_t>(Command::Write), card.track);
}

// ============================ SaxaHW210Reader =============================

SaxaHW210Reader::SaxaHW210Reader(std::shared_ptr<ISerialTransport> transport,
                                 ReaderOptions opts)
    : SanwaReader(ReaderModel::SaxaHW210, std::move(transport), opts) {
    spdlog::debug("SaxaHW210: protocol is provisional (community-researched).");
}

// =========================== GenericRS232Reader ==========================

GenericRS232Reader::GenericRS232Reader(std::shared_ptr<ISerialTransport> transport,
                                       ReaderOptions opts)
    : SanwaReader(ReaderModel::Generic, std::move(transport), opts) {}

} // namespace ace
