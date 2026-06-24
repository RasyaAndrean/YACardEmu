#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>

#include "core/Card.h"
#include "core/Crc32.h"

using namespace ace;

namespace {
CardData sample() {
    CardData c;
    c.id = "card01";
    c.name = "Initial D Card";
    c.game = "Initial D Arcade Stage";
    c.image = "card01.png";
    c.track = {0x01, 0x02, 0x03, 0xFF, 0x00, 0xAB, 0xCD};
    return c;
}
} // namespace

TEST_CASE("crc32 matches known vector", "[crc]") {
    // CRC-32 of "123456789" is 0xCBF43926.
    const char* s = "123456789";
    std::span<const std::byte> span{reinterpret_cast<const std::byte*>(s), 9};
    REQUIRE(crc32(span) == 0xCBF43926u);
}

TEST_CASE("acard round-trips through memory", "[card]") {
    auto card = sample();
    auto bytes = acard::serialize(card);
    auto back = acard::deserialize(bytes);
    REQUIRE(back.id == card.id);
    REQUIRE(back.name == card.name);
    REQUIRE(back.game == card.game);
    REQUIRE(back.image == card.image);
    REQUIRE(back.track == card.track);
}

TEST_CASE("acard round-trips through a file", "[card]") {
    auto dir = std::filesystem::temp_directory_path() / "ace_card_tests";
    std::filesystem::remove_all(dir);
    auto path = dir / "card01.acard";
    acard::write_file(path, sample());
    REQUIRE(std::filesystem::exists(path));
    auto back = acard::read_file(path);
    REQUIRE(back.track == sample().track);
}

TEST_CASE("corrupt checksum is rejected", "[card]") {
    auto bytes = acard::serialize(sample());
    // Flip a payload byte without fixing the CRC.
    bytes[20] = static_cast<std::byte>(static_cast<uint8_t>(bytes[20]) ^ 0xFF);
    REQUIRE_THROWS_AS(acard::deserialize(bytes), AceException);
    try {
        acard::deserialize(bytes);
    } catch (const AceException& e) {
        REQUIRE(e.info().code == ErrorCode::CardFormatInvalid);
    }
}

TEST_CASE("bad magic is rejected with a helpful message", "[card]") {
    std::vector<std::byte> junk(32, std::byte{0x55});
    REQUIRE_THROWS_AS(acard::deserialize(junk), AceException);
}

TEST_CASE("legacy YACardEmu raw track imports", "[card][migration]") {
    auto dir = std::filesystem::temp_directory_path() / "ace_legacy_tests";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    auto path = dir / "wangan.bin";
    std::vector<uint8_t> raw = {0x10, 0x20, 0x30, 0x40};
    {
        std::ofstream out(path, std::ios::binary);
        out.write(reinterpret_cast<const char*>(raw.data()), raw.size());
    }
    auto card = legacy::import_yacardemu(path);
    REQUIRE(card.id == "wangan");
    REQUIRE(card.track == raw);
}
