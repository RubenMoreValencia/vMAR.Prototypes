# Estrategia de publicación y versionado — PT-C1

**Estado:** propuesta técnica; publicación externa **no ejecutada**. Propietario del proyecto: Dr. Rubén Alexander More Valencia.

## 1. Identidad y posición en el ecosistema

Nombre de biblioteca: `vMAR.Prototypes`; namespace C: `vmar_proto_*`; target público: `vmar_prototypes::prototypes`; paquete CMake: `vmar_prototypes` (CONFIG). Se recomienda repositorio hermano autónomo `RubenMoreValencia/vMAR.Prototypes` o, si el investigador prefiere, una organización `DSNeuralRNAS`. **No** incrustar estas fuentes bajo el código interno de `vMAR.Image` o `vMAR.ML`.

## 2. Política de versiones propuesta

- **Versión de distribución CMake:** `0.3.2` para esta consolidación preliminar, consistente con el árbol fuente PT-F3-F2; se propone etiqueta preliminar `v0.3.2-ptc1` después de validar instalación y consumo en Mac.
- **Macros heredadas:** `VMAR_PROTO_VERSION_MAJOR/MINOR/PATCH` continúan en `0.1.0` dentro de `prototypes.h` por congelación de PT-F1. **No representan la versión de distribución del paquete consolidado.** Su futura corrección exige un cambio de API explicitado y versionado, sin alterar el archivo de referencia cerrado.
- **SemVer:** introducir en la siguiente evolución una API de consulta de versión de distribución separada de los macros históricos; cambios incompatibles de ABI requerirán versión mayor, nuevos símbolos compatibles versión menor, arreglos no incompatibles versión patch.
- **No publicar como 1.0** hasta cumplir ABI/documentación instalable, pruebas multi-OS, gestión de procedencia y estabilización de interfaces de estado.
- **Etiquetas de evidencias:** conservar directorios `evidence/PT_F*` y hashes de origen; registrar separado el manifiesto del artefacto publicado.

## 3. Estructura del repositorio

```text
vMAR.Prototypes/
  include/vmar_prototypes/   API pública C23
  src/                       implementación independiente
  cmake/                     configuración de paquete CMake
  examples/                  casos sin dependencia visual y consumidor externo
  tests/                     contratos PT-F1...PT-F3-F2
  reference/                 oráculos R32/R128 y comparadores Python
  docs/                      API, ADR, fundamentos y publicación
  evidence/                  protocolos históricos y por hito
  CMakeLists.txt / LICENSE / README_PT_C1.es.md
```

No subir directorios generados `build*`, objetos, ejecutables ni datos privados del Mac. Los CSV de evidencia de autoría del investigador solo se publicarán tras su revisión de procedencia y anonimización; conservar SHA-256 y acta para rastreabilidad.

## 4. Puertas previas a publicar

1. GCC C23 y AppleClang macOS con `ctest` completo, incluidos ejemplos.
2. `cmake --install` en prefijo privado y `find_package(vmar_prototypes CONFIG REQUIRED)` desde un proyecto consumidor **externo**.
3. Paridad R32/R128 de PT-F1 a PT-F3-F2 se referencia a sus actas de cierre existentes; no reescribir esos resultados.
4. Integridad SHA-256 nueva de archivos de distribución y archivos congelados.
5. `README` EN/ES, `LICENSE` MIT, notas de instalación, API pública y limitaciones.
6. Auditoría de publicación: no incluir rutas personales absolutas en ejemplos de instalación ni claves/token/archivos de usuario. Las rutas de `reference/` siguen por compatibilidad y deben configurarse para un entorno distinto.

## 5. Canal de publicación

Propuesta: rama de preparación `release/pt-c1`, revisión de cambios frente a las fuentes congeladas, integración con revisión y etiqueta `v0.3.2-ptc1` **solo después de PASS instalable**. Distribuir ZIP de fuentes y checksums; no publicar binarios universales `.dylib` o `.so` hasta definir matrices de plataforma/ABI. Automatización CI de GitHub Actions incluida como propuesta no ejecutada.

## 6. Contratos para consumidores

- `vMAR.Image`: adaptador de extracción/normalización/schema; mantiene dominio visual fuera del núcleo.
- `vMAR.ML`: adaptador de métricas o decisiones; el meta-control pertenece a `vMAR.ML`, sin introducir intervención en esta biblioteca.
- Otras bibliotecas DSNeuralRNAS: consumir el target exportado, proporcionar vectores numéricos y políticas de origen, validar schemas, revisar estados `STALE`.

**Prohibición de acoplamiento circular:** `vMAR.Prototypes` no debe enlazar con `vMAR.Image` o `vMAR.ML` para compilar. Los consumidores pueden enlazar con `vMAR.Prototypes` y deben probar sus propios contratos.
