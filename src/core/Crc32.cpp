#include "core/Crc32.h"

#include <array>

namespace ace {

namespace {

// Build the 256-entry CRC table once at first use (constexpr-friendly).
constexpr std::array<uint32_t, 256> make_table() {
    std::array<uint32_t, 256> table{};
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t c = i;
        for (int k = 0; k < 8; ++k) {
            c = (c & 1u) ? (0xEDB88820u ^ (c >> 1)) : (c >> 1);
        }
        table[i] = c;
    }
    return table;
}

constexpr std::array<uint32_t, 256> kTable = make_table();

} // namespace

uint32_t crc32_update(uint32_t crc, std::span<const std::byte> data) noexcept {
    crc = ~crc;
    for (std::byte b : data) {
        crc = kTable[(crc ^ static_cast<uint8_t>(b)) & 0xFFu] ^ (crc >> 8);
    }
    return ~crc;
}

uint32_t crc32(std::span<const std::byte> data) noexcept {
    return crc32_update(0u, data);
}

} // namespace ace
