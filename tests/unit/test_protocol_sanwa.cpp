#include <catch2/catch_test_macros.hpp>

#include "readers/SanwaProtocol.h"

using namespace ace::sanwa;

TEST_CASE("checksum is sum mod 256", "[sanwa]") {
    std::vector<uint8_t> v = {0x10, 0x20, 0x30};
    REQUIRE(checksum(v) == 0x60);
    std::vector<uint8_t> wrap = {0xFF, 0x02};
    REQUIRE(checksum(wrap) == 0x01); // 0x101 & 0xFF
}

TEST_CASE("encode then decode preserves payload", "[sanwa]") {
    std::vector<uint8_t> payload = {static_cast<uint8_t>(Command::Write), 0xAA, 0xBB};
    auto frame = encode_frame(payload);
    REQUIRE(frame.front() == STX);
    REQUIRE(frame.back() == ETX);

    auto decoded = decode_frame(frame);
    REQUIRE(decoded.has_value());
    REQUIRE(decoded->payload == payload);
    REQUIRE(decoded->consumed == frame.size());
}

TEST_CASE("decode skips leading garbage", "[sanwa]") {
    auto frame = encode_command(Command::Read);
    std::vector<uint8_t> noisy = {0x00, 0xFF, 0x99};
    noisy.insert(noisy.end(), frame.begin(), frame.end());
    auto decoded = decode_frame(noisy);
    REQUIRE(decoded.has_value());
    REQUIRE(decoded->payload.front() == static_cast<uint8_t>(Command::Read));
}

TEST_CASE("incomplete frame yields nullopt", "[sanwa]") {
    auto frame = encode_command(Command::Init, std::vector<uint8_t>{0x01, 0x02, 0x03});
    std::span<const uint8_t> partial{frame.data(), frame.size() - 2};
    REQUIRE_FALSE(decode_frame(partial).has_value());
}

TEST_CASE("bad checksum requests a resync", "[sanwa]") {
    auto frame = encode_command(Command::Read);
    // Corrupt the checksum byte (second to last).
    frame[frame.size() - 2] ^= 0xFF;
    auto decoded = decode_frame(frame);
    // Returns a frame with empty payload and consumed>0 to advance past STX.
    REQUIRE(decoded.has_value());
    REQUIRE(decoded->payload.empty());
    REQUIRE(decoded->consumed > 0);
}
