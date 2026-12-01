# vMAR.Prototypes — C23 library (PT-P1 release candidate)

MIT licensed, domain-independent prototype library for the DSNeuralRNAS / vMAR ecosystem. Project author: Dr. Rubén Alexander More Valencia.

This **release candidate** consolidates previously verified mathematical layers, without changing their source files:

1. PT-F1: one arithmetic-mean centroid per class; Euclidean distance; negative-distance score; stable softmax.
2. PT-F2: grouped calibration and accept / cautious-accept / reject policy.
3. PT-F3-F1: immutable incremental centroid updates and event/origin tracking.
4. PT-F3-F2: recalibration bound to a model revision and its mathematical snapshot.

## Configure, build and test

```sh
cmake -S . -B build-cmake -DVMAR_PROTO_BUILD_TESTS=ON -DVMAR_PROTO_BUILD_EXAMPLES=ON
cmake --build build-cmake --parallel
ctest --test-dir build-cmake --output-on-failure
```

Ten tests are expected: eight regression/fixture tests plus two image-independent examples. On a GCC C23 toolchain, `make check` is also available.

## Python usage (optional)

Python 3 can load the same C23 mathematics with the standard-library `ctypes` module:

```sh
cmake -S . -B build-python -DVMAR_PROTO_BUILD_SHARED=ON
cmake --build build-python --parallel
python3 examples/python_ctypes.py --library build-python/libvmar_prototypes.dylib
```

On Linux use `libvmar_prototypes.so`. See the [Python integration guide](docs/PYTHON_C23.es.md).

## Install and consume

```sh
cmake --install build-cmake --prefix "$(pwd)/stage"
cmake -S examples/consumer -B build-consumer -DCMAKE_PREFIX_PATH="$(pwd)/stage"
cmake --build build-consumer --parallel
./build-consumer/vmar_external_consumer
```

An external CMake project needs only:

```cmake
find_package(vmar_prototypes 0.3.2 CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE vmar_prototypes::prototypes)
```

The package CMake version is `0.3.2`; PT-F1 legacy version macros in `prototypes.h` remain `0.1.0` to preserve the frozen source. This distinction is documented in [the release strategy](docs/PUBLICACION_VERSIONADO.es.md).

## Documentation

- [Spanish consolidated README](README_PT_C1.es.md)
- [API inventory](docs/API_INVENTARIO.es.md)
- [Scientific synthesis and boundaries](docs/SINTESIS_CIENTIFICA.es.md)
- [Publication strategy](docs/PUBLICACION_VERSIONADO.es.md)
- [Consolidation acceptance gate](evidence/PT_C1/GATE.md)
- [PT-P1-Final publication gate](docs/PT-P1_FINAL_CIERRE.es.md)

PT-C1 was verified on the researcher's Mac: 10/10 CTest tests, external CMake install/consumer PASS and 18/18 SHA-256 manifest checks. The PT-P1 **release package** still requires fresh verification and explicit destination approval; no public repository or release has been created yet. See [PT-P1 publication checklist](docs/PT-P1_PUBLICACION.es.md).
