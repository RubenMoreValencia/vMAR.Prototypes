# vMAR.Prototypes 0.3.5

Domain-independent C23 prototype-learning library for DSNeuralRNAS / vMAR. Author: Dr. Rubén Alexander More Valencia. [Español](README.es.md) · [MIT](LICENSE) · [API inventory](docs/API_INVENTARIO.es.md) · [Release notes](RELEASE_NOTES.md).

## Capabilities

- Immutable arithmetic-mean centroids, Euclidean distance and stable softmax scores.
- Separate calibration, accept/caution/reject and optional geometric gate.
- Copy-on-write incremental learning, origin/event ledger and revision-bound recalibration.
- Static snapshots (`VMARPT01`) and incremental checkpoints (`VMARPI01`) with optional matched calibration; no fitting during recovery.
- Exact static projection; no automatic class discovery, promotion or schema change.

This native implementation was accepted during vMAR.Image O.5. Image is a consumer, not a dependency. See [static persistence](docs/PT_PERSISTENCE_V1.es.md), [geometric gate](docs/PT_GEOMETRIC_GATE_CANDIDATE.es.md) and [incremental checkpoints](docs/PT_INCREMENTAL_CHECKPOINT_V1.es.md). Historical PT-P1 records are retained; their hashes describe earlier versions, not the current core.

## Build, test and install

C23-capable compiler, CMake 3.21+, POSIX filesystem for snapshot saves; Python 3 for the optional ctypes example. From a fresh directory:

```sh
CC=clang sh scripts/validate_release.sh
```

Runs 12 CTest cases, static/shared builds, installation, external CMake consumer and Python example. Alternatively:

```sh
cmake -S . -B build-cmake -DVMAR_PROTO_BUILD_SHARED=ON
cmake --build build-cmake --parallel
ctest --test-dir build-cmake --output-on-failure
cmake --install build-cmake --prefix "$PWD/stage"
```

```cmake
find_package(vmar_prototypes 0.3.5 CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE vmar_prototypes::prototypes)
```

`make check CC=clang` provides a static alternative. Distribution version 0.3.5 differs from frozen PT-F1 macros 0.1.0. No stable binary ABI 1.0 guarantee. Checksums detect corruption, not authentication; exact quantile recalibration needs original consumer references. Historical R oracles are separate. `scripts/validate_pt_p1_macos.sh` is an older historical gate and must not be used to validate the new core hashes.

## Ecosystem integration

[vMAR.Image](https://github.com/RubenMoreValencia/vMAR.Image) 0.4.12 consumes these native sources; its public examples integrate Image, Prototypes and [vMAR.ML](https://github.com/RubenMoreValencia/vMAR.ML) 0.1.0. Neither library is required to compile Prototypes.
