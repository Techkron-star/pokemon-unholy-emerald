# Némesis v1.7 — importación completa

Se han importado los 55 archivos del paquete original `nemesis_v17_consolidado.zip` (SHA-256 `404e63b6d0ac6f9b673707920cfdbf809e56c0bdd633637572df05b4a016018e`). Este archivo de estado es adicional al paquete original.

Código independiente en `tools/nemesis/`; aún no integrado en la ROM ni activado en el motor de batalla. Los registros incluidos pertenecen a las pruebas previas en PC, no a CI ni a GBA. Para verificar localmente: `make -C tools/nemesis test` y `make -C tools/nemesis sanitize`. Consultar README para pendientes de integración con Unholy y Genesis. No fusionar sin revisión y pruebas reales.
