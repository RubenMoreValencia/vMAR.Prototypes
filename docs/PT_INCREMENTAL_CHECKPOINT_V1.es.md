# PT-O5-E — Persistencia incremental nativa (0.3.5)

Principio DSNeuralRNAS: conservar el conocimiento aprendido, recuperarlo, interpretarlo y continuar su transformación. El formato estático VMARPT01 permanece compatible. El nuevo `checkpoint.h` agrega `vmar_proto_incremental_ledger`, `vmar_proto_incremental_project` y `vmar_proto_checkpoint_{write,read,save,load}`.

## Contrato
- Un estado inicial proviene de un modelo estático y de identificadores reales de orígenes entrenados y reservados. No se inventa un historial a partir de los centroides.
- Actualización copy-on-write por eventos: catálogo, dimensión, temperatura y esquema fijos. Se conserva el orden de los orígenes, eventos y tamaños de lote; la revisión aumenta exactamente una unidad por evento. No se admiten eventos repetidos, orígenes ya entrenados o reservados, clases no aprendidas, ni vectores no finitos.
- La recalibración requiere la referencia completa de entrenamiento (IDs exactos, conteos y centroides coincidentes) y una referencia de calibración disjunta cuyos IDs estén reservados. El significado de cada reservado (calibración o evaluación) debe fijarse en el protocolo del consumidor. No se verifica autenticidad de etiquetas por el motor.
- La calibración vinculada exige igualdad de revisión, catálogo, conteos, centroides, esquema, temperatura e identidad del ledger. El enum histórico del estado describe que una actualización invalidó la calibración anterior; la operatividad se determina por el handle de calibración de la revisión coincidente, no por el enum aislado.
- La proyección estática crea objetos independientes, sin reajuste. Puede carecer de calibración. No constituye un checkpoint de historia incremental.

## Formato VMARPI01
Marco little-endian con magic 8 bytes, revisión, cantidades de orígenes entrenados/reservados/eventos, IDs uint64 en orden, pares evento/tamaño, identidad del estado matemático proyectado, checksum FNV-1a. A continuación un registro VMARPT01 completo, con o sin calibración. Validación de tamaño, duplicados, suma de tamaños, colisiones de orígenes, versión, coherencia de estado, EOF, checksums e identidad del registro anidado. Límite de un millón de entradas por cada vector del ledger; límites de dimensión/clases heredados de PT01. El hash FNV no es autenticación. Guardado atómico sin sobrescritura en filesystem POSIX con hard links; la durabilidad del directorio ante pérdida de energía no está garantizada. Cada revisión debe guardarse con nombre nuevo. `load` nunca entrena.

## Propiedad de los objetos
El llamador destruye los estados, modelos y calibraciones mediante sus funciones de destrucción correspondientes. Las vistas de `ledger` son prestadas e inmutables. `read` consume un registro y deja el flujo abierto; `load` exige EOF. El llamador conserva sus referencias de entrenamiento, calibración y etiquetas: los checkpoints no almacenan los vectores de entrenamiento ni las fotografías. Recalibrar radios cuantílicos exactos requiere esas referencias. No se incluyen clases nuevas, aprendizaje de esquemas, firmas criptográficas ni registro concurrente en O5-E.
