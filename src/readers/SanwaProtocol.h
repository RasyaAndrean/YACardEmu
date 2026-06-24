#pragma once

#include <cstdint>
#include <optional>
#include <vector>
#include <span>

namespace ace::sanwa {

// ---------------------------------------------------------------------------
// Sanwa card-reader framing.
//
// The Sanwa CRP/CR-S family wraps each message in a simple, checksummed frame.
// We model the common shape used across the family:
//
//   STX (0x02) | LEN | PAYLOAD[LEN] | SUM | ETX (0x03)
//
//   LEN : number of PAYLOAD bytes (1 byte; messages are short)
//   SUM : 8-bit sum of LEN + PAYLOAD bytes, modulo 256
//
// These are pure, side-effect-free functions so the framing is fully unit
// tested independent of any transport or hardware. The concrete reader feeds
// transport bytes through decode_frame() and builds outgoing bytes with
// encode_frame().
// ---------------------------------------------------------------------------

constexpr uint8_t STX = 0x02;
constexpr uint8_t ETX = 0x03;
constexpr uint8_t ACK = 0x06;
constexpr uint8_t NAK = 0x15;
constexpr uint8_t ENQ = 0x05;

// Common command bytes (first payload byte).
enum class Command : uint8_t {
    Init        = 0x10,
    GetStatus   = 0x20,
    Read        = 0x30,
    Write       = 0x40,
    Eject       = 0x50,
};

// 8-bit checksum over the given bytes (sum mod 256).
uint8_t checksum(std::span<const uint8_t> bytes) noexcept;

// Wrap payload into a full STX..ETX frame.
std::vector<uint8_t> encode_frame(std::span<const uint8_t> payload);

// Convenience: frame carrying a single command byte plus optional data.
std::vector<uint8_t> encode_command(Command cmd, std::span<const uint8_t> data = {});

// Result of attempting to decode a frame from a byte buffer.
struct DecodedFrame {
    std::vector<uint8_t> payload;
    size_t               consumed = 0; // bytes consumed from the input
};

// Try to decode one frame from the front of `buffer`.
//   * Returns the frame and how many bytes it consumed on success.
//   * Returns nullopt if the buffer does not yet contain a complete, valid
//     frame (caller should read more bytes and retry).
// Leading garbage before an STX is skipped and counted in `consumed`.
std::optional<DecodedFrame> decode_frame(std::span<const uint8_t> buffer);

} // namespace ace::sanwa
