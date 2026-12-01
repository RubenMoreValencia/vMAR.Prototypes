# PT-P1-Final — Acta de cierre técnico y puerta de publicación

**Autor:** Dr. Rubén Alexander More Valencia.
**Versión candidata:** `v0.3.2-ptp1`.
**Estado:** paquete publicable preparado; publicación remota pendiente.

## Evidencias ya confirmadas

1. En macOS AppleClang 17, el investigador informó `10/10` pruebas CTest PASS,
   compilación simultánea de `.a` y `.dylib` y ejecución Python `ctypes` PASS:
   `class=10`, `probability=0.99326560643992023`, `tie=0`.
2. En el entorno de preparación Linux, las 161 aserciones C23 y los dos ejemplos
   genéricos se ejecutaron satisfactoriamente; el ejemplo Python con `.so`
   también devolvió PASS.
3. Los ocho archivos `.c`/`.h` matemáticos coinciden con las huellas históricas
   PT-C1 fijadas en `evidence/PT_P1_FINAL/core_sha256.txt`.
4. PT-F1, PT-F2, PT-F3-F1 y PT-F3-F2 conservan sus resultados experimentales de
   equivalencia R32/R128 independientes, registrados en sus evidencias de origen.

## Verificación final en el Mac

Tras extraer el ZIP, abrir la terminal en la raíz `vMAR.Prototypes` y ejecutar:

```sh
sh scripts/validate_pt_p1_macos.sh
```

El script comprueba los ocho SHA-256, ejecuta los diez CTest, prueba Python,
instala la biblioteca estática y compartida en `stage/`, compila un consumidor
CMake externo y comprueba las huellas nuevamente.

## Condiciones de publicación

- Mantener `src/` e `include/vmar_prototypes/` idénticos al núcleo aprobado.
- Verificar que no se suben `build*/`, `stage/`, ficheros binarios ni datos privados.
- Subir fuentes, licencias, API, ejemplos y evidencia de los contratos.
- Tras el push, observar resultados reales de GitHub Actions en macOS y Linux.
- Registrar URL del repositorio, visibilidad, commit publicado y SHA-256 del ZIP.
- Crear la etiqueta **solo después** de las comprobaciones anteriores.

No se declara en esta acta una instalación PT-P1-Final en macOS ni un push a
GitHub que todavía no hayan sido observados. La evidencia de instalación
histórica corresponde a PT-C1, no al nuevo paquete Python–C23.
