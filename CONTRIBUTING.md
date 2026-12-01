# Contribuir a vMAR.Prototypes

Proyecto de investigación bajo licencia MIT. Todas las propuestas deben mantener la separación entre matemática de prototipos, calibración, actualización, adaptadores de dominio y meta-control.

1. Cree una rama temática y describa claramente qué contrato desea ampliar o corregir.
2. Acompañe cualquier cambio matemático con un caso de prueba C23 reproducible, comparación contra fuente independiente y criterios explícitos de equivalencia.
3. Ejecute `cmake`, `ctest` y el consumidor instalado antes de solicitar integración.
4. Documente riesgos numéricos, procedencia, incompatibilidades y estados de calibración.
5. **No edite silenciosamente** las fuentes históricas cerradas PT-F1/PT-F2/PT-F3-F1/PT-F3-F2. Si se necesita una evolución de API, proponga símbolos nuevos y documente su compatibilidad.
6. No envíe imágenes privadas, datos personales, claves, tokens, carpetas de compilación ni manifiestos que revelen rutas personales.

Los resultados experimentales deben distinguir claramente `PASS` observado, oráculo independiente y pruebas pendientes. Las etiquetas y publicaciones requieren aprobación del responsable del proyecto.
