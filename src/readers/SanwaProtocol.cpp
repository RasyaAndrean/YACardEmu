#include "readers/SanwaProtocol.h"

namespace ace::sanwa {

uint8_t checksum(std::span<const uint8_t> bytes) noexcept {
    unsigned sum = 0;
    for (uint8_t b : bytes) sum += b;
    return static_cast<uint8_t>(sum & 0xFF);
}

std::vector<uint8_t> encode_frame(std::span<const uint8_t> payload) {
    std::vector<uint8_t> out;
    out.reserve(payload.size() + 4);
    out.push_back(STX);

    const uint8_t len = static_cast<uint8_t>(payload.size());
    out.push_back(len);
    out.insert(out.end(), payload.begin(), payload.end());

    // Checksum covers LEN + payload.
    std::vector<uint8_t> covered;
    covered.reserve(payload.size() + 1);
    covered.push_back(len);
    covered.insert(covered.end(), payload.begin(), payload.end());
    out.push_back(checksum(covered));

    out.push_back(ETX);
    return out;
}

std::vector<uint8_t> encode_command(Command cmd, std::span<const uint8_t> data) {
    std::vector<uint8_t> payload;
    payload.reserve(data.size() + 1);
    payload.push_back(static_cast<uint8_t>(cmd));
    payload.insert(payload.end(), data.begin(), data.end());
    return encode_frame(payload);
}

std::optional<DecodedFrame> decode_frame(std::span<const uint8_t> buffer) {
    // Find STX, skipping (and counting) any leading noise.
    size_t start = 0;
    while (start < buffer.size() && buffer[start] != STX) {
        ++start;
    }
    if (start >= buffer.size()) {
        return std::nullopt; // no STX yet
    }

    // Need at least STX, LEN, SUM, ETX = 4 bytes plus payload.
    const size_t avail = buffer.size() - start;
    if (avail < 4) return std::nullopt;

    const uint8_t len = buffer[start + 1];
    const size_t frame_size = static_cast<size_t>(len) + 4; // STX+LEN+payload+SUM+ETX
    if (avail < frame_size) return std::nullopt; // incomplete

    const size_t payload_begin = start + 2;
    const size_t sum_idx = payload_begin + len;
    const size_t etx_idx = sum_idx + 1;

    if (buffer[etx_idx] != ETX) {
        // Framing error: discard up to and including this STX and let the caller
        // retry — keeps a single bad byte from wedging the stream.
        DecodedFrame bad;
        bad.consumed = start + 1;
        return bad; // empty payload signals "resync, no frame"
    }

    // Verify checksum over LEN + payload.
    std::vector<uint8_t> covered;
    covered.reserve(len + 1);
    covered.push_back(len);
    for (size_t i = 0; i < len; ++i) covered.push_back(buffer[payload_begin + i]);
    if (checksum(covered) != buffer[sum_idx]) {
        DecodedFrame bad;
        bad.consumed = start + 1; // resync past this STX
        return bad;
    }

    DecodedFrame frame;
    frame.payload.assign(buffer.begin() + static_cast<long>(payload_begin),
                         buffer.begin() + static_cast<long>(sum_idx));
    frame.consumed = etx_idx + 1;
    return frame;
}

} // namespace ace::sanwa
