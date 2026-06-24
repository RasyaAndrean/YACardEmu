#pragma once

#include "readers/ReaderBase.h"

namespace ace {

// ---------------------------------------------------------------------------
// VirtualReader — full software emulation, no hardware and no protocol bytes.
// Card operations manipulate the in-memory current card directly. This is the
// zero-config default and the backbone of integration tests.
// ---------------------------------------------------------------------------
class VirtualReader : public ReaderBase {
public:
    explicit VirtualReader(ReaderOptions opts = {});
    // No protocol hooks overridden: ReaderBase's software defaults are exactly
    // the desired behavior.
};

// ---------------------------------------------------------------------------
// SanwaReader — drives any Sanwa-family reader (CRP-1231BR-10,
// CRP-1231LR-10NAB, CR-S31R-10HS3). They share the STX/LEN/SUM/ETX framing;
// only the serial line parameters differ, which ReaderBase pulls from
// default_params_for(model). A specific `model` is passed in at construction.
// ---------------------------------------------------------------------------
class SanwaReader : public ReaderBase {
public:
    SanwaReader(ReaderModel model, std::shared_ptr<ISerialTransport> transport,
                ReaderOptions opts = {});

protected:
    void on_connect() override;
    void on_insert(const CardData& card) override;
    void on_eject() override;
    CardData on_read(const CardData& current) override;
    void on_write(const CardData& card) override;

private:
    // Send a command frame and wait for an ACK/echo within the timeout.
    void exchange(uint8_t command, std::span<const uint8_t> data);
};

// ---------------------------------------------------------------------------
// SaxaHW210Reader — Saxa HW210. Protocol details are community-researched and
// provisional; it reuses Sanwa-style framing as a starting point and is
// declared distinctly so its quirks can diverge without touching Sanwa.
// ---------------------------------------------------------------------------
class SaxaHW210Reader : public SanwaReader {
public:
    explicit SaxaHW210Reader(std::shared_ptr<ISerialTransport> transport,
                             ReaderOptions opts = {});
};

// ---------------------------------------------------------------------------
// GenericRS232Reader — for unknown-but-compatible hardware. Uses configurable
// line params (supplied by the caller) and the Sanwa framing. A pragmatic
// "try this if your reader isn't listed" mode.
// ---------------------------------------------------------------------------
class GenericRS232Reader : public SanwaReader {
public:
    explicit GenericRS232Reader(std::shared_ptr<ISerialTransport> transport,
                                ReaderOptions opts = {});
};

} // namespace ace
