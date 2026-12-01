# PT-F3-F1 — Puertas de verificación

Preparado: 2026-12-01. **Estado: PRIMERA BIBLIOTECA COMPILABLE / MAC PENDIENTE.**

## Evidencia de este entorno (no Mac)

| Requisito | Resultado |
| --- | --- |
| GCC C23 `make check` | PASS |
| PT-F1 pruebas | 31 aserciones PASS |
| PT-F2 pruebas | 35 aserciones PASS |
| PT-F3-F1 incremento | 67 aserciones PASS |
| Emisor C23 | 18 filas (3 pasos × 3 consultas × 2 clases) |
| Sanitizadores AddressSanitizer + UBSan | PASS con `ASAN_OPTIONS=detect_leaks=0` |
| LeakSanitizer | No disponible por restricción ptrace del entorno; pendiente en Mac |
| Fuentes PT-F1 `prototypes.c/.h` | Idénticas por SHA-256 |
| Fuentes PT-F2 `calibration.c/.h` | Idénticas por SHA-256 |
| AppleClang, CMake, CTest y ejecución Mac | **PENDIENTE** |
| Oráculos R32/R128 independientes | **PENDIENTE** |
| Paridad R-refit y C23 incremental | **PENDIENTE** |
| SHA-256 de artefactos generados en Mac | **PENDIENTE** |

## Paso 1 — CLion C23, macOS

Descomprimir **en carpeta nueva** `vMAR.Prototypes_PT-F3_F1_C23` y abrirla en CLion. Terminal desde la raíz del proyecto:

```sh
cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Debug -DVMAR_PROTO_BUILD_TESTS=ON
cmake --build build-cmake --parallel
ctest --test-dir build-cmake --output-on-failure
./build-cmake/test_pt_f1
./build-cmake/test_pt_f2
./build-cmake/test_pt_f3
mkdir -p build
./build-cmake/emit_pt_f1 > build/pt_f1_c.csv
./build-cmake/emit_pt_f2 > build/pt_f2_c.csv
./build-cmake/emit_pt_f3 > build/pt_f3_c.csv
```

Esperado: seis pruebas CTest, 31 + 35 + 67 aserciones; CSV F3 de 18 filas. Los datos no deben modificarse entre emisiones ni entre C y R.

## Paso 2 — RStudio después del PASS C23

```r
setwd("/ruta/local/a/vMAR.Prototypes")
stopifnot(file.exists("reference/run_in_RStudio_PT_F3_F1.R"))
source("reference/run_in_RStudio_PT_F3_F1.R", encoding = "UTF-8")
print(resultado32)
print(resultado128)
```

El script cargará las funciones originales de ambos proyectos y reconstruirá **desde las filas concatenadas** cada modelo de referencia para los pasos 0, 1 y 2. Generará `evidence/PT_F3_F1/pt_f3_r32.csv` y `pt_f3_r128.csv`.

## Paso 3 — Paridad C–R desde Terminal CLion

```sh
python3 reference/compare_pt_f3.py evidence/PT_F3_F1/pt_f3_r32.csv build/pt_f3_c.csv
python3 reference/compare_pt_f3.py evidence/PT_F3_F1/pt_f3_r128.csv build/pt_f3_c.csv
```

Se compararán 18 filas y todos los campos: conteo, centroides, distancias, scores, normalización, ganadores, empate, revisión y calibración `STALE`. La paridad no debe darse por lograda hasta observar los dos `PASS` en el Mac.

## Paso 4 — Integridad al finalizar

```sh
shasum -a 256 \
  CMakeLists.txt \
  include/vmar_prototypes/prototypes.h include/vmar_prototypes/calibration.h \
  include/vmar_prototypes/incremental.h \
  src/prototypes.c src/calibration.c src/incremental.c \
  tests/test_pt_f1.c tests/test_pt_f2.c tests/test_pt_f3.c \
  tests/emit_pt_f3.c \
  reference/run_in_RStudio_PT_F3_F1.R reference/compare_pt_f3.py \
  build/pt_f1_c.csv build/pt_f2_c.csv build/pt_f3_c.csv \
  evidence/PT_F3_F1/pt_f3_r32.csv evidence/PT_F3_F1/pt_f3_r128.csv \
  > evidence/PT_F3_F1/07-sha256-macos.txt
shasum -a 256 -c evidence/PT_F3_F1/07-sha256-macos.txt
```

Revisar también que PT-F1 mantenga `30cfe3e25...` en `src/prototypes.c` y `aac01a21...` en `prototypes.h`; PT-F2 `calibration.c/.h` sin alteraciones. No declarar cierre antes de evidencia real.

## Limitaciones formales del primer corte

No se implementan serialización, persistencia, huella portable, remoción de muestras, cambios de catálogo ni decisiones recalibradas después de actualizar. La semántica `STALE` se vuelve parte del contrato y prohíbe el uso de calibración PT-F2 anterior sobre nuevos centroides.
