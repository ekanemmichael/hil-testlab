#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace hil {

inline constexpr std::size_t kPacketSize = 16;
inline constexpr std::size_t kEncodedFrameCapacity = 18;

struct HilPacket {
    std::uint8_t cmd_id{};
    std::uint8_t channel{};
    std::uint16_t flags{};
    std::uint32_t timestamp_us{};
    std::uint32_t value{};
};

using RawPacket = std::array<std::uint8_t, kPacketSize>;
using EncodedFrame = std::array<std::uint8_t, kEncodedFrameCapacity>;

enum class DecodeError {
    None,
    InvalidFrame,
    InvalidCobs,
    InvalidLength,
    NonzeroReserved,
    InvalidCrc,
};

[[nodiscard]] constexpr std::uint16_t crc16_ccitt_false(
    std::span<const std::uint8_t> bytes) noexcept {
    std::uint16_t crc = 0xFFFF;
    for (const auto byte : bytes) {
        crc ^= static_cast<std::uint16_t>(byte) << 8;
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x8000U) != 0
                ? static_cast<std::uint16_t>((crc << 1) ^ 0x1021U)
                : static_cast<std::uint16_t>(crc << 1);
        }
    }
    return crc;
}

[[nodiscard]] constexpr RawPacket serialize(const HilPacket& packet) noexcept {
    RawPacket raw{};
    raw[0] = packet.cmd_id;
    raw[1] = packet.channel;
    raw[2] = static_cast<std::uint8_t>(packet.flags);
    raw[3] = static_cast<std::uint8_t>(packet.flags >> 8);
    for (std::size_t i = 0; i < 4; ++i) {
        raw[4 + i] = static_cast<std::uint8_t>(packet.timestamp_us >> (8 * i));
        raw[8 + i] = static_cast<std::uint8_t>(packet.value >> (8 * i));
    }
    const auto crc = crc16_ccitt_false(std::span<const std::uint8_t>{raw.data(), 14});
    raw[14] = static_cast<std::uint8_t>(crc);
    raw[15] = static_cast<std::uint8_t>(crc >> 8);
    return raw;
}

[[nodiscard]] inline bool encode_packet(const HilPacket& packet, EncodedFrame& output,
                                        std::size_t& output_size) noexcept {
    const auto raw = serialize(packet);
    std::size_t code_index = 0;
    std::size_t write_index = 1;
    std::uint8_t code = 1;

    for (const auto byte : raw) {
        if (byte == 0) {
            output[code_index] = code;
            code_index = write_index++;
            code = 1;
        } else {
            output[write_index++] = byte;
            ++code;
            if (code == 0xFF) {
                output[code_index] = code;
                code_index = write_index++;
                code = 1;
            }
        }
    }
    output[code_index] = code;
    output[write_index++] = 0; // Frame delimiter.
    output_size = write_index;
    return output_size <= output.size();
}

[[nodiscard]] inline DecodeError decode_packet(std::span<const std::uint8_t> frame,
                                               HilPacket& packet) noexcept {
    if (frame.size() < 2 || frame.size() > kEncodedFrameCapacity || frame.back() != 0) {
        return DecodeError::InvalidFrame;
    }

    RawPacket raw{};
    const std::size_t encoded_size = frame.size() - 1;
    std::size_t read_index = 0;
    std::size_t write_index = 0;
    while (read_index < encoded_size) {
        const auto code = frame[read_index++];
        if (code == 0) return DecodeError::InvalidCobs;
        const auto count = static_cast<std::size_t>(code - 1);
        if (read_index + count > encoded_size || write_index + count > raw.size()) {
            return DecodeError::InvalidCobs;
        }
        for (std::size_t i = 0; i < count; ++i) raw[write_index++] = frame[read_index++];
        if (code != 0xFF && read_index < encoded_size) {
            if (write_index >= raw.size()) return DecodeError::InvalidCobs;
            raw[write_index++] = 0;
        }
    }

    if (write_index != raw.size()) return DecodeError::InvalidLength;
    if (raw[12] != 0 || raw[13] != 0) return DecodeError::NonzeroReserved;
    const auto expected = crc16_ccitt_false(std::span<const std::uint8_t>{raw.data(), 14});
    const auto actual = static_cast<std::uint16_t>(raw[14] |
        (static_cast<std::uint16_t>(raw[15]) << 8));
    if (actual != expected) return DecodeError::InvalidCrc;

    packet.cmd_id = raw[0];
    packet.channel = raw[1];
    packet.flags = static_cast<std::uint16_t>(raw[2] |
        (static_cast<std::uint16_t>(raw[3]) << 8));
    packet.timestamp_us = 0;
    packet.value = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        packet.timestamp_us |= static_cast<std::uint32_t>(raw[4 + i]) << (8 * i);
        packet.value |= static_cast<std::uint32_t>(raw[8 + i]) << (8 * i);
    }
    return DecodeError::None;
}

} // namespace hil
