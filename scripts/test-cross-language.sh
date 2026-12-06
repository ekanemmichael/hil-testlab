#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BUILD_DIR=$(mktemp -d)
trap 'rm -rf "$BUILD_DIR"' EXIT

cmake -S "$ROOT/firmware-probe" -B "$BUILD_DIR/cpp" -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build "$BUILD_DIR/cpp" --parallel >/dev/null
mvn -q -f "$ROOT/orchestrator/pom.xml" test

RAW='0207341204030201d4c3b2a100000000'
JAVA_FRAME=$(java -cp "$ROOT/orchestrator/target/classes" dev.hil.protocol.HilPacketCli encode "$RAW")
CPP_DECODED=$("$BUILD_DIR/cpp/hil_packet_cli" decode "$JAVA_FRAME")
[ "$CPP_DECODED" = '02 07 1234 01020304 a1b2c3d4' ]
CPP_FRAME=$("$BUILD_DIR/cpp/hil_packet_cli" encode "$RAW")
JAVA_DECODED=$(java -cp "$ROOT/orchestrator/target/classes" dev.hil.protocol.HilPacketCli decode "$CPP_FRAME")
[ "$JAVA_DECODED" = '02 07 1234 01020304 a1b2c3d4' ]
printf '%s\n' 'Java/C++ cross-language packet codec tests passed'
