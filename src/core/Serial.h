#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <span>
#include <chrono>

#include "core/Error.h"

namespace ace {

// ---------------------------------------------------------------------------
// Serial line parameters. Readers derive their own defaults but the transport
// just applies whatever it's told.
// ---------------------------------------------------------------------------
enum class Parity { None, Even, Odd };

struct SerialParams {
    int    baud = 9600;
    int    data_bits = 8;
    int    stop_bits = 1;
    Parity parity = Parity::Even;
};

// A serial port discovered on the system (or a virtual one we created).
struct SerialPortInfo {
    std::string name;        // "COM3", "/dev/ttyUSB0", "virtual:loopback"
    std::string description; // human label if known
    bool        is_virtual = false;
};

// ---------------------------------------------------------------------------
// ISerialTransport — abstracts the byte pipe between a reader and the game.
//
// Implementations:
//   * LoopbackTransport — in-memory; what a reader writes can be read back from
//     its peer end. Powers VirtualReader and tests, no OS resources needed.
//   * PhysicalSerial    — real port via libserialport (wired in a later step;
//     declared here so the factory has a stable surface).
//   * NetworkSerial     — TCP transport for remote cabinets (Phase 2+).
// ---------------------------------------------------------------------------
class ISerialTransport {
public:
    virtual ~ISerialTransport() = default;

    virtual void open(const SerialParams& params) = 0;
    virtual void close() = 0;
    virtual bool is_open() const = 0;

    // Write all bytes. Throws AceException(SerialPortWriteFailed) on failure.
    virtual void write(std::span<const uint8_t> data) = 0;

    // Read up to max bytes, blocking until at least one byte arrives or the
    // timeout elapses. Returns the bytes read (possibly empty on timeout).
    virtual std::vector<uint8_t> read(size_t max, std::chrono::milliseconds timeout) = 0;

    // Bytes currently available without blocking.
    virtual size_t available() const = 0;

    virtual std::string name() const = 0;
};

// ---------------------------------------------------------------------------
// Port discovery. enumerate_ports() lists real OS serial ports. In this build
// phase the native enumeration is a safe stub that returns an empty list on
// platforms where libserialport isn't compiled in, which is exactly what
// drives the graceful Virtual Mode fallback rather than a crash.
// ---------------------------------------------------------------------------
std::vector<SerialPortInfo> enumerate_ports();

// Create a connected pair of loopback transports (A<->B). Whatever is written
// to A can be read from B and vice-versa. Used by VirtualReader to emulate a
// game on the other end of the line.
struct LoopbackPair {
    std::shared_ptr<ISerialTransport> a;
    std::shared_ptr<ISerialTransport> b;
};
LoopbackPair make_loopback_pair();

} // namespace ace
