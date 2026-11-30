# Genesis: acceso desértico de la Torre Espejismo

La entrada puede trasladarse a un marcador en un desierto procedural que el
runtime haya validado. Se prefieren las anclas nativas alcanzables antes de
Surf; si no hay desierto allí, una ruta posterior puede alojar el acceso sin
eliminar sus requisitos originales de progreso. La selección pertenece a
la semilla y a la preparación del mundo: no se busca un destino al pulsar A ni
al cambiar de mapa. Si no existe un ancla segura, se conserva la torre nativa
de Ruta111. Native no activa la reubicación.

El marcador es el letrero primario completo General003, solo de apariencia;
no cambia la colisión del suelo. Pulsar A frente a él requiere las Gafas
Aislantes. Conduce a GenesisMirageApproach, una región desértica contenida
con la fachada auténtica de la torre. Por tanto se traslada el acceso; la
fachada no se importa directamente en el tileset de la ruta anfitriona.

El mapa de acceso usa General+Mauville. Conserva exactamente la fachada en
(18..20,53..58), el punto de caída (19,59), la posición inicial del actor de
caída (19,53), el arte y el código nativos de desintegración. Un localId propio
identifica al actor en este mapa. Los interiores, los fósiles, sus flags y el
puzzle de suelo agrietado/Mach Bike permanecen authored. Los IDs de los nuevos
mapas y layouts se añaden al final de las tablas existentes.

Salir del primer piso y la caída del cuarto piso se redirigen a esta región.
Su salida de cueva en (11,64) regresa al punto approach del host. No se usa el
slot dynamicWarp global, que otros eventos pueden sobrescribir. La política
valida los límites s8 de las coordenadas; si un guardado se carga sin ancla
o en Native, la salida vuelve al punto nativo seguro de Ruta111 (19,59).
Tras elegir un fósil, el colapso conserva la liberación del otro fósil en el
Desert Underpass y el marcador deja de mostrarse. Al volver a la región se
usa el layout sin torre.

Verificación:

```sh
python3 tools/genesis/genesis2_mirage_test.py
make -C tools/genesis genesis2-landmarks-test
python3 tools/genesis/genesis2_mirage_arm_test.py --core ../mgba/build-libretro/mgba_libretro.so
```

Las pruebas recorren ambos layouts desde la llegada hasta la salida, comparan
las 18 celdas exactas de fachada con su fuente nativa y ejecutan la política de
warps de producción con ASan/UBSan: salida1F, caída4F, regreso al host, fallback
Native, límites de coordenadas y destinos ajenos. La selección del ancla es
responsabilidad del runtime: las anclas tempranas se filtran por alcanzabilidad
nativa sin Surf y todas se validan contra el terreno preparado. La selección
puede conservar el acceso nativo si esta semilla no ofrece un desierto seguro.

La fixture ARM ejecuta las funciones de warp reales, el requisito de Gafas
Aislantes, la fachada y el colapso nativo completo, la liberación del otro fósil
y la caminata a la salida. No sustituye una partida completa en Android.
