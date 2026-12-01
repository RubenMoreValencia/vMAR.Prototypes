# vMAR.Prototypes PT-F2 — estado de validación

Fecha de preparación: 2026-12-01. **Estado: IMPLEMENTADO / VALIDACIÓN MAC PENDIENTE.**

## Alcance PT-F2

- Biblioteca estática C23 con PT-F1 intacto (`prototypes.c`, `prototypes.h`).
- Calibración independiente con muestra de entrenamiento y calibración separadas por `origin_id`.
- Umbrales de puntaje normalizado máximo y margen top-2, cuantiles tipo 7.
- Radios geométricos por clase, calculados **solo** sobre entrenamiento.
- Decisiones `ACCEPT`, `CAUTIOUS_ACCEPT`, `REJECT`; razones codificadas y auditables.
- Error explícito si la calibración no tiene suficientes aciertos; K=1 sin margen no genera política.
- No se presentan los puntajes softmax como probabilidades empíricamente calibradas.

## Resultados obtenidos aquí

| Prueba | Resultado |
| --- | --- |
| GCC C23 `make check` | PASS |
| PT-F1 regresión | 31 aserciones PASS |
| PT-F2 calibración y política | 35 aserciones PASS |
| C23 emisor CSV | 5 casos |
| Comparador Python | Comprobación funcional con CSV idénticos; **no** es paridad R–C |
| Identidad SHA-256 de `src/prototypes.c` original vs copia | Igual |
| Identidad SHA-256 de `include/vmar_prototypes/prototypes.h` | Igual |
| AppleClang / CMake / CTest del Mac | Pendiente |
| Oráculo R32 y R128 en RStudio | Pendiente |
| Paridad independiente R32–C23 y R128–C23 | Pendiente |
| Hashes finales después de ejecutar RStudio | Pendiente |

## Secuencia macOS autorizada

Primero, abrir **esta carpeta PT-F2** como proyecto CMake de CLion. En su Terminal:

```sh
cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Debug -DVMAR_PROTO_BUILD_TESTS=ON
cmake --build build-cmake --parallel
ctest --test-dir build-cmake --output-on-failure
./build-cmake/test_pt_f1
./build-cmake/test_pt_f2
mkdir -p build
./build-cmake/emit_pt_f1 > build/pt_f1_c.csv
./build-cmake/emit_pt_f2 > build/pt_f2_c.csv
```

Verificar antes de avanzar que los contratos PT-F1 siguen pasando y que el
resultado `build/pt_f1_c.csv` coincide con el archivo PT-F1 ya aprobado.

Segundo, ejecutar en **RStudio R** el script `reference/run_in_RStudio_PT_F2.R`,
con el directorio de trabajo configurado en la raíz de la carpeta PT-F2. El script
usa por defecto los originales R32/R128 que Rubén mantiene en:

```text
<VMAR_R32_PROJECT_DIR: carpeta del proyecto Img3232.DSNeuralRNAS>
<VMAR_R128_PROJECT_DIR: carpeta del proyecto Img128128.DSNeuralRNAS>
```

La ejecución debe crear `evidence/PT_F2/pt_f2_r32.csv` y
`evidence/PT_F2/pt_f2_r128.csv`. **No cargar oráculos generados en C como
referencia científica R.**

Tercero, de vuelta en la Terminal de CLion, desde la raíz PT-F2:

```sh
python3 reference/compare_pt_f2.py evidence/PT_F2/pt_f2_r32.csv build/pt_f2_c.csv
python3 reference/compare_pt_f2.py evidence/PT_F2/pt_f2_r128.csv build/pt_f2_c.csv
```

Solo después de dos `PASS` independientes, capturar los hashes finales:

```sh
shasum -a 256 CMakeLists.txt include/vmar_prototypes/prototypes.h \
  include/vmar_prototypes/calibration.h src/prototypes.c src/calibration.c \
  tests/test_pt_f1.c tests/test_pt_f2.c tests/emit_pt_f2.c \
  reference/run_in_RStudio_PT_F2.R reference/compare_pt_f2.py \
  build/pt_f1_c.csv build/pt_f2_c.csv \
  evidence/PT_F2/pt_f2_r32.csv evidence/PT_F2/pt_f2_r128.csv \
  > evidence/PT_F2/07-sha256-macos.txt
shasum -a 256 -c evidence/PT_F2/07-sha256-macos.txt
```

No declarar el hito PT-F2 cerrado hasta recibir evidencia real de estas etapas.
