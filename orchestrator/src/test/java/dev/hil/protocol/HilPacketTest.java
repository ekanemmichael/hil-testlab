package dev.hil.protocol;

import static org.junit.jupiter.api.Assertions.assertArrayEquals;
import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

import java.nio.charset.StandardCharsets;
import java.util.HexFormat;
import org.junit.jupiter.api.Test;

class HilPacketTest {
    private static final HilPacket VECTOR = new HilPacket(0x02, 0x07, 0x1234, 0x01020304L, 0xA1B2C3D4L);

    @Test
    void encodesCanonicalRawPacketAndRoundTrips() {
        byte[] raw = VECTOR.toRawBytes();
        assertEquals("0207341204030201d4c3b2a10000d6", HexFormat.of().formatHex(raw, 0, 15));
        assertEquals("0207341204030201d4c3b2a10000d66a", HexFormat.of().formatHex(raw));
        assertEquals("0d0207341204030201d4c3b2a10103d66a00",
            HexFormat.of().formatHex(VECTOR.encode()));
        assertEquals(16, raw.length);
        assertEquals(VECTOR, HilPacket.decode(VECTOR.encode()));
    }

    @Test
    void implementsStandardCcittFalseCheckValue() {
        assertEquals(0x29B1, HilPacket.crc16CcittFalse("123456789".getBytes(StandardCharsets.US_ASCII)));
    }

    @Test
    void rejectsCorruptedFramesAndMissingDelimiter() {
        byte[] corrupted = VECTOR.encode();
        corrupted[1] ^= 1;
        assertThrows(IllegalArgumentException.class, () -> HilPacket.decode(corrupted));
        assertThrows(IllegalArgumentException.class,
                () -> HilPacket.decode(java.util.Arrays.copyOf(VECTOR.encode(), VECTOR.encode().length - 1)));
    }

    @Test
    void cobsHandlesEmbeddedZeros() {
        HilPacket packet = new HilPacket(0x10, 0, 0, 0, 0);
        assertArrayEquals(packet.toRawBytes(), decodedRaw(packet.encode()));
    }

    private static byte[] decodedRaw(byte[] frame) {
        // Decode then reserialize: also asserts both framing and CRC validation.
        return HilPacket.decode(frame).toRawBytes();
    }
}
