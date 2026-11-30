# Entrenadores según el bioma de Génesis

Los entrenadores ordinarios de rutas y bosques pueden usar especies de la
comunidad ecológica de su posición. La selección depende de la semilla, del
mapa, del entrenador original y de la posición dentro del equipo. No depende
del nivel del jugador y no consume el RNG global del juego.

Esta capa requiere terreno procedural, la opción de fauna activada y un
hábitat preparado válido. Sin esas condiciones se conserva el equipo escrito
en la ROM. No hace búsquedas de rutas ni prepara mapas al entrar en combate.

## Qué cambia

- Especies de los entrenadores ordinarios vinculados a objetos y scripts
  reconocidos. Sus revanchas comparten la identidad del entrenador original.
- Movimientos de la nueva especie por su learnset nativo al nivel del equipo,
  habilidad nativa y género compatible. Se descartan apodos y formas
  Gigamax/Tera específicos de una especie anterior.
- Pescadores, nadadores, marineros y bañistas conservan fauna acuática cuando
  el hábitat tiene agua. En un mapa sin tierra se usa la comunidad acuática.

Se mantienen cantidad de Pokémon, nivel, IV, EV, naturaleza, amistad y equipo
genérico. Los objetos dependientes de una especie, como megapiedras o Light
Ball, se retiran cuando la especie cambia. No se conceden objetos nuevos.

Los IDs de entrenador, flags de derrota, diálogos, nombres, clases, retratos y
sprites del mapa se mantienen. Esta etapa cambia sus equipos; todavía no
reemplaza visualmente una clase de entrenador por otra.

## Progresión y exclusiones

La comunidad tiene el límite geográfico de la fauna de Génesis. Para un
entrenador de nivel bajo en una región avanzada se reduce el nivel ecológico
efectivo. Además, las especies evolucionadas de los pools actuales respetan
sus mínimos `EVO_LEVEL`, extraídos de los datos reales de la ROM. No es un
solver de todos los métodos de evolución posibles; los pools actuales no
contienen otros métodos de nivel que necesiten un mínimo adicional.

Una lista positiva de clases y los vínculos mapa/objeto/script evitan adaptar
líderes, rivales, campeones, Alto Mando, Magma/Aqua y periodistas. Se excluyen
Link, grabaciones, Frontier, Trainer Hill, bases secretas, compañeros y
Cofradía. Las fábricas que construyen un equipo desde un `Trainer *` sin ID
de ruta también conservan su contenido nativo.

No se implementa ni sustituye Nemesis. Un futuro consumidor de ese motor debe
resolver expresamente su prioridad sobre esta capa.

## Datos y reproducción

`genesis2_trainer_assets.py` genera 552 vínculos de mapa/entrenador, incluyendo
revanchas, y 44 mínimos de evolución de los pools actuales. La comprobación
exige que el header generado coincida exactamente con sus fuentes.

```sh
python3 tools/genesis/genesis2_trainer_assets.py
ASAN_OPTIONS=detect_leaks=0 python3 tools/genesis/genesis2_trainers_test.py --sanitize
python3 tools/genesis/genesis2_trainers_arm_test.py --core ../mgba/build-libretro/mgba_libretro.so
```

Las pruebas host enlazan los adaptadores de producción con límites explícitos
de guardado, hábitat e inventario. Comprueban 264.600 selecciones terrestres
por bioma, semilla, etapa y nivel y 79.380 acuáticas, además de identidad de
revanchas, exclusiones y preservación de datos fuente. La fixture ARM comprueba
la adaptación y la creación cifrada de Pokémon reales; no sustituye una
partida completa ni prueba visual del inicio de cada combate en Android.
