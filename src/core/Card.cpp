#include "core/Card.h"

#include <cstring>
#include <fstream>
#include <system_error>

#include "core/Crc32.h"

namespace ace {
namespace acard {

namespace {

constexpr char     kMagic[6] = {'A', 'C', 'A', 'R', 'D', '\0'};
constexpr size_t   kMagicLen = 6;

// --- little-endian append helpers -----------------------------------------
void put_u16(std::vector<std::byte>& out, uint16_t v) {
    out.push_back(static_cast<std::byte>(v & 0xFF));
    out.push_back(static_cast<std::byte>((v >> 8) & 0xFF));
}
void put_u32(std::vector<std::byte>& out, uint32_t v) {
    out.push_back(static_cast<std::byte>(v & 0xFF));
    out.push_back(static_cast<std::byte>((v >> 8) & 0xFF));
    out.push_back(static_cast<std::byte>((v >> 16) & 0xFF));
    out.push_back(static_cast<std::byte>((v >> 24) & 0xFF));
}
void put_str(std::vector<std::byte>& out, const std::string& s) {
    put_u16(out, static_cast<uint16_t>(s.size()));
    for (char c : s) out.push_back(static_cast<std::byte>(c));
}

// --- little-endian read helpers (bounds-checked) --------------------------
struct Reader {
    std::span<const std::byte> data;
    size_t pos = 0;

    void require(size_t n) const {
        if (pos + n > data.size()) {
            throw AceException(make_error(
                ErrorCode::CardFormatInvalid,
                "Card file is truncated (expected more data than is present)."));
        }
    }
    uint16_t u16() {
        require(2);
        uint16_t v = static_cast<uint16_t>(data[pos]) |
                     (static_cast<uint16_t>(data[pos + 1]) << 8);
        pos += 2;
        return v;
    }
    uint32_t u32() {
        require(4);
        uint32_t v = static_cast<uint32_t>(data[pos]) |
                     (static_cast<uint32_t>(data[pos + 1]) << 8) |
                     (static_cast<uint32_t>(data[pos + 2]) << 16) |
                     (static_cast<uint32_t>(data[pos + 3]) << 24);
        pos += 4;
        return v;
    }
    std::string str() {
        uint16_t n = u16();
        require(n);
        std::string s(reinterpret_cast<const char*>(data.data() + pos), n);
        pos += n;
        return s;
    }
    std::vector<uint8_t> bytes(uint32_t n) {
        require(n);
        std::vector<uint8_t> v(n);
        std::memcpy(v.data(), data.data() + pos, n);
        pos += n;
        return v;
    }
};

} // namespace

std::vector<std::byte> serialize(const CardData& card) {
    std::vector<std::byte> out;
    out.reserve(64 + card.track.size());

    for (char c : kMagic) out.push_back(static_cast<std::byte>(c));
    put_u16(out, kCurrentVersion);
    put_u16(out, 0); // flags

    put_str(out, card.id);
    put_str(out, card.name);
    put_str(out, card.game);
    put_str(out, card.image);

    put_u32(out, static_cast<uint32_t>(card.track.size()));
    for (uint8_t b : card.track) out.push_back(static_cast<std::byte>(b));

    // CRC over everything written so far, appended last.
    const uint32_t crc = crc32(out);
    put_u32(out, crc);
    return out;
}

CardData deserialize(std::span<const std::byte> bytes) {
    if (bytes.size() < kMagicLen + 4) {
        throw AceException(make_error(ErrorCode::CardFormatInvalid,
                                      "Card file is too small to be a valid .acard."));
    }
    if (std::memcmp(bytes.data(), kMagic, kMagicLen) != 0) {
        throw AceException(make_error(
            ErrorCode::CardFormatInvalid,
            "Card file does not start with the ACARD magic header. It may be a "
            "raw YACardEmu track — import it via the migration path instead."));
    }

    // Verify CRC: last 4 bytes are the stored checksum over the preceding bytes.
    const size_t body_len = bytes.size() - 4;
    const uint32_t stored = static_cast<uint32_t>(bytes[body_len]) |
                            (static_cast<uint32_t>(bytes[body_len + 1]) << 8) |
                            (static_cast<uint32_t>(bytes[body_len + 2]) << 16) |
                            (static_cast<uint32_t>(bytes[body_len + 3]) << 24);
    const uint32_t actual = crc32(bytes.subspan(0, body_len));
    if (stored != actual) {
        throw AceException(make_error(
            ErrorCode::CardFormatInvalid,
            "Card file checksum mismatch — the file is corrupt or was modified."));
    }

    Reader r{bytes.subspan(0, body_len), kMagicLen};
    const uint16_t version = r.u16();
    if (version == 0 || version > kCurrentVersion) {
        throw AceException(make_error(
            ErrorCode::CardFormatInvalid,
            "Unsupported .acard version " + std::to_string(version) +
                " (this build supports up to " + std::to_string(kCurrentVersion) + ")."));
    }
    (void)r.u16(); // flags (reserved)

    CardData card;
    card.id    = r.str();
    card.name  = r.str();
    card.game  = r.str();
    card.image = r.str();
    const uint32_t track_len = r.u32();
    card.track = r.bytes(track_len);
    return card;
}

void write_file(const std::filesystem::path& path, const CardData& card) {
    std::error_code ec;
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), ec);
    }
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw AceException(make_error(
            ErrorCode::StorageWriteFailed,
            "Could not open '" + path.string() + "' for writing."));
    }
    const auto bytes = serialize(card);
    out.write(reinterpret_cast<const char*>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
    if (!out) {
        throw AceException(make_error(
            ErrorCode::StorageWriteFailed,
            "Failed while writing card to '" + path.string() + "'."));
    }
}

CardData read_file(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        throw AceException(make_error(
            ErrorCode::StorageReadFailed,
            "Could not open card file '" + path.string() + "'."));
    }
    const auto size = static_cast<size_t>(in.tellg());
    in.seekg(0);
    std::vector<std::byte> buf(size);
    in.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(size));
    return deserialize(buf);
}

} // namespace acard

namespace legacy {

CardData import_yacardemu(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        throw AceException(make_error(
            ErrorCode::StorageReadFailed,
            "Could not open YACardEmu card file '" + path.string() + "'."));
    }
    const auto size = static_cast<size_t>(in.tellg());
    in.seekg(0);

    CardData card;
    card.track.resize(size);
    in.read(reinterpret_cast<char*>(card.track.data()),
            static_cast<std::streamsize>(size));

    card.id = path.stem().string();
    card.name = card.id;
    card.game = "(imported from YACardEmu)";
    return card;
}

} // namespace legacy
} // namespace ace
