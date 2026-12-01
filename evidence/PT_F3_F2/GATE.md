# PT-F3-F2 — Protocolo experimental y criterios de cierre

Preparación: 2026-12-01. **Estado: IMPLEMENTADO LOCALMENTE / MAC PENDIENTE.**

## Resumen de resultados locales

| Verificación | Resultado |
| --- | --- |
| GCC C23 `make check` limpio | PASS |
| PT-F1 regresión | 31 aserciones PASS |
| PT-F2 regresión | 35 aserciones PASS |
| PT-F3-F1 regresión | 67 aserciones PASS |
| PT-F3-F2 calibración de revisión | 28 aserciones PASS |
| Emisor PT-F3-F2 C23 | 10 registros: 2 revisiones × 5 consultas |
| AddressSanitizer + UBSan | PASS, con LeakSanitizer deshabilitado por restricción del entorno |
| Fuentes PT-F1, PT-F2, PT-F3-F1 | Hashes locales idénticos a versiones cerradas |
| AppleClang / CLion / CTest en Mac | Pendiente |
| Oráculos R32 y R128 independientes | Pendiente |
| Equivalencia R–C23 `1e-12` | Pendiente |
| Integridad SHA-256 de evidencias Mac | Pendiente |

## Primera etapa — CLion C23

Descomprimir en carpeta **nueva** `vMAR.Prototypes_PT-F3_F2_C23` y abrirla como proyecto CMake en CLion. En la terminal desde su raíz:

```sh
cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Debug -DVMAR_PROTO_BUILD_TESTS=ON
cmake --build build-cmake --parallel
ctest --test-dir build-cmake --output-on-failure
./build-cmake/test_pt_f1
./build-cmake/test_pt_f2
./build-cmake/test_pt_f3
./build-cmake/test_pt_f3_f2
mkdir -p build
./build-cmake/emit_pt_f1 > build/pt_f1_c.csv
./build-cmake/emit_pt_f2 > build/pt_f2_c.csv
./build-cmake/emit_pt_f3 > build/pt_f3_c.csv
./build-cmake/emit_pt_f3_f2 > build/pt_f3_f2_c.csv
```

Esperado: **8/8 CTest** y 31, 35, 67 y 28 aserciones en cada ejecutable. No declarar etapa C aprobada antes de observar los resultados AppleClang reales.

## Segunda etapa — RStudio R32/R128

Sólo después de la verificación C23. Ejecución en RStudio:

```r
setwd("/ruta/local/a/vMAR.Prototypes")
stopifnot(file.exists("reference/run_in_RStudio_PT_F3_F2.R"))
source("reference/run_in_RStudio_PT_F3_F2.R", encoding = "UTF-8")
print(resultado32)
print(resultado128)
```

Utiliza funciones originales de los repositorios Img3232 y Img128128, con cuantiles tipo 7, reentrenamiento desde filas acumuladas de cada revisión y calibración independiente. **No lee el CSV C23 ni usa un objeto derivado de C como oráculo.**

Esperado: 10 filas en cada `evidence/PT_F3_F2/pt_f3_f2_r32.csv` y `pt_f3_f2_r128.csv`.

## Tercera etapa — Paridad independiente

Desde la Terminal CLion, en la raíz del proyecto:

```sh
python3 reference/compare_pt_f3_f2.py evidence/PT_F3_F2/pt_f3_f2_r32.csv build/pt_f3_f2_c.csv
python3 reference/compare_pt_f3_f2.py evidence/PT_F3_F2/pt_f3_f2_r128.csv build/pt_f3_f2_c.csv
```

Coincidencia numérica `abs_tol=rel_tol=1e-12` y coincidencia exacta de clases, revisiones, decisiones y razones. No se permite declarar paridad solo por haber generado dos CSV.

## Cuarta etapa — SHA-256 de integridad

```sh
shasum -a 256 \
  CMakeLists.txt \
  include/vmar_prototypes/prototypes.h include/vmar_prototypes/calibration.h \
  include/vmar_prototypes/incremental.h include/vmar_prototypes/recalibration.h \
  src/prototypes.c src/calibration.c src/incremental.c src/recalibration.c \
  tests/test_pt_f1.c tests/test_pt_f2.c tests/test_pt_f3.c tests/test_pt_f3_f2.c \
  tests/emit_pt_f3_f2.c reference/run_in_RStudio_PT_F3_F2.R \
  reference/compare_pt_f3_f2.py \
  build/pt_f1_c.csv build/pt_f2_c.csv build/pt_f3_c.csv build/pt_f3_f2_c.csv \
  evidence/PT_F3_F2/pt_f3_f2_r32.csv evidence/PT_F3_F2/pt_f3_f2_r128.csv \
  > evidence/PT_F3_F2/07-sha256-macos.txt
shasum -a 256 -c evidence/PT_F3_F2/07-sha256-macos.txt
```

Verificar los hashes de las fuentes congeladas PT-F1, PT-F2 y PT-F3-F1. Solo después de todos los PASS y la integridad se propone cierre PT-F3-F2.

## Alcance y límites de la prueba

El contrato enlaza una calibración con una revisión y una **instantánea exacta** de clases, conteos, centroides, esquema y temperatura. Esto impide reutilización accidental en revisiones diferentes, e incluso en dos ramas con igual número de revisión pero centroide diferente. No es identidad criptográfica ni prueba global de procedencia: el consumidor debe aportar un conjunto completo y auténtico de orígenes. La coherencia de entrenamiento se verifica a nivel de conteos y medias; dos conjuntos distintos con los mismos conteos y medias no pueden distinguirse sin consultar un ledger externo o huella verificable. Para uso en producción se requiere persistencia y vinculación de procedencia a estado canónico en una fase futura.
