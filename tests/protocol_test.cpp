#include "seriouspuck/protocol.hpp"

#include <cstring>
#include <vector>

#include "check.hpp"

using namespace seriouspuck;

namespace {

std::vector<uint8_t> encode_vec(const Packet& p) {
    std::vector<uint8_t> buf(kMaxEncodedFrame);
    const std::size_t n = encode(p, buf.data(), buf.size());
    buf.resize(n);
    return buf;
}

bool feed(Decoder& d, const std::vector<uint8_t>& bytes, Packet& out) {
    bool got = false;
    for (uint8_t b : bytes) {
        if (d.push(b, out)) got = true;
    }
    return got;
}

Input sample_input() {
    Input in;
    in.buttons = A | RPadTouch | L4;
    in.lx = -32767;
    in.ly = 32767;
    in.rx = 1;
    in.ry = -1;
    in.lt = 0;
    in.rt = 65535;
    in.lpad_x = 100;
    in.lpad_y = -100;
    in.rpad_x = 0x0100;  // contains a zero byte
    in.rpad_y = 0;
    in.gyro_x = -5;
    in.gyro_y = 6;
    in.gyro_z = -7;
    in.accel_x = 8;
    in.accel_y = -9;
    in.accel_z = 10;
    in.timestamp_us = 0xdeadbeef;
    return in;
}

void test_input_roundtrip() {
    Packet p;
    p.type = MessageType::Input;
    p.sequence = 0x1234;
    p.input = sample_input();
    const auto bytes = encode_vec(p);
    CHECK(!bytes.empty());
    CHECK(bytes.size() <= kMaxEncodedFrame);
    CHECK_EQ(bytes.back(), 0);
    // No zero byte other than the terminator (COBS property).
    for (std::size_t i = 0; i + 1 < bytes.size(); i++) CHECK(bytes[i] != 0);

    Decoder d;
    Packet q;
    CHECK(feed(d, bytes, q));
    CHECK(q.type == MessageType::Input);
    CHECK_EQ(q.sequence, 0x1234);
    CHECK_EQ(std::memcmp(&q.input, &p.input, sizeof(Input)), 0);
    CHECK_EQ(d.bad_frames(), 0u);
    CHECK_EQ(d.lost_frames(), 0u);
}

void test_all_zero_payload() {
    Packet p;
    p.type = MessageType::Input;
    const auto bytes = encode_vec(p);
    Decoder d;
    Packet q;
    CHECK(feed(d, bytes, q));
    CHECK_EQ(q.input.buttons, 0u);
    CHECK_EQ(q.input.timestamp_us, 0u);
}

void test_rumble_and_status() {
    Packet r;
    r.type = MessageType::Rumble;
    r.rumble = {100, 200, 1500};
    Decoder d;
    Packet q;
    CHECK(feed(d, encode_vec(r), q));
    CHECK(q.type == MessageType::Rumble);
    CHECK_EQ(q.rumble.left, 100);
    CHECK_EQ(q.rumble.right, 200);
    CHECK_EQ(q.rumble.duration_ms, 1500);

    Packet s;
    s.type = MessageType::Status;
    s.sequence = 1;
    s.status = ControllerConnected | BatteryLow;
    CHECK(feed(d, encode_vec(s), q));
    CHECK(q.type == MessageType::Status);
    CHECK_EQ(q.status, ControllerConnected | BatteryLow);
}

void test_corruption_rejected() {
    Packet p;
    p.type = MessageType::Input;
    p.input = sample_input();
    auto bytes = encode_vec(p);
    Decoder d;
    Packet q;
    for (std::size_t i = 0; i + 1 < bytes.size(); i++) {
        auto bad = bytes;
        bad[i] ^= 0x55;
        if (bad[i] == 0) bad[i] = 0x01;  // keep framing intact, corrupt content only
        CHECK(!feed(d, bad, q));
    }
    CHECK_EQ(d.bad_frames(), static_cast<uint32_t>(bytes.size() - 1));
    // A good frame still decodes afterwards.
    CHECK(feed(d, bytes, q));
}

void test_wrong_version_and_type() {
    Packet p;
    p.type = static_cast<MessageType>(9);
    uint8_t buf[kMaxEncodedFrame];
    CHECK_EQ(encode(p, buf, sizeof buf), 0u);

    p.type = MessageType::Status;
    CHECK_EQ(encode(p, buf, 3), 0u);  // too small
    CHECK(encode(p, buf, sizeof buf) > 0);
}

void test_resync_after_garbage() {
    Decoder d;
    Packet q;
    std::vector<uint8_t> garbage(kMaxEncodedFrame + 50, 0x7f);  // overflow without terminator
    CHECK(!feed(d, garbage, q));
    CHECK(!feed(d, {0}, q));  // terminator of the dropped frame
    Packet p;
    p.type = MessageType::Status;
    CHECK(feed(d, encode_vec(p), q));
}

void test_lost_frame_counter() {
    Decoder d;
    Packet q;
    Packet p;
    p.type = MessageType::Status;
    p.sequence = 0xfffe;
    CHECK(feed(d, encode_vec(p), q));
    p.sequence = 0xffff;
    CHECK(feed(d, encode_vec(p), q));
    p.sequence = 0;  // wrap, nothing lost
    CHECK(feed(d, encode_vec(p), q));
    CHECK_EQ(d.lost_frames(), 0u);
    p.sequence = 4;  // 1, 2, 3 lost
    CHECK(feed(d, encode_vec(p), q));
    CHECK_EQ(d.lost_frames(), 3u);
}

void test_wire_layout() {
    // Guard the documented layout: header 6 bytes, payload 44, CRC 2, little endian.
    Packet p;
    p.type = MessageType::Input;
    p.sequence = 0x0201;
    p.input.buttons = 0x04030201;
    const auto bytes = encode_vec(p);
    // Decode COBS by hand for the first block: first byte is the code.
    CHECK_EQ(bytes[1], kVersion);
    CHECK_EQ(bytes[2], 1);     // type Input
    CHECK_EQ(bytes[3], 0x01);  // sequence LE
    CHECK_EQ(bytes[4], 0x02);
    CHECK_EQ(bytes[5], 44);  // payload length LE
    CHECK_EQ(kMaxRawFrame, 52u);
}

}  // namespace

int main() {
    test_input_roundtrip();
    test_all_zero_payload();
    test_rumble_and_status();
    test_corruption_rejected();
    test_wrong_version_and_type();
    test_resync_after_garbage();
    test_lost_frame_counter();
    test_wire_layout();
    return test_result("protocol_test");
}
