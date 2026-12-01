# vMAR.Prototypes

Biblioteca de prototipos **C23**, independiente del dominio, del ecosistema
DSNeuralRNAS/vMAR. El hito PT-F1 implementa un centroide por clase, media
aritmética, distancia L2, puntuación `-distancia`, softmax estable y predicción
por lotes. No hay componentes PNG, entrenamiento neuronal ni meta-control.

## Compilación y validación

Con CMake/CTest:

```sh
cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Debug -DVMAR_PROTO_BUILD_TESTS=ON
cmake --build build-cmake --parallel
ctest --test-dir build-cmake --output-on-failure
```

Con GCC y Make (misma fuente C23):

```sh
make check
python3 reference/check_analytic.py
```

## Paridad real R-C23

Las funciones `.score_centroides` y `.softmax_img3232` se cargan directamente
desde `R/06_modelo_centroides_img3232.R` del ZIP histórico, sin reescribirlas.
En RStudio, desde la raíz de este proyecto:

```r
Sys.setenv(IMG3232_REFERENCE_ZIP="/ruta/Img3232.DSNeuralRNAS.zip")
Sys.setenv(IMG128128_REFERENCE_ZIP="/ruta/Img128128.DSNeuralRNAS.zip")
source("reference/run_in_RStudio_PT_F1.R", encoding="UTF-8")
```

Después, desde terminal:

```sh
python3 reference/compare_pt_f1.py evidence/PT_F1/pt_f1_r.csv build/pt_f1_c.csv
python3 reference/compare_pt_f1.py evidence/PT_F1/pt_f1_r128.csv build/pt_f1_c.csv
```

La ejecución R produce su propio CSV, `sessionInfo.txt` y `locale.txt`. Nunca
debe declararse paridad R-C23 sin ejecutar el script y el comparador.

## Contrato de la primera versión

- `schema_id` no vacío y menor de 96 bytes, idéntico entre train y query.
- Clases `uint32_t` únicas y catálogo explícito; ninguna clase vacía en fit.
- Datos `double` finitos; matrices row-major, `row_stride` en doubles.
- Punteros y `struct_size` validados; no se aceptan matrices sin dimensión.
- Predicciones B×K, incluso con B=1 y K=1; caso K=1 no implica confianza.
- Empates exactos por posición del catálogo; el indicador `tie_flags` lo registra.
- La salida no se modifica ante un error; el workspace puede modificarse.
- `normalized_scores` es una puntuación, no una probabilidad calibrada.
- El consumidor libera modelos mediante `vmar_proto_model_destroy()`.

No implementado en PT-F1: calibración, rechazo operativo, aprendizaje
incremental, persistencia, interfaz Python y adaptadores Image/ML. Sus hitos
son PT-F2 a PT-F7.

## Referencia científica

Documento rector: *vMAR Prototypes Especificación científica y arquitectura
C23 PT-F0*, 1 de diciembre de 2026, Dr. Rubén Alexander More Valencia.
