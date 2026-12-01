# vMAR.Prototypes PT-F3-F1 — biblioteca C23 incremental

Se conserva PT-F1 y PT-F2 y se añade la extensión `incremental.h/.c`.
No sustituye la biblioteca PT-F2 cerrada: es un proyecto independiente de
prueba con regresión completa de hitos anteriores.

**Contratos añadidos:** estado opaco e inmutable, revisión creciente por evento,
verificación de orígenes reservados y duplicados, actualización atómica,
predicción por distancias y softmax matemáticamente equivalente al refit,
estado de calibración `STALE` y recibo de cada transacción.

La API PT-F3-F1 **no** acepta una calibración PT-F2 anterior como válida tras
una actualización ni ofrece todavía una API de decisión calibrada. La vinculación
de recalibración a huella de revisión pertenece a una puerta posterior.

Documentos: `docs/ADR/PT-F3-ADR-001-005.md` y el protocolo de ejecución y
evidencias `evidence/PT_F3_F1/GATE.md`.

El orden de verificación se mantiene: **CLion C23 → RStudio R32/R128 → paridad
de 18 filas → SHA-256**. No confundir PASS local Linux con cierre Mac.
