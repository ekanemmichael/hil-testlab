# HIL wire protocol (Milestone 1)

## Fixed packet

Every decoded packet is exactly **16 bytes**. All multibyte values use little-endian byte order.

| Offset | Size | Field | Meaning |
|---:|---:|---|---|
| 0 | 1 | `cmd_id` | `0x01` SET_REG, `0x02` INJECT_FAULT, `0x03` ARM_CAPTURE, `0x10` EDGE_EVENT, `0x11` ACK |
| 1 | 1 | `channel` | Pin or virtual peripheral index |
| 2 | 2 | `flags` | Command-specific edge, fault, or status flags |
| 4 | 4 | `timestamp_us` | Probe hardware timestamp in microseconds |
| 8 | 4 | `value` | Command-specific payload, pulse width, or delay |
| 12 | 2 | `reserved` | Must be zero; included so the declared 16-byte packet and CRC coverage agree |
| 14 | 2 | `crc16` | CRC-16/CCITT-FALSE of bytes 0 through 13, stored little-endian |

The field widths in the request total 14 bytes including CRC, while the required wire packet and CRC coverage specify 16 bytes and 14 covered bytes. This specification resolves that mismatch with a zero-valued 16-bit reserved field at offsets 12–13. Future versions may assign meaning to it; version 1 decoders reject nonzero values.

## Framing and checksum

The 16-byte packet is COBS-encoded, then terminated by one `0x00` delimiter. The delimiter is not part of the COBS payload. An encoded packet is at most 18 bytes including its delimiter.

CRC parameters are CRC-16/CCITT-FALSE: polynomial `0x1021`, initial value `0xFFFF`, input/output reflected = false, xor-out `0x0000`. CRC is computed over the unencoded bytes at offsets 0–13 and stored least-significant byte first.

## Shared test vector

The canonical packet has fields `cmd_id=0x02`, `channel=0x07`, `flags=0x1234`, `timestamp_us=0x01020304`, and `value=0xA1B2C3D4`. See `test-vectors.txt` for raw bytes, CRC, and its COBS-framed representation. Java and C++ test suites both assert this vector; the cross-language script additionally pipes each implementation's encoded output through the other's decoder.
