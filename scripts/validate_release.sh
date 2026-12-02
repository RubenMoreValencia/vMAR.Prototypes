#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
B=${1:-"$ROOT/build-release"}; mkdir "$B"; B=$(CDPATH= cd -- "$B" && pwd)
cmake -S "$ROOT" -B "$B/native" -DCMAKE_INSTALL_PREFIX="$B/stage" -DBUILD_TESTING=ON -DVMAR_PROTO_BUILD_SHARED=ON
cmake --build "$B/native" --parallel "${VMAR_BUILD_JOBS:-4}"
ctest --test-dir "$B/native" --output-on-failure
cmake --install "$B/native"
cmake -S "$ROOT/examples/consumer" -B "$B/consumer" -DCMAKE_PREFIX_PATH="$B/stage"
cmake --build "$B/consumer" --parallel "${VMAR_BUILD_JOBS:-4}"
"$B/consumer/vmar_external_consumer"
case "$(uname -s)" in Darwin) EXT=dylib;; Linux) EXT=so;; *) exit 2;; esac
python3 "$ROOT/examples/python_ctypes.py" --library "$B/stage/lib/libvmar_prototypes.$EXT"
printf '%s\n' "VMAR PROTOTYPES 0.3.5 RELEASE PASS: $B"
