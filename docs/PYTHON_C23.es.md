# Integración Python con la biblioteca C23

`vMAR.Prototypes` es una biblioteca C23 general. Python se conecta mediante
`ctypes`, incluido en la biblioteca estándar; **no** reimplementa la matemática.

## 1. CLion / Terminal: compilar biblioteca compartida

En la raíz de `vMAR.Prototypes` (macOS AppleClang):

```sh
cmake -S . -B build-python -DCMAKE_BUILD_TYPE=Debug \
  -DVMAR_PROTO_BUILD_TESTS=ON -DVMAR_PROTO_BUILD_SHARED=ON
cmake --build build-python --parallel
ctest --test-dir build-python --output-on-failure
```

Esto crea tanto `libvmar_prototypes.a` (existente) como
`libvmar_prototypes.dylib` (macOS). En Linux el segundo archivo termina en
`.so`. La opción de compilación compartida está **desactivada por defecto**
para mantener el comportamiento anterior de construcción e instalación.

## 2. Python: ejecutar el ejemplo

En una terminal de la carpeta raíz (también desde el terminal de PyCharm):

```sh
python3 examples/python_ctypes.py --library build-python/libvmar_prototypes.dylib
```

En Linux:

```sh
python3 examples/python_ctypes.py --library build-python/libvmar_prototypes.so
```

La salida esperada es:

```text
PT-P1 Python ctypes PASS: class=10 probability=0.99326560643992023 tie=0
```

El caso reproduce `examples/generic_features.c`: cuatro mediciones genéricas,
dos clases `10` y `20`, dos características y una observación `[2.5, 1.5]`.
Valida clase predicha, ausencia de empate, probabilidad y normalización con
tolerancia `1e-12`.

## 3. Contratos FFI

- Las estructuras Python respetan el orden y tipos de `prototypes.h`.
- `ctypes.c_size_t` corresponde a `size_t` y `ctypes.c_uint32` a `uint32_t`.
- Todas las estructuras reciben `struct_size = ctypes.sizeof(Clase)`.
- Los datos son `double` en orden por filas; `row_stride` se expresa en
  elementos `double` y no en bytes.
- El esquema `signals_v1` debe coincidir en entrenamiento y predicción.
- Python conserva vivos los arreglos de entrada durante la llamada C.
- El puntero opaco `vmar_proto_model` se libera obligatoriamente en `finally`.
- El espacio de trabajo de predicción requiere `3 * B * K` elementos `double`.
- Un estado de retorno diferente de `VMAR_PROTO_OK (0)` es un error.

## Alcance

Se trata de un **ejemplo Python de uso de PT-F1** sobre la biblioteca que
contiene PT-F1…PT-F3-F2, no de un paquete Python publicado ni de una cobertura
FFI completa de calibración o incremental. Las referencias R32/R128 y sus
pruebas de equivalencia siguen siendo independientes.
