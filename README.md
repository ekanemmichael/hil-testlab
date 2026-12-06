# Low-Cost HIL Test Lab

Milestone 1 implements the shared fixed-layout `HilPacket` codecs in C++20 and Java 25, the protocol test vector, and native/unit/cross-language verification. Firmware execution engines, transports, and the orchestrator runner are reserved for later milestones.

## Layout

- `protocol/` — wire format and canonical test vector.
- `firmware-probe/` — host-buildable C++20 codec, test executable, and interop CLI.
- `orchestrator/` — Java 25 Maven codec, JUnit tests, and interop CLI; `jSerialComm` and SnakeYAML dependencies are declared for later milestones.
- `examples/` — initial overcurrent motor test specification.
- `scripts/test-cross-language.sh` — builds/runs both suites and verifies both encoder-to-foreign-decoder directions.

## Verify Milestone 1

Requirements: CMake 3.20+, a C++20 compiler, Maven, and JDK 25. From the repository root:

```sh
cmake -S firmware-probe -B build/firmware
cmake --build build/firmware
ctest --test-dir build/firmware --output-on-failure
mvn -f orchestrator/pom.xml test
sh scripts/test-cross-language.sh
```

The 16-byte layout includes a zero-valued reserved word at offsets 12–13. This reconciles the requested 16-byte packet and CRC coverage of bytes 0–13 with the listed fields, whose widths otherwise total only 14 bytes. See [protocol/PROTOCOL.md](protocol/PROTOCOL.md).
