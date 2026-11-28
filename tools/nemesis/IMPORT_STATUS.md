# Importación parcial Némesis v1.7

Rama de staging, sin integración en la ROM. Se han importado el generador N17, su cabecera, test_v17.c, Makefile y documentación. Faltan los fuentes completos de `legacy/` y `adaptive/`, los tests de esas dependencias y los registros de ejecución. El Makefile no es ejecutable hasta completar la importación. El README describe el paquete completo, no el estado de esta rama.

Paquete original: `nemesis_v17_consolidado.zip` (SHA-256 `404e63b6d0ac6f9b673707920cfdbf809e56c0bdd633637572df05b4a016018e`).

## Completar la importación

Desde la raíz del repositorio, en la rama `feature/nemesis-engine-v1.7`, con el ZIP descargado:

```sh
sha256sum /ruta/nemesis_v17_consolidado.zip
# Comprobar el hash de arriba antes de extraer.
tmp=$(mktemp -d)
unzip -q /ruta/nemesis_v17_consolidado.zip -d "$tmp"
cp -a "$tmp/nemesis_v17/." tools/nemesis/
make -C tools/nemesis test
make -C tools/nemesis sanitize
git add tools/nemesis
git commit -m 'Complete Nemesis v1.7 source import'
git push origin feature/nemesis-engine-v1.7
```

Revisar los cambios antes de confirmar y no fusionar en master hasta verificar la integración real con Genesis y el motor de batalla de Unholy. No afirmar resultados de GBA hasta medir la ROM.
