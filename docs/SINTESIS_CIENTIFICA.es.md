# Síntesis científica y técnica — PT-F1 a PT-F3-F2

**Autor del proyecto:** Dr. Rubén Alexander More Valencia. Fecha: 1 de diciembre de 2026. **Alcance:** consolidación de evidencia observada de contratos y equivalencia; no constituye evaluación de precisión general en un conjunto de imágenes real.

## 1. Pregunta y aportación

¿Es posible disponer de un mecanismo general de prototipos en C23 que calcule distancias/puntuaciones, calibre políticas de rechazo, actualice centroides incrementalmente y recalibre cada nueva revisión, sin acoplar la matemática al dominio visual ni romper sus referencias matemáticas previas?

La secuencia PT-F1 → PT-F2 → PT-F3-F1 → PT-F3-F2 constituye evidencia favorable **en los contratos y fixtures ensayados**. El interés de esta arquitectura reside en separar representación, puntuación, decisión, actualización e integridad del estado.

## 2. Fundamentos y distinciones

Para la clase \(k\) y consulta \(x\):

\[
\mu_k=\frac{1}{n_k}\sum_{i:y_i=k}x_i,\qquad
d_k(x)=\|x-\mu_k\|_2,\qquad s_k=-d_k.
\]

\[
q_k(x)=\frac{\exp((s_k-\max_j s_j)/\tau)}
               {\sum_l\exp((s_l-\max_j s_j)/\tau)}.
\]

`q_k` es **puntaje normalizado**, no probabilidad de acierto validada por sí misma. PT-F2 obtiene pisos empíricos de `max(q)` y margen top-2 de los aciertos de una **partición independiente de calibración**; calcula radios como cuantiles de distancias de entrenamiento, y decide aceptar, aceptar cautelosamente o rechazar.

La actualización de PT-F3-F1 conserva la media por clase:

\[
n'_k=n_k+m_k,\qquad
\mu'_k=\frac{n_k\mu_k+\sum_{i\in B:y_i=k}x_i}{n_k+m_k}.
\]

La condición nueva de PT-F3-F2 es que una política de decisión corresponde a una **revisión y a una instantánea matemática específica**; si cambia la revisión o el estado matemático, se rechaza la decisión con esa calibración. Los radios de la nueva revisión necesitan datos históricos de entrenamiento, que se aportan como referencia verificable por conteos/centroides.

## 3. Evidencias macOS aportadas por el investigador

| Hito | AppleClang/CTest | Contratos C23 | Oráculo R independiente | Paridad R–C23 | SHA-256 |
| --- | --- | --- | --- | --- | --- |
| PT-F1 | 2/2 | 31 | R32/R128 | 2 filas, `1e-12` | 8/8 |
| PT-F2 | 4/4 | 31+35 | R32/R128 | 5 filas, `1e-12` | 14/14 |
| PT-F3-F1 | 6/6 | 31+35+67 | R32/R128 | 18 filas, `1e-12` | 18/18 |
| PT-F3-F2 | 8/8 | 31+35+67+28 | R32/R128 | 10 filas, `1e-12` | 22/22 |

**Interpretación:** los dos oráculos R utilizaron los métodos de centroides de Img3232 e Img128128 como referencias independientes, y el comparador verificó las tablas numéricas/discretas emitidas por C23. En PT-F3-F1, R reconstruyó centroides con todas las muestras concatenadas: no utilizó los resultados incrementales de C como oráculo.

## 4. Integridad y conservación matemática

Los hashes SHA-256 confirmados por Rubén sobre las referencias previas son:

| Archivo | SHA-256 |
| --- | --- |
| `src/prototypes.c` | `30cfe3e25b5bd422c5b4b9276604cd9c028c91d86e2690fb43e5c4008093bfd` |
| `include/vmar_prototypes/prototypes.h` | `aac01a21efe2be35837912c4fb78c57fc6a7dc1684c009a4ce235e7f01041d66` |
| `src/calibration.c` | `d612525181681b4cdc1ce4f4fa3a8b370f21055307496997fc88cd68fbd691de` |
| `include/vmar_prototypes/calibration.h` | `f9c1abef4ca104b3bb34a15f321ffbd1ff457e15b079bd8f1c2594cca8ef6ff9` |
| `src/incremental.c` | `18cfb4753b163fa042acd9ab054d33ca8edb9fd222a9d83b064888f7c9b246d5` |
| `include/vmar_prototypes/incremental.h` | `da6848d3c8671b030f4874587dc10d8065d3080b7ee26fa6a248a54be407c180` |

El proyecto PT-C1 conserva estas fuentes y añade únicamente materiales de empaquetado, documentación y ejemplos. Los manifiestos generados **en el Mac** por hito son artefactos del investigador; los reportes fuente incluidos en el paquete documentan los comandos, pero no deben presentarse como copia de esos manifiestos completos si no han sido recibidos.

## 5. Limitaciones científicas y operativas

1. La paridad numérica `1e-12` acredita fixtures definidos, no equivalencia bit a bit ni invariancia universal frente a puntos extremos.
2. Calibración por cuantiles de score/margen no es, sin evaluación adicional, una calibración probabilística empírica de acierto.
3. La reconstrucción histórica para radios requiere un conjunto de entrenamiento con procedencia auténtica; misma media/conteo no prueba misma dispersión.
4. La verificación de revisión y centroides no equivale a firma o identidad criptográfica portable; no existe serialización/ledger persistente canónico.
5. No se han probado aún métricas de exactitud, generalización, latencia o memoria a escala de datasets visuales reales en esta biblioteca consolidada.
6. La inferencia de prototipos no implementa ni reemplaza el meta-control de `vMAR.ML`; cualquier uso conjunto requiere adaptador externo y evaluación propia.

## 6. Próximos experimentos (no implementados en PT-C1)

- Evaluación externa en datos no utilizados en ajuste/calibración, incluyendo tasas de rechazo y cobertura.
- Pruebas numéricas de frontera, alta dimensión, lotes grandes, diferencias de orden de acumulación y perturbaciones.
- Identidad persistente de modelo/ledger, restauración y verificación criptográfica de procedencia.
- FFI y adaptadores de consumidor para `vMAR.Image` / `vMAR.ML` sin insertar dependencias en el núcleo.

**Conclusión:** la capacidad general de prototipos se encuentra matemáticamente contrastada y modularizada en C23 hasta PT-F3-F2, con evidencias reproducibles. PT-C1 propone el siguiente paso de empaquetado/consumo; su propia instalación y pruebas de integración requieren validación independiente antes del cierre PT-C1.
