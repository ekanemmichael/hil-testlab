#include "hil_packet.hpp"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

} // namespace

int main() {
    constexpr hil::HilPacket expected{0x02, 0x07, 0x1234, 0x01020304, 0xA1B2C3D4};
    hil::EncodedFrame frame{};
    std::size_t frame_size = 0;
    require(hil::encode_packet(expected, frame, frame_size), "encode packet");
    constexpr std::array<std::uint8_t, 18> expected_frame{
        0x0D, 0x02, 0x07, 0x34, 0x12, 0x04, 0x03, 0x02, 0x01,
        0xD4, 0xC3, 0xB2, 0xA1, 0x01, 0x03, 0xD6, 0x6A, 0x00};
    require(frame_size == expected_frame.size(), "canonical COBS frame length");
    for (std::size_t i = 0; i < frame_size; ++i) {
        require(frame[i] == expected_frame[i], "canonical COBS frame bytes");
    }

    hil::HilPacket decoded{};
    const auto error = hil::decode_packet(
        std::span<const std::uint8_t>{frame.data(), frame_size}, decoded);
    require(error == hil::DecodeError::None, "decode canonical frame");
    require(decoded.cmd_id == expected.cmd_id, "cmd_id round trip");
    require(decoded.channel == expected.channel, "channel round trip");
    require(decoded.flags == expected.flags, "flags round trip");
    require(decoded.timestamp_us == expected.timestamp_us, "timestamp round trip");
    require(decoded.value == expected.value, "value round trip");

    const auto raw = hil::serialize(expected);
    require(raw[12] == 0 && raw[13] == 0, "reserved bytes are zero");
    require(raw[14] == 0xD6 && raw[15] == 0x6A, "canonical CRC bytes");
    require(hil::crc16_ccitt_false(std::span<const std::uint8_t>{
        reinterpret_cast<const std::uint8_t*>("123456789"), 9}) == 0x29B1,
        "standard CCITT-FALSE check value");

    auto corrupted = frame;
    corrupted[1] ^= 0x01;
        require(hil::decode_packet(std::span<const std::uint8_t>{corrupted.data(), frame_size}, decoded)
            == hil::DecodeError::InvalidCrc, "corrupted frame rejected by CRC");

    std::cout << "C++ HilPacket tests passed\n";
    return 0;
}
