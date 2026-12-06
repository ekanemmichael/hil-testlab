#include "hil_packet.hpp"

#include <array>
#include <charconv>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <span>
#include <string_view>

namespace {

bool parse_hex(std::string_view text, std::array<std::uint8_t, hil::kEncodedFrameCapacity>& bytes,
               std::size_t& size) {
    if (text.size() % 2 != 0 || text.size() / 2 > bytes.size()) return false;
    size = text.size() / 2;
    for (std::size_t i = 0; i < size; ++i) {
        unsigned int value = 0;
        const auto result = std::from_chars(text.data() + i * 2, text.data() + i * 2 + 2, value, 16);
        if (result.ec != std::errc{} || result.ptr != text.data() + i * 2 + 2) return false;
        bytes[i] = static_cast<std::uint8_t>(value);
    }
    return true;
}

void print_hex(std::span<const std::uint8_t> bytes) {
    for (const auto byte : bytes) std::cout << std::hex << std::setw(2) << std::setfill('0')
                                             << static_cast<unsigned int>(byte);
    std::cout << '\n';
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const std::string_view operation{argv[1]};
    std::array<std::uint8_t, hil::kEncodedFrameCapacity> bytes{};
    std::size_t size = 0;
    if (!parse_hex(argv[2], bytes, size)) return 2;

    if (operation == "decode") {
        hil::HilPacket packet{};
        if (hil::decode_packet(std::span<const std::uint8_t>{bytes.data(), size}, packet)
            != hil::DecodeError::None) return 1;
        std::cout << std::hex << std::setfill('0') << std::setw(2)
                  << static_cast<unsigned int>(packet.cmd_id) << ' '
                  << std::setw(2) << static_cast<unsigned int>(packet.channel) << ' '
                  << std::setw(4) << packet.flags << ' ' << std::setw(8) << packet.timestamp_us
                  << ' ' << std::setw(8) << packet.value << '\n';
        return 0;
    }
    if (operation == "encode") {
        if (size != 16 || bytes[12] != 0 || bytes[13] != 0) return 2;
        const auto crc = hil::crc16_ccitt_false(std::span<const std::uint8_t>{bytes.data(), 14});
        bytes[14] = static_cast<std::uint8_t>(crc);
        bytes[15] = static_cast<std::uint8_t>(crc >> 8);
        hil::HilPacket packet{bytes[0], bytes[1],
            static_cast<std::uint16_t>(bytes[2] | (static_cast<std::uint16_t>(bytes[3]) << 8)),
            static_cast<std::uint32_t>(bytes[4]) |
                (static_cast<std::uint32_t>(bytes[5]) << 8) |
                (static_cast<std::uint32_t>(bytes[6]) << 16) |
                (static_cast<std::uint32_t>(bytes[7]) << 24),
            static_cast<std::uint32_t>(bytes[8]) |
                (static_cast<std::uint32_t>(bytes[9]) << 8) |
                (static_cast<std::uint32_t>(bytes[10]) << 16) |
                (static_cast<std::uint32_t>(bytes[11]) << 24)};
        hil::EncodedFrame frame{};
        std::size_t frame_size = 0;
        if (!hil::encode_packet(packet, frame, frame_size)) return 1;
        print_hex(std::span<const std::uint8_t>{frame.data(), frame_size});
        return 0;
    }
    return 2;
}
