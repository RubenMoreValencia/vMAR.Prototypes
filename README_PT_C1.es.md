# vMAR.Prototypes — PT-C1 Consolidación C23

**Autoría:** Dr. Rubén Alexander More Valencia · **Licencia:** MIT  
**Estado:** paquete candidato para validación de instalación y consumo externo.  
**Versión CMake de distribución:** `0.3.2` (los macros PT-F1 `0.1.0` permanecen congelados y no son la versión del paquete).

Biblioteca C23 general de prototipos matemáticos, **no específica de imágenes**. Incluye las capas verificadas PT-F1 (centroides/puntuaciones), PT-F2 (calibración/decisión), PT-F3-F1 (incremental) y PT-F3-F2 (recalibración por revisión). Estas fuentes están conservadas sin modificación; PT-C1 añade documentación, ejemplos, exportación CMake y consumibilidad desde otros proyectos.

## Compilar y probar

```sh
cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Debug \
  -DVMAR_PROTO_BUILD_TESTS=ON -DVMAR_PROTO_BUILD_EXAMPLES=ON
cmake --build build-cmake --parallel
ctest --test-dir build-cmake --output-on-failure
```

Esperado: **10/10 CTest**: 8 pruebas heredadas y 2 ejemplos de integración. Los cuatro ejecutables de contratos siguen esperando 31, 35, 67 y 28 aserciones respectivamente.

## Instalación CMake privada y consumo externo

```sh
cmake --install build-cmake --prefix "$(pwd)/stage"
cmake -S examples/consumer -B build-consumer \
  -DCMAKE_PREFIX_PATH="$(pwd)/stage"
cmake --build build-consumer --parallel
./build-consumer/vmar_external_consumer
```

Debería imprimir `PT-C1 generic features PASS`. El proyecto consumidor usa **solo**:

```cmake
find_package(vmar_prototypes 0.3.2 CONFIG REQUIRED)
target_link_libraries(mi_consumidor PRIVATE vmar_prototypes::prototypes)
```

No necesita incluir rutas de origen ni conocer carpetas internas de la biblioteca.

## Documentación

- [API_INVENTARIO.es.md](docs/API_INVENTARIO.es.md): todas las funciones públicas y contratos transversales.
- [SINTESIS_CIENTIFICA.es.md](docs/SINTESIS_CIENTIFICA.es.md): resultados macOS reportados y límites científicos.
- [PUBLICACION_VERSIONADO.es.md](docs/PUBLICACION_VERSIONADO.es.md): estrategia de repositorio, versiones, distribución y CI.
- [PT-C1/GATE.md](evidence/PT_C1/GATE.md): secuencia de pruebas y aceptación de consolidación.
- `docs/ADR/`: decisiones fundacionales y de evolución incremental/calibración.

## Ejemplos C23 genéricos

- `examples/generic_features.c`: clasificación de características numéricas de una medición abstracta.
- `examples/telemetry_incremental.c`: observaciones de telemetría, actualización, referencia de entrenamiento, recalibración y decisión.
- `examples/consumer/`: prueba real de importación por paquete CMake instalado.

## Límites vigentes

`normalized_score` es un puntaje softmax, no una probabilidad empírica universal. La actualización y recalibración dependen de procedencia auténtica declarada por el consumidor; la igualdad de centroides/conteos no prueba identidad de todas las observaciones. PT-C1 no añade cifrado, serialización, aprendizaje de imágenes, meta-control ni métricas de superioridad predictiva. La biblioteca sigue siendo una infraestructura general susceptible de especializarse mediante adaptadores externos.
