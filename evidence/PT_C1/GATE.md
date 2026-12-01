# PT-C1 — Validación de empaquetado e integración

Preparado 2026-12-01. **Estado: paquete candidato; validación macOS de instalación pendiente.**

## Fuentes matemáticas

No se editaron `prototypes.h/.c`, `calibration.h/.c`, `incremental.h/.c` ni `recalibration.h/.c`. Los SHA-256 de las primeras tres capas coinciden con las referencias históricas registradas por Rubén; el cuarto módulo es el de PT-F3-F2 cerrado. Registrar sus hashes actuales en el manifiesto final PT-C1.

## Puerta 1 — C23, CLion

Desde la nueva carpeta `vMAR.Prototypes_PT-C1_C23`:

```sh
cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Debug \
  -DVMAR_PROTO_BUILD_TESTS=ON -DVMAR_PROTO_BUILD_EXAMPLES=ON
cmake --build build-cmake --parallel
ctest --test-dir build-cmake --output-on-failure
./build-cmake/test_pt_f1
./build-cmake/test_pt_f2
./build-cmake/test_pt_f3
./build-cmake/test_pt_f3_f2
./build-cmake/vmar_proto_generic_features
./build-cmake/vmar_proto_telemetry_incremental
```

Esperado: `10/10` CTest y los 161 contratos antiguos (`31+35+67+28`) inalterados. En el entorno de preparación se compilaron los dos ejemplos con GCC C23, pero no se han ejecutado aún con AppleClang.

## Puerta 2 — Instalación y consumidor independiente

```sh
cmake --install build-cmake --prefix "$(pwd)/stage"
cmake -S examples/consumer -B build-consumer \
  -DCMAKE_PREFIX_PATH="$(pwd)/stage"
cmake --build build-consumer --parallel
./build-consumer/vmar_external_consumer
```

Confirmar que el consumidor encuentra `vmar_prototypesConfig.cmake`, el target exportado, cabeceras y archivo estático instalado. La instalación en `stage` es recuperable; no altera el sistema.

## Puerta 3 — Compatibilidad e integridad

```sh
shasum -a 256 \
  src/prototypes.c include/vmar_prototypes/prototypes.h \
  src/calibration.c include/vmar_prototypes/calibration.h \
  src/incremental.c include/vmar_prototypes/incremental.h \
  src/recalibration.c include/vmar_prototypes/recalibration.h
```

Documentar la salida, compararla con las referencias de PT-F1…PT-F3-F2, y ejecutar `shasum -a 256` sobre CMake, documentación y ejemplos para un manifiesto de distribución. No declarar PT-C1 cerrado hasta confirmación de AppleClang, pruebas de instalación y hashes.

## Consolidación de evidencias previas

Las actas PT-F1, PT-F2, PT-F3-F1 y PT-F3-F2 fueron cerradas a partir de los logs de Rubén: CTest 2/2, 4/4, 6/6 y 8/8; paridad R–C23 a `1e-12` y manifiestos SHA-256 8/8, 14/14, 18/18 y 22/22. **No** se regeneran aquí los oráculos R en Mac ni se presentan CSV ausentes como evidencia local; se preserva la trazabilidad histórica.
