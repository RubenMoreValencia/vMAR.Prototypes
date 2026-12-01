#!/bin/sh
# Puerta reproducible de instalación, consumo y paridad FFI en macOS.
set -eu
cd "$(dirname "$0")/.."

echo "[1/6] Integridad de los 8 archivos matemáticos"
shasum -a 256 -c evidence/PT_P1_FINAL/core_sha256.txt

echo "[2/6] Configuración y compilación C23 compartida y estática"
cmake -S . -B build-ptp1-final -DCMAKE_BUILD_TYPE=Debug \
  -DVMAR_PROTO_BUILD_TESTS=ON -DVMAR_PROTO_BUILD_EXAMPLES=ON \
  -DVMAR_PROTO_BUILD_SHARED=ON
cmake --build build-ptp1-final --parallel

echo "[3/6] Diez pruebas CTest"
ctest --test-dir build-ptp1-final --output-on-failure

echo "[4/6] Consumidor Python de la biblioteca C23"
python3 examples/python_ctypes.py --library build-ptp1-final/libvmar_prototypes.dylib

echo "[5/6] Instalación privada y consumidor CMake externo"
cmake --install build-ptp1-final --prefix "$(pwd)/stage"
test -f stage/lib/libvmar_prototypes.a
test -f stage/lib/libvmar_prototypes.dylib
test -f stage/include/vmar_prototypes/prototypes.h
test -f stage/lib/cmake/vmar_prototypes/vmar_prototypesConfig.cmake
cmake -S examples/consumer -B build-ptp1-consumer \
  -DCMAKE_PREFIX_PATH="$(pwd)/stage"
cmake --build build-ptp1-consumer --parallel
./build-ptp1-consumer/vmar_external_consumer

echo "[6/6] Integridad matemática posterior a instalación"
shasum -a 256 -c evidence/PT_P1_FINAL/core_sha256.txt
echo "PT-P1-Final macOS installation, consumer and Python gates PASS"
