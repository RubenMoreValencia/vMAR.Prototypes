# vMAR.Prototypes 0.3.5

Biblioteca C23 independiente del dominio de DSNeuralRNAS / vMAR. Autor: Dr. Rubén Alexander More Valencia. [English](README.md) · [MIT](LICENSE) · [API](docs/API_INVENTARIO.es.md).

Consolida la matemática validada en O.5 de vMAR.Image: centroides, distancias, calibración, puerta geométrica, aprendizaje incremental copy-on-write, ledger de orígenes/eventos, recalibración por revisión, persistencia VMARPT01 y checkpoints VMARPI01. No depende de Image ni de ML para compilarse. El consumidor define su representación, etiquetas y condiciones de utilización.

```sh
CC=clang sh scripts/validate_release.sh
```

Requiere C23, CMake >= 3.21 y Python 3 para el ejemplo ctypes. Ejecuta 12 CTest, instalación y consumidores externos. `make check CC=clang` es una alternativa estática. Véase [README en inglés](README.md) para `find_package(vmar_prototypes 0.3.5 CONFIG REQUIRED)`.

- [Persistencia estática](docs/PT_PERSISTENCE_V1.es.md) y [checkpoints](docs/PT_INCREMENTAL_CHECKPOINT_V1.es.md).
- [Puerta geométrica](docs/PT_GEOMETRIC_GATE_CANDIDATE.es.md) y [notas de versión](RELEASE_NOTES.md).
- [vMAR.Image](https://github.com/RubenMoreValencia/vMAR.Image) 0.4.12 y [vMAR.ML](https://github.com/RubenMoreValencia/vMAR.ML) 0.1.0.

Los checkpoints no incluyen todos los vectores originales; recalibrar exactamente exige referencias del consumidor. FNV no autentica archivos. Las evidencias PT-P1 son históricas, no describen las huellas de esta versión. No se garantiza ABI estable 1.0 ni rendimiento universal.
