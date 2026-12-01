# vMAR.Prototypes PT-F3-F2 — recalibración incremental C23

Proyecto independiente construido sobre las referencias cerradas PT-F1, PT-F2 y PT-F3-F1. Añade **solo** `include/vmar_prototypes/recalibration.h` y `src/recalibration.c` al núcleo matemático previo.

## Nueva capacidad

- Calibración de las revisiones incrementales 1 y 2 con muestras de entrenamiento y calibración independientes.
- Verificación de esquema, dimensiones, clases, conteos y centroides del conjunto de entrenamiento de referencia.
- Umbrales por cuantiles `type=7` y radios geométricos por clase.
- Decisión vinculada a `(revision, instantánea de modelo)`; rechazo de calibración de otra revisión/rama.
- Errores atómicos cuando faltan aciertos, hay origen solapado o entrenamiento inconsistente.

El primer corte verifica algebra y contratos sobre datos de referencia 2D, no desempeño estadístico general de imágenes. Una instantánea no reemplaza un registro criptográfico completo de procedencia. Consultar `docs/ADR/PT-F3-ADR-006-recalibration.md`.

Secuencia obligatoria: **CLion C23 → RStudio R32/R128 → paridad R–C23 → SHA-256**. Comandos exactos en `evidence/PT_F3_F2/GATE.md`.
