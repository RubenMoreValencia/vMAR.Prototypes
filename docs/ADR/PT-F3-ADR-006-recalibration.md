# PT-F3-ADR-006 — Recalibración vinculada a revisión

**Decisión adoptada para PT-F3-F2.** Se añade `recalibration.h/.c` sin modificar `prototypes.h/.c`, `calibration.h/.c` ni `incremental.h/.c`.

1. Cada calibración nueva almacena: revisión, catálogo, conteos, copia de centroides, temperatura, esquema y cuantiles/radios propios.
2. La API de decisión verifica coincidencia de **revisión y estado matemático completo** antes de calcular una decisión. Si no coinciden: `VMAR_PROTO_ERR_STATE`, sin alterar el búfer de salida.
3. Los radios de clase exigen distancias de muestras reales de entrenamiento. Como el estado incremental no guarda las filas originales, la función requiere un `training_reference` que reconstruya los conteos y centroides del estado.
4. La partición de calibración es independiente en IDs de origen respecto al entrenamiento y sus umbrales utilizan **solo** aciertos de calibración. Si hay menos que `min_correct`, la recalibración falla explícitamente sin crear objeto.
5. No se cambia el significado de softmax: `normalized_score` es puntaje normalizado, no probabilidad de calibración empírica garantizada. Se mantiene la política PT-F2 (aceptación, cautela geométrica o rechazo) para permitir equivalencia.
6. Una vinculación por instantánea no es huella criptográfica. La verificación de procedencia completa requerirá ledger externo/versionado canónico, aún fuera de alcance.

**Riesgos residuales declarados:** la validación de `training_reference` por conteos y medias no prueba identidad de todas sus observaciones; distintas bases pueden producir idénticos centroides y recuentos pero radios distintos. El usuario debe garantizar un ledger auténtico. No declarar garantías superiores a esta comprobación. Para futuras versiones, añadir serialización canónica, identidad fuerte del conjunto de entrenamiento y políticas configurables de renovación.
