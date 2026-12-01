# PT-F1: evidencia de implementación 0.1.0

## Verificaciones ejecutadas en este entorno

- GCC 14.2.0, `-std=c2x -O2 -Wall -Wextra -Wpedantic -Werror`.
- `make check`: **PASS**, código de salida 0, 31 aserciones de contratos C.
- `reference/check_analytic.py`: **PASS**, 2 filas, tolerancias 1e-12.
- Compilación ASan+UBSan: **PASS**, código de salida 0 al ejecutar con
  `ASAN_OPTIONS=detect_leaks=0`.
- LeakSanitizer: **NO VERIFICADO**. El entorno no permite LSAN bajo ptrace.
- CMake/CTest: **NO EJECUTADO** (herramientas no disponibles en este entorno).
- Oráculo R Img3232 / Img128128: **PENDIENTE** de ejecución en RStudio.
- Paridad R-C23: **PENDIENTE** hasta `compare_pt_f1.py` con dos CSV R genuinos.

## Criterio de aceptación

El núcleo C23 compilable y las pruebas matemáticas pasan. No se declara
**PT-F1 cerrado científicamente** hasta verificar los oráculos R originales,
la paridad cruzada y, cuando esté disponible, CMake/CTest.

## Ejecución reproducible

```sh
make check
python3 reference/check_analytic.py
```

En RStudio, ejecutar `reference/run_in_RStudio_PT_F1.R` con dos variables de
entorno que apunten a los ZIP originales. Luego:

```sh
python3 reference/compare_pt_f1.py evidence/PT_F1/pt_f1_r.csv build/pt_f1_c.csv
python3 reference/compare_pt_f1.py evidence/PT_F1/pt_f1_r128.csv build/pt_f1_c.csv
```
