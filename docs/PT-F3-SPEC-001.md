# vMAR.Prototypes — PT-F3
## Especificación de contratos, actualización incremental y criterios de equivalencia

**Documento:** PT-F3-SPEC-001 · **Versión:** 0.1.0 (propuesta para aprobación)  
**Autoría del proyecto:** Dr. Rubén Alexander More Valencia · **Fecha:** 1 de diciembre de 2026  
**Estado:** especificación propuesta; **PT-F3 no implementado ni validado**.

### 0. Decisión rectora y límites

PT-F3 agregará aprendizaje incremental al componente general `vMAR.Prototypes` sin alterar el núcleo matemático ya validado. Las implementaciones y evidencias PT-F1 y PT-F2 son bases congeladas. **No se modifica** el comportamiento de `vmar_proto_fit_new`, `vmar_proto_predict_batch`, `vmar_proto_calibrate_new` ni `vmar_proto_decide`. Si se necesitan nuevos contratos, se implementarán en archivos y símbolos nuevos.

El alcance de PT-F3 es la actualización de prototipos de centroides a partir de observaciones nuevas ya representadas numéricamente. **No** comprende creación automática de clases, cambio de dimensión, aprendizaje de representaciones visuales, calibración automática sin datos de calibración independientes ni afirmaciones de superioridad predictiva.

**Base cerrada y aportada por el investigador:** PT-F1: 31 aserciones C23; PT-F2: 35 aserciones; AppleClang 17, 4/4 CTest; oráculos R32/R128 con 5 casos cada uno y paridad R–C23 a `abs_tol=rel_tol=1e-12`; comprobación SHA-256 de 14/14 archivos. Los archivos matemáticos PT-F1 preservan sus hashes originales:

| Elemento PT-F1 | SHA-256 observado |
| --- | --- |
| `src/prototypes.c` | `30cfe3e25b5bd422c5b4b9276604cd9c028c91d86e2690fb43e5c4008093bfd` |
| `include/vmar_prototypes/prototypes.h` | `aac01a21efe2be35837912c4fb78c57fc6a7dc1684c009a4ce235e7f01041d66` |

---

## 1. Pregunta y resultado esperados

**Pregunta:** ¿puede un modelo de centroides `vMAR.Prototypes` incorporar muestras nuevas mediante una transacción incremental controlada, conservando la semántica del entrenamiento completo y detectando cuándo su política de calibración ha dejado de ser vigente?

**Resultado funcional:** una nueva versión inmutable del modelo y un recibo auditable de actualización, o un error sin cambios visibles. **Resultado experimental:** comparación contra un modelo ajustado desde cero con el conjunto concatenado, usando C23 y oráculos R independientes. Las pruebas no autorizan atribuir exactitud predictiva general sin experimentos separados.

### 1.1 Trazabilidad de capas

| Capa | Estado | Responsabilidad | Restricción PT-F3 |
| --- | --- | --- | --- |
| PT-F1 | Cerrada | Clases, conteos, centroides, distancias, score negativo, softmax, predicción | No cambiar código/ABI ni reglas de desempate |
| PT-F2 | Cerrada | Calibración por cuantiles, radios, aceptación/cautela/rechazo | No reinterpretar `normalized_score` como probabilidad calibrada |
| PT-F3 | A especificar | Actualización incremental, versión de estado, control de orígenes y vencimiento de calibración | Extensión aditiva, sin modificar objetos anteriores |
| `vMAR.Image` | Futuro consumidor | Convierte imágenes a vectores estables y aplica especificación visual | No acoplar el núcleo a tamaños 32×32 ni 128×128 |

---

## 2. Matemática vinculante

Sea un catálogo de clases ordenado y fijo \(\mathcal C=(c_1,\ldots,c_K)\), dimensión \(D\), muestra histórica \(T\) y lote adicional \(B\). Para cada clase \(k\), se conoce \(n_k>0\) y centroide \(\mu_k\). El lote contiene \(m_k\geq0\) observaciones de esa clase y su suma \(s_{B,k}=\sum_{i\in B:y_i=c_k}x_i\).

La actualización es:

