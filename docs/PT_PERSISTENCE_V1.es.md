# PT-PERSISTENCE-V1 — Persistencia matemática estática (candidato 0.3.4)

**Principio arquitectónico DSNeuralRNAS/vMAR:** conservar el conocimiento aprendido, recuperarlo, interpretarlo y continuar su transformación. Cada motor conserva su responsabilidad matemática. Una configuración no equivale al estado aprendido; las evidencias de desarrollo no equivalen a confirmación independiente.

## Contratos

`include/vmar_prototypes/persistence.h` es una extensión aditiva. No cambia los contratos públicos PT-F1, PT-F2 ni los contratos incrementales PT-F3. CMake distribución 0.3.4; las macros históricas PT-F1 0.1.0 se conservan. `vmar_proto_snapshot_save/load` guardan y recuperan un modelo estático (calibración opcional). `snapshot_write/read` componen exactamente un marco en un `FILE*`; el consumidor administra la vida del stream. `snapshot_identity` identifica el contenido nativo, no es un certificado criptográfico. `snapshot_calibration_config` recupera la configuración usada y verifica correspondencia con el modelo concreto. La calibración estática recién calculada conserva internamente la identidad del modelo con el que se calibró y los cuantiles originales. El decisor histórico no se altera. El guardado rechaza una calibración de otro modelo aunque coincidan dimensión, esquema y catálogo.

Al recuperar se construyen objetos independientes a partir del estado almacenado, sin ajustar centroides ni recalibrar. `vmar_proto_model_describe` y `vmar_proto_calibration_describe` conservan su semántica de vistas prestadas; destruir con las funciones existentes. El llamador suministra punteros de salida nuevos; si falla la lectura ambos quedan NULL. Una calibración NULL no habilita decisión calibrada, pero el modelo admite predicción nativa. La API de snapshot no guarda modelos incrementales ni revisiones PT-F3, ni promueve perfiles.

## Formato binario estable v1

No se escriben punteros, padding ni structs C. Enteros sin signo de 64 bits little-endian; doubles IEEE binary64 mediante sus bits exactos; strings como longitud u64 y bytes sin NUL. El marco consta de:

- 8 bytes `VMARPT01`.
- dimensión, clases, muestras entrenadas, schema, temperatura; pares (id de clase, conteo), centroides por clase y coordenada en orden.
- indicador 0/1 de calibración; si existe: identidad del modelo, aciertos CAL, filas CAL, floors de puntuación y margen, cautela, tres cuantiles, mínimo de aciertos, radios en orden del catálogo.
- checksum FNV-1a de 64 bits del marco anterior (offset 14695981039346656037, prima 1099511628211; aritmética modular 2^64), almacenado en little-endian. La identidad nativa completa usa ese valor previo al checksum. La identidad del modelo usada por calibración se calcula sobre sus campos canónicos sin magic ni calibración.

El lector verifica magic, tamaños, finitud, unicidad de clases, conteos, dominios y vínculo de calibración. Cotas explícitas: 1 000 000 dimensiones, 4096 clases, 16 000 000 coordenadas totales. El archivo independiente no admite bytes sobrantes. El formato conserva bits en plataformas binary64 compatibles; no promete igualdad de operaciones de coma flotante entre todas las arquitecturas. Guardado POSIX: archivo temporal en el mismo directorio, fflush/fsync del archivo, publicación por hard link sin sobrescribir. El directorio no se sincroniza; no se garantiza durabilidad ante pérdida súbita de alimentación ni se soportan sistemas de archivos sin hard links. FNV detecta corrupción accidental, no adversarios. Para intercambio y procedencia usar SHA-256 externo de confianza; no importar archivos de orígenes no confiables sin controles adicionales.

## Validación

CTest `pt_o5_persistence_contracts`: ajuste, guardado, destrucción, carga, decisiones exactas, configuración recuperada, modelo sin calibrar, rechazo de calibración ajena, bytes alterados, truncamiento, datos sobrantes y sobrescritura. Las diez pruebas históricas permanecen activas. El cierre de persistencia incremental es otro hito; no simularlo reconstruyendo conteos como si fueran el ledger original.
