# vMAR.Prototypes — PT-F2, calibración y decisiones C23

Versión de trabajo **PT-F2**. Deriva de la referencia matemática PT-F1 ya
validada, sin alterar sus dos archivos originales de API/cálculo. Se añade una
capa opcional e independiente (`calibration.h`, `calibration.c`).

## Componentes

1. **PT-F1 congelado:** centroides, distancias, score `-distancia` y softmax.
2. **Calibración PT-F2:** tren y calibración separados por IDs de origen. Los
   radios son percentiles de distancias intra-clase de entrenamiento. Los pisos
   de confianza/margen son percentiles de ejemplos **correctos** de calibración.
3. **Decisión PT-F2:** aceptar si pasan ambos pisos; si no, aceptación cautelosa
   opcional cuando la distancia queda dentro del radio de clase; en otro caso
   rechazo. La capa registra puntuación, margen, distancia y razón.
4. **R32/R128:** oráculos independientes usando las funciones originales de
   puntuación/softmax y `stats::quantile(type=7)` en RStudio.

La política es experimental: los umbrales son cuantiles de referencia, **no**
una estimación validada de probabilidades verdaderas ni garantía de cobertura.
El experimento de 5 filas verifica equivalencia matemática, no desempeño
estadístico en imágenes reales. La partición final de prueba queda excluida de
la calibración. `VMAR_PROTO_NOT_OPERATIONAL` se reserva para una integración
operativa futura y no se emite con una política insuficiente: se devuelve error.

## Implementación y estados

`vmar_proto_calibrate_new` exige al menos dos clases y `min_correct >= 1`; si
no se alcanza `min_correct`, devuelve `VMAR_PROTO_ERR_STATE` sin producir objeto.
`vmar_proto_decide` procesa una fila con la matemática exacta de PT-F1. Queda
pendiente diseñar una segunda API para agregación de lotes y vinculaciones de
estado de operación del sistema completo.

## Comandos

En macOS, seguir estrictamente
[`evidence/PT_F2/GATE.md`](evidence/PT_F2/GATE.md), primero **CLion C23**, después
**RStudio R32/R128**, luego comparador independiente y evidencia SHA-256.

Para Linux con compilador C23 y `make`:

```sh
make check
```