\[
n'_k=n_k+m_k,\qquad
\mu'_k=\frac{n_k\mu_k+s_{B,k}}{n_k+m_k}.
\]

Una forma algebraicamente equivalente, potencialmente útil para control numérico, es:

\[
\mu'_k=\mu_k+\frac{m_k}{n_k+m_k}(\bar x_{B,k}-\mu_k), \qquad m_k>0.
\]

Si \(m_k=0\): \(n'_k=n_k\) y \(\mu'_k=\mu_k\). Las nuevas distancias se calculan mediante la función **PT-F1 existente**, sin duplicar su algoritmo, y los nuevos scores siguen \(s_k(x)=-\|x-\mu'_k\|_2\), \(q_k(x)=\operatorname{softmax}(s(x)/\tau)_k\). El parámetro \(\tau\) permanece inalterado.

**Precisión:** igualdad algebraica exacta no implica igualdad bit a bit en IEEE-754: `fit(T ∪ B)` y `update(fit(T), B)` pueden acumular redondeos en orden distinto. La especificación exige separar equivalencia **estructural/exacta** y equivalencia **numérica tolerada**. No se permite relajar diferencias en etiquetas, códigos de error, esquema o estados de calibración.

### 2.1 Política numérica preliminar

- Todos los valores son `double` finitos. Rechazar `NaN`, `+Inf` y `-Inf`, así como desbordamientos de sumas, productos o conteos.
- Se evaluarán **dos** vías internas durante implementación: acumulación reproducible de sumas/conteos y fórmula de media ponderada. La selección definitiva dependerá de estabilidad y equivalencia observadas, no de preferencia previa.
- Para centroides y distancias de fixtures bien condicionados: `abs_tol=1e-12`, `rel_tol=1e-12` como puerta de regresión inicial. En magnitudes extremas o lotes de gran escala, el ensayo se documentará por separado y podrá justificar un presupuesto de error específico antes de aprobarlo.
- Scores y normalización se vuelven a obtener usando **PT-F1**; no se compara `q` a partir de fórmulas alternativas implementadas dentro de PT-F3.
- Si dos clases están extremadamente próximas y un redondeo cambia la clase ganadora, el ensayo **no** se declara equivalente por tolerancia: se clasifica como discrepancia decisional y se investiga. Empates exactos conservan el orden del catálogo PT-F1.

---

## 3. Contratos de datos

### CT-01 — Modelo base

- Requiere un `vmar_proto_model*` entrenado válido y una descripción obtenible por API PT-F1.
- `feature_dim`, `class_count`, `class_ids` ordenados, `schema_id` y `temperature` quedan congelados durante PT-F3.
- El modelo base es inmutable. La actualización devuelve un **modelo nuevo**; el anterior continúa válido y disponible para comparación, rollback lógico y llamadas concurrentes de solo lectura.
- Un nuevo modelo representa una **revisión de estado**, no una modificación del contrato matemático ni un cambio del número de versión de la biblioteca PT-F1.

### CT-02 — Lote incremental

- Vista de matriz `double` row-major con `sample_count > 0`, `row_stride >= feature_dim`, etiquetas `uint32_t` y `schema_id` explícito.
- Cada etiqueta debe pertenecer al catálogo base. Clases nuevas y eliminación de clases están **fuera** del alcance PT-F3; se rechazan explícitamente.
- Cada fila requiere `origin_id: uint64_t`, estable en todo el ciclo de datos, y `event_id` único para impedir repetir una operación lógica. El protocolo deberá diferenciar una misma fuente con varias observaciones autorizadas de un evento duplicado.
- Los lotes no podrán contener procedencia reservada a calibración ni prueba final; el administrador de particiones deberá comprobarlo mediante un registro de orígenes. La API no puede inferir ausencia de fugas si el llamador no aporta ese registro.
- Ninguna actualización puede incorporar datos del conjunto de prueba final ni convertirlos en entrenamiento por conveniencia.

### CT-03 — Identidad de procedencia y control de duplicados

La aceptación del lote exige un **ledger** (registro de procedencia) con identidad y versión. Un simple listado de orígenes del lote es insuficiente para demostrar que no se reutilizó un origen histórico. La interfaz elegida deberá permitir una de estas opciones:

1. Registro histórico persistente de `(origin_id, event_id, partition)` con verificación de pertenencia; o
2. comprobante externo firmado/hasheado de exclusión de duplicados y particiones, ligado a la versión del modelo.

La primera opción es preferida para el prototipo de referencia. No se garantiza prevención de duplicados históricos si el usuario omite o invalida el registro; debe devolverse error de contrato. Las comparaciones usarán `origin_id` para separaciones de entrenamiento/calibración/prueba y `event_id` para idempotencia operacional.

### CT-04 — Actualización atómica

Antes de publicar el modelo nuevo: validar entradas, operaciones de capacidad, registro de orígenes, suma de conteos, finitud y posibilidad de almacenamiento; luego calcular en memoria privada. Si cualquier etapa falla, `*out_model=NULL`, no cambia el modelo base, no cambia el ledger y no se publica versión nueva. El recibo de rechazo registra el código, sin exponer un modelo parcialmente actualizado.

### CT-05 — Calibración asociada a revisión

- Una calibración PT-F2 es válida **solo** para el modelo/revisión en que se calculó. Se propone añadir metadatos PT-F3 `(model_revision, model_fingerprint, calibration_revision)` en un envoltorio nuevo, no modificar `vmar_proto_calibration` de PT-F2.
- Tras actualizar centroides, el estado de la política es `STALE` o `UNCALIBRATED` según corresponda; **nunca** `VALID` por herencia implícita.
- Antes de utilizar el modelo actualizado con decisión calibrada: ejecutar una recalibración independiente sobre la partición de calibración autorizada, validar `min_correct` y asociar el nuevo recibo a la huella de la revisión.
- Si no existe calibración elegible o falla: las predicciones matemáticas PT-F1 siguen disponibles; la **decisión operacional calibrada** queda bloqueada con un estado explícito. No convertir una predicción en `ACCEPT` de manera silenciosa.
- La API PT-F2 actual no dispone de vinculación por huella de modelo; por tanto, PT-F3 **debe** incorporar un control nuevo antes de afirmar que previene mezclar una calibración y un modelo de revisiones distintas.

### CT-06 — No intervención sobre PT-F1/PT-F2

Se preservan firmas, tablas de valores, reglas de validación, errores existentes, `class_ids`/desempates y tests de PT-F1/PT-F2. PT-F3 no deberá alterar cabeceras `prototypes.h` ni `calibration.h`, ni `src/prototypes.c` ni `src/calibration.c`; los nuevos símbolos se definirán en módulo `incremental.h/.c` y, de necesitarlo, un módulo privado de estado/versión que use los servicios existentes.

---

## 4. Propuesta de API C23 (orientativa; no implementada)

La siguiente interfaz expresa la intención contractual. Sus campos definitivos y la representación del ledger se fijarán al aprobar la revisión técnica, antes de crear código:

```c
/* API PROPUESTA PT-F3 — NO COMPILAR COMO SI YA EXISTIERA */
typedef struct vmar_proto_incremental_state vmar_proto_incremental_state;
typedef struct vmar_proto_origin_ledger vmar_proto_origin_ledger;

typedef enum vmar_proto_calibration_state {
    VMAR_PROTO_CALIBRATION_UNCALIBRATED = 0,
    VMAR_PROTO_CALIBRATION_VALID = 1,
    VMAR_PROTO_CALIBRATION_STALE = 2
} vmar_proto_calibration_state;

typedef struct vmar_proto_update_receipt {
    size_t struct_size;
    uint64_t old_revision;
    uint64_t new_revision;
    size_t added_samples;
    size_t class_count;
    const size_t *added_by_class; /* vida útil especificada por la API */
    vmar_proto_calibration_state calibration_state;
    /* Identificadores/huellas canónicos documentados por separado. */
} vmar_proto_update_receipt;

/* Semántica deseada: nueva revisión inmutable + ledger actualizado de modo
 * transaccional; salida nula ante error. No se reutilizarán nombres PT-F1/F2. */
/* vmar_proto_incremental_update_new(...); */
/* vmar_proto_incremental_recalibrate_new(...); */
/* vmar_proto_incremental_decide(...); */
```

**Decisión de ingeniería pendiente:** PT-F1 mantiene un tipo de modelo opaco y no expone un constructor desde conteos/centroides. Para evitar tocar su implementación, PT-F3 puede (A) representar un estado incremental propio que implemente sus mismas operaciones matemáticas, o (B) reconstruir una representación compatible sin guardar filas completas, mediante un constructor privado nuevo de una biblioteca derivada. **No se adoptará una solución que dependa de reconstruir artificialmente observaciones** o que produzca predicciones discrepantes. La selección debe resolverse en la revisión de arquitectura `PT-F3-ADR-001` y contrastarse con PT-F1.

La primera biblioteca PT-F3 debe diseñar explícitamente la relación entre un estado incremental opaco y las API existentes. La especificación **no presupone** que pueda devolverse un `vmar_proto_model*` reutilizable sin una extensión compatible de construcción de estados.

---

## 5. Máquina de estados y transacciones

| Estado | Significado | Operación habilitada |
| --- | --- | --- |
| `BASE_VALID` | Modelo PT-F1 y ledger compatibles | Actualizar o predecir |
| `UPDATE_VALIDATING` | Entrada en comprobación privada | Sin publicación |
| `UPDATED_STALE` | Modelo nuevo calculado; política de decisión no vigente | Predicción sin decisión calibrada |
| `RECALIBRATING` | Calibración independiente en proceso | Sin decisión operacional nueva |
| `UPDATED_CALIBRATED` | Modelo y calibración asociados por revisión/huella | Predicción y decisión permitidas |
| `UPDATE_REJECTED` | Operación fallida, modelo anterior conservado | Reintento corregido |

**Reglas de transición:** `BASE_VALID → UPDATED_STALE → UPDATED_CALIBRATED`; cualquier error en construcción permanece sobre la versión anterior. Un lote vacío es `ERR_ARGUMENT` y no crea una revisión vacía. Aplicar dos veces un mismo `event_id` debe impedir un segundo incremento de conteos. Un sistema consumidor no puede eludir `UPDATED_STALE` invocando decisiones anteriores sobre el nuevo estado.

---

## 6. Plan experimental de equivalencia

Definir tres fuentes numéricas independientes:

1. **C23 incremental**: `state(T)` seguido de `update(B1)`, `update(B2)`, …
2. **C23 reconstrucción completa**: `fit(T ∪ B1 ∪ B2 …)` mediante PT-F1 sin modificar.
3. **Oráculo R**: centroides `colMeans` por clase sobre la concatenación; distancias, scores y softmax con funciones originales `Img3232` y `Img128128`. La actualización aritmética en R puede calcularse adicionalmente como contraste, pero el **oráculo principal** es la reconstrucción desde datos concatenados, no una traducción literal de C.

Todas las rutas usarán la misma partición y catálogo. El modelo completo es la referencia de **equivalencia matemática**, no una metodología que deba emplearse operacionalmente en cada actualización.

### 6.1 Criterios obligatorios

| ID | Comparación | Criterio de aceptación |
| --- | --- | --- |
| EQ-01 | Catálogo de clases, D, esquema, temperatura | Igualdad exacta |
| EQ-02 | Conteos acumulados por clase y total | Igualdad exacta; sin overflow |
| EQ-03 | Centroides incrementales vs refit | `abs_tol=rel_tol=1e-12` en fixtures base |
| EQ-04 | Distancias/scores/softmax para mismas consultas | `abs_tol=rel_tol=1e-12` en fixtures base |
| EQ-05 | Clase ganadora y bandera de empate | Igualdad exacta; cualquier divergencia exige investigación |
| EQ-06 | `update(B1∪B2)` vs `update(B1);update(B2)` | Conteos iguales; centroides dentro de tolerancia; huellas de versión pueden diferir por historial |
| EQ-07 | Actualización de clase ausente del lote | Clase sin cambios; igualdad bit a bit cuando no hubo operación sobre ella |
| EQ-08 | Entrada no válida o excepción numérica | Error y ninguna mutación, revisión ni ledger parcial |
| EQ-09 | Evento repetido y origen con partición incompatible | Rechazo antes de comprometer cambios |
| EQ-10 | Modelo actualizado con calibración anterior | Estado `STALE`; decisión calibrada bloqueada |
| EQ-11 | Recalibración del estado nuevo vs recalibración tras refit | Umbrales y radios `1e-12`, decisiones/razones exactas |
| EQ-12 | Regresión binaria y semántica PT-F1/PT-F2 | Tests previos y SHA-256 de fuentes base sin cambios |

**Importante:** el umbral `1e-12` es una condición del fixture bien condicionado, no una garantía universal independiente del rango, condición numérica y tamaño del conjunto. Si se emplean sumas muy grandes, debe documentarse análisis del error en un ensayo separado. En ningún caso se admite un fallo oculto en una decisión discreta.

### 6.2 Matriz mínima de pruebas

| Caso | Datos/condición | Esperado |
| --- | --- | --- |
| F3-01 | Dos clases, 2D, lote de ambas clases | Centroides y conteos equivalentes |
| F3-02 | Tres lotes, distinto orden de llegada | Equivalencia tolerada; conteos exactos |
| F3-03 | Lote solo de clase 11 | Clase 22 inalterada |
| F3-04 | Clase no catalogada | Error sin mutación |
| F3-05 | Esquema/dimensión incorrectos | Error explícito |
| F3-06 | `NaN`, infinito, overflow | Error atómico y sin resultado parcial |
| F3-07 | ID de evento repetido | Idempotencia controlada/rechazo explícito |
| F3-08 | Origen entrenado usado en calibración | Rechazo por fuga |
| F3-09 | Calibración PT-F2 anterior aplicada a revisión nueva | Bloqueo por `STALE` |
| F3-10 | Recalibración válida con datos independientes | Retorno a `VALID`; comparación con refit |
| F3-11 | Recalibración sin aciertos suficientes | Estado no operacional, sin umbral inventado |
| F3-12 | Consulta en frontera/empate | Predicción idéntica o diferencia decisional investigada |
| F3-13 | `n_k` próximo a `SIZE_MAX` | Error de capacidad sin overflow |
| F3-14 | Solo una clase, si PT-F1 lo admite | Incremento numérico definido; sin margen top-2 PT-F2 |
| F3-15 | Muchas dimensiones, lotes con strides no triviales | Sin acceso fuera de límites; equivalencia |
| F3-16 | Reapertura del estado desde serialización | Huella, conteos, centroides y ledger idénticos |

La implementación deberá añadir pruebas bajo AddressSanitizer/UndefinedBehaviorSanitizer cuando AppleClang las soporte, además de los tests regulares.

---

## 7. Contrato del oráculo R y archivos de evidencia

**RStudio local:** las funciones originales de los repositorios R32/R128 permanecen en las rutas establecidas por Rubén:

```text
<VMAR_R32_PROJECT_DIR: carpeta del proyecto Img3232.DSNeuralRNAS>
<VMAR_R128_PROJECT_DIR: carpeta del proyecto Img128128.DSNeuralRNAS>
```

El script futuro `reference/run_in_RStudio_PT_F3.R` debe cargar únicamente las funciones pertinentes de los proyectos originales, producir al menos `pt_f3_r32.csv` y `pt_f3_r128.csv`, e imprimir PASS con número de filas. Nunca derivar el oráculo R de un CSV C ni importar el estado incremental de C para luego declararlo independiente.

### 7.1 Esquema mínimo de CSV propuesto

`experiment_id,step,case_id,class_id,count,mu_1,...,mu_D,query_id,distance,score,normalized_score,predicted_class_id,tie,model_revision,calibration_state`

Separar este archivo de otro CSV de decisiones:

`experiment_id,step,query_id,predicted_class_id,best_score,margin,winning_distance,winning_radius,score_floor,margin_floor,decision,reason,model_revision,calibration_revision`

Los identificadores discretos, revisiones y estados se comparan exactamente; números con tolerancia `1e-12` inicialmente. La representación de huellas y campos `mu_1,...,mu_D` requerirá cabecera conocida por el comparador; no se tolerará comparación posicional ambigua ni cambios silenciosos de esquema.

### 7.2 Auditoría incremental

Archivo adicional `update_receipts.csv` con `event_id`, revisión antigua/nueva, conteos por clase, número de filas aceptadas, identidad de lote, hash del ledger y transición de calibración. No incluir datos personales ni imágenes originales en la evidencia. Definir hash **canónico** (serialización, endianess, orden de clases, formato de números) antes de comparar huellas entre macOS/Linux. Un hash diferente en arquitecturas distintas no prueba por sí solo un error numérico si la canonicalización todavía no está fijada.

---

## 8. Reglas de aceptación PT-F3 (puertas)

| Puerta | Evidencia obligatoria | Decisión |
| --- | --- | --- |
| F3-A — Especificación | Aprobación de CT-01…CT-06, EQ-01…EQ-12 y ADR sobre estado opaco | Autoriza implementación, no cierre |
| F3-B — C23 | Compilación AppleClang, nuevos tests, PT-F1 y PT-F2 PASS | Autoriza oráculo R |
| F3-C — Oráculo R | R32 y R128 independientes, archivos y conteos verificados | Autoriza paridad |
| F3-D — Paridad | Comparaciones `R32↔C23`, `R128↔C23`, `incremental↔refit`, decisiones exactas | Autoriza manifiesto |
| F3-E — Integridad | SHA-256 de código, fixtures, CSV y scripts; fuentes PT-F1/F2 congeladas | Autoriza cierre técnico |

La secuencia operativa seguirá siendo **CLion C23 → RStudio R32/R128 → comparación independiente → SHA-256 → acta de cierre**. No cerrar una puerta basándose en resultados esperados o simulados.

### 8.1 Criterios para desautorizar o pausar

- Cambios no explicados en los SHA-256 de los archivos matemáticos PT-F1 y de calibración PT-F2.
- Diferencia de clase, empate, estado de calibración o decisión entre incremental y refit.
- Fuga de un `origin_id` entre entrenamiento, calibración y prueba final.
- Actualización parcial por error, desbordamiento o aceptación de evento repetido.
- Permitir decisiones «calibradas» cuando el estado reporta `STALE`.
- Comparar R contra un fixture copiado de C y llamarlo oráculo independiente.

---

## 9. Decisiones de arquitectura pendientes de aprobación

| ADR | Decisión requerida | Propuesta inicial |
| --- | --- | --- |
| PT-F3-ADR-001 | Construcción de estado incremental compatible con modelo opaco PT-F1 | Evaluar state propio vs constructor derivado; prohibir reconstrucción ficticia de muestras |
| PT-F3-ADR-002 | Ledger e idempotencia | Ledger explícito `(origin_id,event_id,partition)` y commit transaccional |
| PT-F3-ADR-003 | Control de calibración desfasada | Huella/revisión enlazada; decisión bloqueada hasta recalibrar |
| PT-F3-ADR-004 | Política numérica | Validar media ponderada, sumas y error en fixtures adversos |
| PT-F3-ADR-005 | Serialización e interoperabilidad | Canonicalización antes de prometer igualdad de hashes |

**Propuesta de aprobación:** aceptar PT-F3-F0 como especificación, resolver ADR-001/002/003 y avanzar luego a **PT-F3-F1: primera biblioteca C23 incremental compilable**. No se autoriza en este documento implementación de `vMAR.Image` ni modificación de PT-F1/PT-F2.

## 10. Utilidad transversal

`vMAR.Prototypes` se mantiene independiente del origen de atributos: las mismas garantías se aplican a vectores de características de imágenes, indicadores de sistemas dinámicos, representaciones textuales, señales y otras fuentes compatibles con un esquema explícito. Para `vMAR.Image`, la especialización futura definirá transformaciones, normalización, `schema_id`, procedencia visual y control de cambios en el extractor; ninguna de estas funciones debe incorporarse de forma rígida al contrato genérico de centroides.

## 11. Declaración final

El cierre PT-F2 acredita centroides, calibración y decisión en los contratos ensayados. PT-F3 debe demostrar **actualización incremental matemáticamente equivalente**, procedencia verificable y vigencia explícita de las políticas de decisión. El cumplimiento de la especificación aún es **objetivo de desarrollo**, no resultado observado.
