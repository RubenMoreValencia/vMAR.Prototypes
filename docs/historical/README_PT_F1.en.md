# vMAR.Prototypes

Domain-independent prototype learning in ISO C23 for the DSNeuralRNAS / vMAR
ecosystem. PT-F1 implements one arithmetic-mean centroid per class, L2
distance, negative-distance scores, stable softmax, and batch prediction.

The first version is intentionally not an image library, neural engine or
meta-controller. It uses no external learning package.

## Build and test

```sh
cmake -S . -B build-cmake -DVMAR_PROTO_BUILD_TESTS=ON
cmake --build build-cmake
ctest --test-dir build-cmake --output-on-failure
```

Alternatively, run `make check` and `python3 reference/check_analytic.py`.

The C23 test fixture is emitted by `build/emit_pt_f1` to
`build/pt_f1_c.csv`. For independent R source parity, see
`README.es.md` and `reference/run_in_RStudio_PT_F1.R`.

**Evidence status:** GCC/Make contract checks pass. Full PT-F1 scientific
closure requires independently executed R32/R128 oracles and R-C23 comparison;
see `evidence/PT_F1/GATE.md`.

Copyright 2026 Dr. Rubén Alexander More Valencia, MIT licensed.
