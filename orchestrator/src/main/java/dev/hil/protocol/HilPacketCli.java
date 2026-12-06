package dev.hil.protocol;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.HexFormat;

/** Small deterministic CLI used by the cross-language codec test. */
public final class HilPacketCli {
    private HilPacketCli() {}

    public static void main(String[] args) {
        if (args.length != 2) throw new IllegalArgumentException("Usage: encode <raw-hex> | decode <frame-hex>");
        switch (args[0]) {
            case "encode" -> {
                byte[] raw = HexFormat.of().parseHex(args[1]);
                if (raw.length != HilPacket.PACKET_SIZE) throw new IllegalArgumentException("Expected 16 raw bytes");
                ByteBuffer fields = ByteBuffer.wrap(raw).order(ByteOrder.LITTLE_ENDIAN);
                int cmdId = Byte.toUnsignedInt(fields.get());
                int channel = Byte.toUnsignedInt(fields.get());
                int flags = Short.toUnsignedInt(fields.getShort());
                long timestamp = Integer.toUnsignedLong(fields.getInt());
                long value = Integer.toUnsignedLong(fields.getInt());
                int reserved = Short.toUnsignedInt(fields.getShort());
                if (reserved != 0) throw new IllegalArgumentException("Reserved bytes must be zero");
                System.out.println(HexFormat.of().formatHex(new HilPacket(cmdId, channel, flags, timestamp, value).encode()));
            }
            case "decode" -> {
                HilPacket packet = HilPacket.decode(HexFormat.of().parseHex(args[1]));
                System.out.printf("%02x %02x %04x %08x %08x%n", packet.cmdId(), packet.channel(),
                        packet.flags(), packet.timestampUs(), packet.value());
            }
            default -> throw new IllegalArgumentException("Expected encode or decode");
        }
    }
}
