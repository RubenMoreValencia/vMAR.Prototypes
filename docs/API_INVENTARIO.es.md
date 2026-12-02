# Inventario público de API — vMAR.Prototypes 0.3.5

Fecha: 2026-12-01. **Fuentes de verdad:** cabeceras `include/vmar_prototypes/*.h`; este documento es inventario editorial y no cambia contratos.

## 1. PT-F1 — Matemática estable

| Función | Contrato/efecto |
| --- | --- |
| `vmar_proto_status_string` | Traduce códigos de estado a texto |
| `vmar_proto_fit_new` | Entrena modelo de centroides inmutable a partir de muestras etiquetadas |
| `vmar_proto_model_describe` | Expone esquema, catálogo, conteos y centroides de solo lectura |
| `vmar_proto_workspace_required` | Determina tamaño de memoria temporal para predicción |
| `vmar_proto_predict_batch` | Distancias euclidianas, score `-d`, softmax estable, clase y empate |
| `vmar_proto_model_destroy` | Libera modelo |

Estructuras: `vmar_proto_config`, `vmar_proto_dataset_view`, `vmar_proto_matrix_view`, `vmar_proto_output_view`, `vmar_proto_description`; objeto opaco `vmar_proto_model`.

## 2. PT-F2 — Calibración separada

| Función | Contrato/efecto |
| --- | --- |
| `vmar_proto_calibrate_new` | Cuantiles tipo 7 y radios con particiones de orígenes disjuntas |
| `vmar_proto_calibration_describe` | Vista inmutable de umbrales y radios |
| `vmar_proto_decide` | Aceptación, cautela o rechazo con razones trazables |
| `vmar_proto_calibration_destroy` | Libera calibración |

Estructuras: `vmar_proto_calibration_config`, `vmar_proto_partition_view`, `vmar_proto_calibration_description`, `vmar_proto_decision`; objeto opaco `vmar_proto_calibration`.

## 3. PT-F3-F1 — Actualización incremental

| Función | Contrato/efecto |
| --- | --- |
| `vmar_proto_incremental_from_model` | Crea estado incremental mediante copia descriptiva del modelo PT-F1 |
| `vmar_proto_incremental_update_new` | Copy-on-write transaccional, revisión nueva y recibo de evento |
| `vmar_proto_incremental_describe` | Conteos, centroides, revisión, procedencia registrada y estado de calibración |
| `vmar_proto_incremental_predict_batch` | Predicción equivalente al contrato PT-F1, contrastada con refit |
| `vmar_proto_incremental_destroy` | Libera estado y ledger en memoria |

Estructuras: `vmar_proto_incremental_init`, `vmar_proto_incremental_batch`, `vmar_proto_incremental_description`, `vmar_proto_incremental_receipt`; estado opaco `vmar_proto_incremental_state`.

## 4. PT-F3-F2 — Recalibración por revisión

| Función | Contrato/efecto |
| --- | --- |
| `vmar_proto_incremental_recalibrate_new` | Recalibra un estado incremental con referencias separadas de entrenamiento y calibración |
| `vmar_proto_revision_calibration_describe` | Umbrales, radios y revisión vinculada |
| `vmar_proto_incremental_decide_calibrated` | Exige igualdad de revisión e instantánea matemática antes de decidir |
| `vmar_proto_revision_calibration_destroy` | Libera recalibración |

Estructura: `vmar_proto_revision_calibration_description`; objeto opaco `vmar_proto_revision_calibration`.

## 5. Contratos transversales

- Todas las vistas y configuraciones inicializan `struct_size=sizeof(objeto)`; salida nueva nula en error según cada API.
- El esquema identifica la **semántica exacta** de un espacio vectorial, incluido preprocesamiento y orden de variables. Dos vectores de igual dimensión pero distinto `schema_id` no son intercambiables.
- Matrices row-major con `row_stride >= feature_dim`; catálogo explícito y desempate por primera clase.
- Para predicción PT-F1, el llamador dispone buffers de salida y workspace de al menos `3*B*K` doubles.
- Los objetos opacos se destruyen explícitamente y no exponen mutabilidad del estado publicado.
- Códigos de error `VMAR_PROTO_ERR_*` se obtienen de `prototypes.h`. Calibración insuficiente devuelve `ERR_STATE`, no una falsa política calibrada.
- La comprobación de procedencia depende de los IDs aportados por el consumidor; una instantánea coincidente de conteos/centroides no prueba identidad de todas las filas históricas.
- No se habilita construcción automática de nuevas clases ni transformación de imagen a vector en el núcleo.

## 6. Dependencias y uso recomendado

Solo biblioteca estándar C23 y `libm` en plataformas que lo requieran. El target CMake público es `vmar_prototypes::prototypes`.

| Consumidor | Adaptador externo responsable | Uso esperado |
| --- | --- | --- |
| Telemetría/sensores | Extraer magnitudes consistentes y `origin_id` | Clasificar lecturas y actualizar centroides |
| Texto/semántica | Transformar texto en representación vectorial versionada | Prototipos y rechazo por clases semánticas |
| Datos industriales | Normalizar indicadores con esquema fijo | Clasificar estados o regímenes |
| `vMAR.Image` | Transformaciones y vectores de imagen | Reutilizar API, sin dependencia inversa |
| `vMAR.ML` | Adaptador de observación/evaluación, si científicamente justificado | Lectura de puntuaciones/decisiones; sin meta-control interno |

Las integraciones visuales o de meta-control requieren sus propias especificaciones. Nada en la biblioteca promete aprendizaje profundo, calibración probabilística empírica universal o mejora predictiva.

## 7. Extensiones O.5 consolidadas

| API pública | Contrato |
|---|---|
| `vmar_proto_decide_geometric` | Puerta geométrica opcional, no altera aprendizaje. |
| `vmar_proto_snapshot_write/read/save/load` | VMARPT01, modelo estático y calibración compatible opcional. |
| `vmar_proto_snapshot_identity` / `vmar_proto_snapshot_calibration_config` | Identidad no criptográfica y configuración vinculada. |
| `vmar_proto_incremental_ledger` | Vista prestada inmutable de orígenes, reservas y eventos. |
| `vmar_proto_incremental_project` | Proyección estática independiente, sin reajuste ni historial. |
| `vmar_proto_checkpoint_write/read/save/load` | VMARPI01, estado incremental, ledger y calibración de revisión opcional. |

Contratos completos: `PT_PERSISTENCE_V1.es.md` y `PT_INCREMENTAL_CHECKPOINT_V1.es.md`. La recalibración requiere IDs de entrenamiento exactos y referencias de calibración reservadas disjuntas.
