# PT-P1 — Checklist de preparación y publicación

**Responsable científico:** Dr. Rubén Alexander More Valencia. **Estado inicial:** candidato preparado, no publicado.

## Qué se entrega

- Cuatro módulos C23 públicos: centroides, calibración, incremental y recalibración por revisión.
- CMake `find_package(vmar_prototypes 0.3.2 CONFIG REQUIRED)` e instalación privada.
- Tests originales PT-F1…PT-F3-F2, dos ejemplos genéricos, consumidor externo.
- Ejemplo `examples/python_ctypes.py` con biblioteca compartida opcional (`VMAR_PROTO_BUILD_SHARED=ON`); guía `docs/PYTHON_C23.es.md`.
- Referencias R32/R128 y comparadores Python, con rutas originales configurables por variables de entorno.
- API, ADR, síntesis científica, licencia, citación, contribución, seguridad, CI y estrategia de versiones.

## Evidencia acumulada antes de PT-P1

Rubén observó en macOS: PT-C1 `10/10` CTest PASS, instalación de headers/biblioteca/Config, `find_package` y consumidor externo PASS, manifiesto `18/18 OK`. Antes: PT-F1 `31`, PT-F2 `35`, PT-F3-F1 `67`, PT-F3-F2 `28` aserciones; paridad independiente R32/R128 con tolerancia `1e-12`.

## Diferencias editoriales frente a PT-C1

1. `CMakeLists.txt`: filtro de `.DS_Store` y archivos `._*` en docs instaladas.
2. `reference/run_in_RStudio_PT_F2.R`, `PT_F3_F1.R`, `PT_F3_F2.R`: rutas de proyectos originales R parametrizadas con `VMAR_R32_PROJECT_DIR` y `VMAR_R128_PROJECT_DIR`; **los cálculos, fixtures y cuantiles no cambian**. Los hashes de estos scripts ya no serán iguales a los manifiestos históricos de cierre; este cambio es exclusivo de distribución.
3. Los documentos de evidencia históricos contienen rutas convertidas en ejemplos genéricos, preservando los resultados y comandos de prueba.
4. Metadatos y guías de publicación añadidos; los archivos C23 de API/implementación son idénticos a PT-C1.

## Puertas pendientes de publicación

La comprobación final, ahora reproducible con un único comando en macOS, está
documentada en [`PT-P1_FINAL_CIERRE.es.md`](PT-P1_FINAL_CIERRE.es.md) y en
`scripts/validate_pt_p1_macos.sh`.

- [ ] Validar ZIP de fuentes extraído en carpeta nueva, compilación limpia y `ctest 10/10` en AppleClang.
- [ ] Confirmar instalación a prefijo privado y consumidor externo `PASS`.
- [ ] Revisar el paquete con `rg` para detectar rutas personales, secretos y binarios generados.
- [ ] Verificar SHA-256 de archivos matemáticos congelados contra referencias PT-C1.
- [ ] Crear manifiesto SHA-256 del ZIP final, conservarlo en el acta de publicación.
- [ ] Elegir destino de GitHub (usuario u organización), visibilidad y nombre.
- [ ] Crear repositorio, subir fuentes, comprobar CI y registrar URL real.
- [ ] Aplicar etiqueta `v0.3.2-ptp1` o la denominación aprobada, adjuntar notas y checksum.

## Uso de RStudio en un equipo distinto

En R, antes de ejecutar los oráculos:

```r
Sys.setenv(VMAR_R32_PROJECT_DIR = "/ruta/a/Img3232.DSNeuralRNAS")
Sys.setenv(VMAR_R128_PROJECT_DIR = "/ruta/a/Img128128.DSNeuralRNAS")
source("reference/run_in_RStudio_PT_F3_F2.R", encoding = "UTF-8")
```

El script PT-F1 histórico continúa admitiendo archivos ZIP originales mediante las variables `IMG3232_REFERENCE_ZIP` y `IMG128128_REFERENCE_ZIP`.

## Semántica de publicación

Este ZIP es una **carpeta para subir**. Ningún paso de este documento constituye un push, tag o release ya ejecutado. La publicación final depende de la elección explícita del repositorio y de confirmar las puertas anteriores.
