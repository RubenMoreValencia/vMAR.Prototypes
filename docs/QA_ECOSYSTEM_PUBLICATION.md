# QA — publicación 0.3.5

2026-12-02, Linux/Clang 17/CMake 3.31.6.

- CTest 12/12 PASS; compilación estática y compartida.
- Instalación, consumidor externo C23 y Python ctypes PASS.
- Makefile actualizado: `make check CC=clang` PASS, incluidos los dos nuevos contratos de persistencia y checkpoint.
- Los 15 archivos de `src/` e `include/` coinciden byte por byte con O.5-F56. Ocho registros históricos recuperados y verificados mediante Git blob SHA-1 contra `main`.
- Integración desde instalación independiente con ML 0.1.0 e Image 0.4.12: PASS.

La verificación nueva se ejecutó en Linux. Los oráculos históricos R y la nueva CI remota no se han reejecutado; el cierre macOS de O.5-F56 se conserva como evidencia anterior.
