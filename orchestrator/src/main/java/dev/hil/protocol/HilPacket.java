package dev.hil.protocol;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.Arrays;
import java.util.HexFormat;

/** Fixed-layout HIL wire packet with COBS framing and CRC-16/CCITT-FALSE. */
public record HilPacket(int cmdId, int channel, int flags, long timestampUs, long value) {
    public static final int PACKET_SIZE = 16;
    public static final int FRAME_CAPACITY = 18;
    private static final int COVERED_SIZE = 14;

    public HilPacket {
        if ((cmdId & ~0xFF) != 0 || (channel & ~0xFF) != 0 || (flags & ~0xFFFF) != 0
                || (timestampUs & ~0xFFFF_FFFFL) != 0 || (value & ~0xFFFF_FFFFL) != 0) {
            throw new IllegalArgumentException("Packet field exceeds its wire width");
        }
    }

    /** Serialize as 16 raw bytes, with a zero reserved word and little-endian CRC at offsets 14–15. */
    public byte[] toRawBytes() {
        var raw = ByteBuffer.allocate(PACKET_SIZE).order(ByteOrder.LITTLE_ENDIAN);
        raw.put((byte) cmdId).put((byte) channel).putShort((short) flags)
                .putInt((int) timestampUs).putInt((int) value).putShort((short) 0);
        raw.putShort((short) crc16CcittFalse(Arrays.copyOf(raw.array(), COVERED_SIZE)));
        return raw.array();
    }

    /** COBS-encode the raw packet and append a zero frame delimiter. */
    public byte[] encode() {
        byte[] raw = toRawBytes();
        byte[] framed = new byte[FRAME_CAPACITY];
        int codeIndex = 0;
        int writeIndex = 1;
        int code = 1;
        for (byte value : raw) {
            if (value == 0) {
                framed[codeIndex] = (byte) code;
                codeIndex = writeIndex++;
                code = 1;
            } else {
                framed[writeIndex++] = value;
                code++;
                if (code == 0xFF) {
                    framed[codeIndex] = (byte) code;
                    codeIndex = writeIndex++;
                    code = 1;
                }
            }
        }
        framed[codeIndex] = (byte) code;
        framed[writeIndex++] = 0;
        return Arrays.copyOf(framed, writeIndex);
    }

    /** Decode one complete delimiter-terminated frame, validating length, reserved bytes and CRC. */
    public static HilPacket decode(byte[] frame) {
        if (frame == null || frame.length < 2 || frame.length > FRAME_CAPACITY
                || frame[frame.length - 1] != 0) {
            throw new IllegalArgumentException("Invalid COBS frame boundary or size");
        }
        byte[] raw = new byte[PACKET_SIZE];
        int readIndex = 0;
        int writeIndex = 0;
        int encodedSize = frame.length - 1;
        while (readIndex < encodedSize) {
            int code = Byte.toUnsignedInt(frame[readIndex++]);
            if (code == 0) throw new IllegalArgumentException("Zero byte inside COBS frame");
            int count = code - 1;
            if (readIndex + count > encodedSize || writeIndex + count > raw.length) {
                throw new IllegalArgumentException("Malformed COBS block");
            }
            System.arraycopy(frame, readIndex, raw, writeIndex, count);
            readIndex += count;
            writeIndex += count;
            if (code != 0xFF && readIndex < encodedSize) {
                if (writeIndex >= raw.length) throw new IllegalArgumentException("Decoded packet too long");
                raw[writeIndex++] = 0;
            }
        }
        if (writeIndex != PACKET_SIZE) throw new IllegalArgumentException("Decoded packet is not 16 bytes");
        ByteBuffer bytes = ByteBuffer.wrap(raw).order(ByteOrder.LITTLE_ENDIAN);
        int cmdId = Byte.toUnsignedInt(bytes.get());
        int channel = Byte.toUnsignedInt(bytes.get());
        int flags = Short.toUnsignedInt(bytes.getShort());
        long timestampUs = Integer.toUnsignedLong(bytes.getInt());
        long value = Integer.toUnsignedLong(bytes.getInt());
        int reserved = Short.toUnsignedInt(bytes.getShort());
        int actualCrc = Short.toUnsignedInt(bytes.getShort());
        if (reserved != 0) throw new IllegalArgumentException("Reserved field must be zero");
        int expectedCrc = crc16CcittFalse(Arrays.copyOf(raw, COVERED_SIZE));
        if (actualCrc != expectedCrc) throw new IllegalArgumentException("CRC-16/CCITT-FALSE mismatch");
        return new HilPacket(cmdId, channel, flags, timestampUs, value);
    }

    /** CRC-16/CCITT-FALSE: poly 0x1021, init 0xFFFF, no reflection, xor-out 0. */
    public static int crc16CcittFalse(byte[] bytes) {
        int crc = 0xFFFF;
        for (byte item : bytes) {
            crc ^= Byte.toUnsignedInt(item) << 8;
            for (int bit = 0; bit < 8; bit++) {
                crc = (crc & 0x8000) != 0 ? ((crc << 1) ^ 0x1021) : (crc << 1);
                crc &= 0xFFFF;
            }
        }
        return crc;
    }

    public static byte[] rawFromHex(String hex) {
        return HexFormat.of().parseHex(hex);
    }
}
