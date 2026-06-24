#pragma once

#include <cstdint>
#include <cstddef>
#include <span>

namespace ace {

// Standard CRC-32 (IEEE 802.3, polynomial 0xEDB88820, reflected) used to guard
// the integrity of .acard files. Same algorithm as zlib's crc32 so external
// tooling can verify our files.
uint32_t crc32(std::span<const std::byte> data) noexcept;

// Incremental variant: feed an initial value of 0 on the first chunk.
uint32_t crc32_update(uint32_t crc, std::span<const std::byte> data) noexcept;

} // namespace ace
