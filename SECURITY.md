# Seguridad, límites y reportes

La biblioteca es un componente matemático experimental y no constituye un mecanismo de autorización, autenticación, protección de datos ni verificación criptográfica de procedencia.

- Los llamadores deben validar esquema, dimensión, pertenencia de clases, memoria de buffers y origen de datos.
- La verificación de conteos/centroides no identifica criptográficamente las filas históricas.
- No utilice puntuaciones softmax como probabilidades empíricamente calibradas sin evaluación adicional.
- No habilite decisiones calibradas con políticas de revisión o instantánea diferente.
- La persistencia VMARPT01/VMARPI01 conserva estado y ledger; FNV no autentica archivos ni etiquetas. Use SHA-256 externo de confianza. El guardado POSIX no garantiza durabilidad del directorio ante pérdida súbita de alimentación.

Para reportes de vulnerabilidades, **no publique detalles explotables ni datos de terceros en una incidencia pública**. Contacte al mantenedor mediante el canal privado que figure en el perfil oficial del repositorio una vez publicado. No se publica una dirección de correo no confirmada.
