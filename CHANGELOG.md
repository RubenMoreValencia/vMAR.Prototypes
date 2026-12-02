# Changelog

## 0.3.5 — O.5 validated source distribution

- VMARPI01 incremental checkpoints, ledger inspection and exact static projection.
- Revision-bound recalibration checks actual training origin membership.
- VMARPT01 static snapshots and optional geometric gate retained.
- Publication metadata and build/consumer wrappers updated; no new numerical algorithm.

## 0.3.4 — O.5-A candidate

- Static native model/calibration snapshot V1, exact binary64 state, bounded decoder, no-overwrite publication.
- Matched calibration identity and original policy inspection, no incremental persistence yet.

## 0.3.3 — R2-O candidate

- Unpublished additive geometric decision gate candidate. Existing policy is unchanged.


## v0.3.2-ptp1 — Candidato de publicación (2026-12-01)

- Preparación del repositorio público a partir de la consolidación PT-C1 validada.
- Mismos archivos matemáticos C23 (`prototypes`, `calibration`, `incremental`, `recalibration`).
- Instalación CMake, paquete `find_package`, ejemplos C23 genéricos y consumidor externo.
- Exclusión de archivos auxiliares de macOS en la instalación de documentación.
- Oráculos R32/R128 parametrizados mediante `VMAR_R32_PROJECT_DIR` y `VMAR_R128_PROJECT_DIR` para eliminar rutas privadas del repositorio.
- Documentación de funciones, contratos, limitaciones, ADR, síntesis de evidencias, estrategia y metadatos de cita.
- **Publicación aún no ejecutada**; la etiqueta se aplicará únicamente después del control final del paquete.
- Ejemplo opcional Python 3 con `ctypes` y biblioteca compartida C23; sin modificaciones en los ocho archivos matemáticos congelados.

### Historial experimental cerrado

| Etapa | Resultado validado por el investigador |
| --- | --- |
| PT-F1 | Centroides/puntuaciones C23 y oráculos R32/R128; 31 aserciones |
| PT-F2 | Calibración y rechazo; +35 aserciones |
| PT-F3-F1 | Actualización incremental equivalente a refit; +67 aserciones |
| PT-F3-F2 | Recalibración por revisión; +28 aserciones |
| PT-C1 | Instalación CMake y consumidor externo; 10/10 CTest |

## Política

La etiqueta preliminar de distribución **no equivale** a declarar estabilidad ABI 1.0. Los macros de versión PT-F1 se preservan por trazabilidad histórica y difieren de la versión de distribución en CMake, como documenta `docs/PUBLICACION_VERSIONADO.es.md`.
