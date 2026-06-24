#include <catch2/catch_test_macros.hpp>

#include "readers/Readers.h"
#include "readers/ReaderFactory.h"

using namespace ace;

namespace {
CardData demo() {
    CardData c;
    c.id = "demo";
    c.name = "Demo";
    c.track = {0xDE, 0xAD, 0xBE, 0xEF};
    return c;
}
} // namespace

TEST_CASE("virtual reader full workflow", "[reader][virtual]") {
    VirtualReader r;
    REQUIRE(r.getStatus().state == ReaderState::Disconnected);

    r.connect();
    REQUIRE(r.getStatus().state == ReaderState::Ready);
    REQUIRE_FALSE(r.getStatus().card_present);

    r.insertCard(demo());
    REQUIRE(r.getStatus().state == ReaderState::CardInserted);
    REQUIRE(r.getStatus().card_present);

    auto read = r.readCard();
    REQUIRE(read.has_value());
    REQUIRE(read->track == demo().track);

    CardData updated = demo();
    updated.track = {0x11, 0x22};
    r.writeCard(updated);
    REQUIRE(r.readCard()->track == std::vector<uint8_t>{0x11, 0x22});

    r.ejectCard();
    REQUIRE_FALSE(r.getStatus().card_present);
    REQUIRE(r.getStatus().state == ReaderState::Ready);
}

TEST_CASE("inserting before connect throws ReaderNotConnected", "[reader]") {
    VirtualReader r;
    REQUIRE_THROWS_AS(r.insertCard(demo()), AceException);
    try {
        r.insertCard(demo());
    } catch (const AceException& e) {
        REQUIRE(e.info().code == ErrorCode::ReaderNotConnected);
    }
}

TEST_CASE("reading with no card returns nullopt", "[reader]") {
    VirtualReader r;
    r.connect();
    REQUIRE_FALSE(r.readCard().has_value());
}

TEST_CASE("eject with no card is a harmless no-op", "[reader]") {
    VirtualReader r;
    r.connect();
    REQUIRE_NOTHROW(r.ejectCard());
    REQUIRE(r.getStatus().state == ReaderState::Ready);
}

TEST_CASE("factory forces virtual when configured", "[reader][factory]") {
    Config cfg;
    cfg.virtual_mode.enabled = true;
    auto rc = create_reader(cfg, /*force_virtual=*/false);
    REQUIRE(rc.is_virtual);
    REQUIRE(rc.reader != nullptr);
    REQUIRE(rc.reader->model() == ReaderModel::Virtual);
}

TEST_CASE("factory degrades to virtual when no ports exist", "[reader][factory]") {
    Config cfg;
    cfg.hardware.reader_model = "sanwa_crs31r10hs3";
    auto rc = create_reader(cfg, /*force_virtual=*/false);
    // No native port enumeration in this build -> graceful virtual fallback.
    REQUIRE(rc.is_virtual);
    REQUIRE_FALSE(rc.detail.empty());
}

TEST_CASE("model default params match documented hardware", "[reader]") {
    REQUIRE(default_params_for(ReaderModel::SanwaCRS31R10HS3).baud == 38400);
    REQUIRE(default_params_for(ReaderModel::SanwaCRP1231BR10).parity == Parity::Even);
    REQUIRE(default_params_for(ReaderModel::SanwaCRP1231LRNAB).parity == Parity::None);
}
