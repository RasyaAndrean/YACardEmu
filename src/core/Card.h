#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <span>
#include <filesystem>

#include "core/Error.h"

namespace ace {

// ---------------------------------------------------------------------------
// CardData — the logical contents of one magnetic card.
//
// Arcade card readers operate on raw track data: a fixed-length block of bytes
// the game writes and reads back. We keep that raw `track` plus light metadata
// (id, display name, optional artwork path) so the Card Manager UI has
// something human-friendly to show without reinterpreting game-specific bytes.
// ---------------------------------------------------------------------------
struct CardData {
    std::string          id;          // stable identifier (filename stem)
    std::string          name;        // human-friendly display name
    std::string          game;        // optional: which game wrote it
    std::string          image;       // optional: artwork filename
    std::vector<uint8_t> track;       // raw track bytes (the actual card payload)

    bool empty() const noexcept { return track.empty(); }
};

// ---------------------------------------------------------------------------
// .acard binary format (versioned, checksummed).
//
// Layout (little-endian):
//   magic     : 6 bytes  "ACARD\0"
//   version   : u16      format version (current = 1)
//   flags     : u16      reserved (0)
//   id_len    : u16  + id bytes (UTF-8)
//   name_len  : u16  + name bytes
//   game_len  : u16  + game bytes
//   image_len : u16  + image bytes
//   track_len : u32  + track bytes
//   crc32     : u32      CRC-32 of everything above (from magic through track)
//
// The CRC guards against truncated/corrupt files; a mismatch is reported as
// ErrorCode::CardFormatInvalid rather than loading garbage.
// ---------------------------------------------------------------------------
namespace acard {

constexpr uint16_t kCurrentVersion = 1;

// Serialize a card to the .acard byte layout.
std::vector<std::byte> serialize(const CardData& card);

// Parse .acard bytes. Throws AceException(CardFormatInvalid) on bad magic,
// unsupported version, truncation, or CRC mismatch.
CardData deserialize(std::span<const std::byte> bytes);

// Convenience file helpers. write_file creates parent dirs as needed.
void     write_file(const std::filesystem::path& path, const CardData& card);
CardData read_file(const std::filesystem::path& path);

} // namespace acard

// ---------------------------------------------------------------------------
// Migration from YACardEmu. YACardEmu stores a card as a raw track dump (a
// plain binary file of track bytes, no header). We read those bytes verbatim
// into CardData.track so existing cards keep working.
// ---------------------------------------------------------------------------
namespace legacy {

// Load a raw YACardEmu track file. `id`/`name` default to the filename stem.
CardData import_yacardemu(const std::filesystem::path& path);

} // namespace legacy

} // namespace ace
