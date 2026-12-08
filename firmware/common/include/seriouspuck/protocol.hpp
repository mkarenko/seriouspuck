#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace seriouspuck {

constexpr uint8_t kVersion = 1;
constexpr uint32_t kDefaultBaud = 1'000'000;
constexpr std::size_t kHeaderSize = 6;
constexpr std::size_t kCrcSize = 2;
constexpr std::size_t kInputPayloadSize = 44;
constexpr std::size_t kRumblePayloadSize = 6;
constexpr std::size_t kStatusPayloadSize = 1;
// Largest raw (decoded) frame: header + input payload + CRC.
constexpr std::size_t kMaxRawFrame = kHeaderSize + kInputPayloadSize + kCrcSize;
// Largest encoded frame: COBS overhead (1 byte per 254) + terminator.
constexpr std::size_t kMaxEncodedFrame = kMaxRawFrame + kMaxRawFrame / 254 + 2;

enum class MessageType : uint8_t { Input = 1, Rumble = 2, Status = 3 };

enum Button : uint32_t {
    A = 1u << 0,
    B = 1u << 1,
    X = 1u << 2,
    Y = 1u << 3,
    LB = 1u << 4,
    RB = 1u << 5,
    L3 = 1u << 6,
    R3 = 1u << 7,
    Menu = 1u << 8,
    View = 1u << 9,
    DpadUp = 1u << 10,
    DpadDown = 1u << 11,
    DpadLeft = 1u << 12,
    DpadRight = 1u << 13,
    L4 = 1u << 14,
    L5 = 1u << 15,
    R4 = 1u << 16,
    R5 = 1u << 17,
    LPadClick = 1u << 18,
    RPadClick = 1u << 19,
    LPadTouch = 1u << 20,
    RPadTouch = 1u << 21,
    LTClick = 1u << 22,
    RTClick = 1u << 23,
    LGripTouch = 1u << 24,
    RGripTouch = 1u << 25,
    Guide = 1u << 26,
};

// Bits of the Status payload byte, sent by the nRF whenever a bit changes
// and at least once per second.
enum StatusFlag : uint8_t {
    ControllerConnected = 1u << 0,  // a Steam Controller is paired and sending
    BatteryLow = 1u << 1,           // controller reports low battery
    RumbleSupported = 1u << 2,      // haptics available on the connected controller
};

struct Input {
    uint32_t buttons = 0;
    int16_t lx = 0, ly = 0, rx = 0, ry = 0;
    uint16_t lt = 0, rt = 0;
    int16_t lpad_x = 0, lpad_y = 0, lpad_pressure = 0;
    int16_t rpad_x = 0, rpad_y = 0, rpad_pressure = 0;
    int16_t gyro_x = 0, gyro_y = 0, gyro_z = 0;
    int16_t accel_x = 0, accel_y = 0, accel_z = 0;
    uint32_t timestamp_us = 0;  // sender's clock; only differences are meaningful
};

struct Rumble {
    uint16_t left = 0, right = 0;
    uint16_t duration_ms = 0;  // 0 = until the next Rumble frame
};

struct Packet {
    MessageType type = MessageType::Input;
    uint16_t sequence = 0;
    Input input{};
    Rumble rumble{};
    uint8_t status = 0;
};

// Wire format is [COBS(header + payload + CRC16)][0]. Integers are little-endian.
// CRC-16/CCITT-FALSE covers the header and payload.
//
// Returns the number of bytes written (including the terminating 0), or 0 when
// the packet type is unknown or `capacity` is smaller than the encoded frame.
// A buffer of kMaxEncodedFrame bytes always fits.
std::size_t encode(const Packet& packet, uint8_t* out, std::size_t capacity);

class Decoder {
   public:
    // Feed one received byte. Returns true when `packet` was filled with a valid frame.
    bool push(uint8_t byte, Packet& packet);
    void reset();

    // Frames rejected because of COBS, CRC, version, type or length errors.
    uint32_t bad_frames() const { return bad_frames_; }
    // Frames inferred lost from gaps in the sequence number (wraps are handled).
    uint32_t lost_frames() const { return lost_frames_; }

   private:
    std::array<uint8_t, kMaxEncodedFrame> buffer_{};
    std::size_t size_ = 0;
    bool dropping_ = false;
    bool have_sequence_ = false;
    uint16_t last_sequence_ = 0;
    uint32_t bad_frames_ = 0;
    uint32_t lost_frames_ = 0;
};

}  // namespace seriouspuck
