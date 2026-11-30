# Genesis — contratos de acceso y progresión

La generación conserva las interfaces de movimiento de cada mapa. Una ciudad,
entrada, escena o conexión no puede quedar aislada por agua, bosque o una isla
nueva. Los puntos de historia y sus movimientos conservan áreas nativas
revisadas; la firma de componentes distingue también estados de actores y MO.

## Capacidades reales

El nivel ecológico de una ruta no indica qué MO tiene el jugador.
`field_move.c` y `unholy_qol.c` siguen siendo la autoridad de uso en el juego:
la medalla necesaria no concede por sí sola una MO que aún no se obtuvo.

| Perfil comprobado | Capacidad disponible |
| --- | --- |
| Inicio | Caminar, sin Surf |
| Primera medalla | Corte, cuando la MO está disponible |
| Tercera medalla | Golpe Roca, además de Corte |
| Quinta medalla | Surf, además de las anteriores |
| Séptima medalla | Buceo, además de las anteriores |
| Octava medalla | Cascada, además de las anteriores |

Los objetos cortables y las rocas rompibles bloquean el grafo cuando falta su
capacidad. Los peñascos de Fuerza permanecen bloqueados en este modelo:
resolver empujes, reinicios y estados de todos los puzzles es otra tarea. Los
puentes, saltos, corrientes y otros mecanismos especiales quedan como
interfaces nativas protegidas, no como suelo ordinario intercambiable.

## Horneado y comprobación independiente

`tools/genesis/genesis2_progression.py` ofrece:

- `native_contracts(...)`: componentes ordinarios nativos por estado.
- `component_signatures(...)`: tupla de componentes que identifica cada celda.
- `refine_regions(...)`: divide una región editable por esas firmas. Una
  expansión sobre un árbol hereda una firma vecina inequívoca; dos frentes
  de firmas distintas conservan un separador protegido.
- `pre_surf_reachable(root)`: celdas nativas alcanzables después de la cuarta
  medalla y antes de Surf para filtrar anclas opcionales. Es una operación de
  horneado, con caché local; no se ejecuta al entrar en una ruta.

El verificador no toma los padres, puertos ni etiquetas del plan generado como
prueba de que exista un camino. Lee las celdas físicas publicadas por el motor
C y reconstruye componentes desde los atributos de los tilesets nativos. En
los bordes de la máscara editable, conexiones y aproximaciones de warps,
comprueba que la partición alcanzable coincida con la nativa para cada perfil:
no acepta conexiones nuevas entre dos interfaces antes separadas ni pierde
una conexión que existía. El dibujo y los colores de bioma no conceden Surf.

Esta propiedad permite componer los mapas a través de conexiones y warps
nativos que no han cambiado. No representa una simulación completa de todos
los flags, NPC móviles, puzzles, bicicletas, scripts o decisiones de la
aventura. Los mapas y scripts no revisados conservan su geometría nativa.

## Escenas comprobadas expresamente

En Bosque Petalia se prueban sus seis warps con cero medallas, antes y después
de retirar al empleado Devon y al recluta; también se comprueban las zonas de
Corte al disponer de esa MO. El bosque sigue siendo un mapa separado y sus
entradas no se convierten en una llanura exterior.

En Ruta 119 se prueba la llegada por el sur `(16,139)`, la aproximación al
Instituto Meteorológico `(6,33)` y la salida a Arborada `(39,6..10)`. Con los
dos reclutas Aqua en `(13,33)` y `(13,34)`, la llegada a pie al Instituto debe
seguir abierta y el puente hacia Arborada debe conservar su bloqueo. Después
de la escena de Shelly y de `FLAG_HIDE_ROUTE_119_TEAM_AQUA`, la salida se abre.
También se comparan ambos estados con Surf disponible.

La búsqueda de esas escenas mantiene el estado `(celda,elevación)`. Un tile de
puente con elevación 15 conserva la elevación de llegada, como hace
`ObjectEventUpdateElevation`; tratarlo como suelo ordinario uniría por error
el recorrido superior y el inferior. El requisito previo de Surf para llegar
a esta parte de Hoenn está en el cruce de Ruta 118 desde Malvalona, no en un
chequeo local de la puerta del Instituto.

## Barcos y anclas antes de Surf

`genesis2_event_islands.py` reserva el recorrido completo de los cuatro viajes
de Arenque: Ruta104↔Pueblo Azuliza y Pueblo Azuliza↔Ruta109. Los movimientos
atraviesan mapas contiguos, de modo que proteger solamente el embarcadero no
basta. Se comprueban sus coordenadas, offsets, dimensiones y hashes de las
fuentes revisadas. El recorrido interrumpido por la llamada del padre se
comprueba contra el viaje completo. Una fuente de transporte modificada
deshabilita geometría nueva hasta revisar el contrato.

Para las anclas opcionales anteriores a Surf, el recorrido nativo comienza en
Villa Raíz, atraviesa conexiones exteriores y pasajes revisados: Bosque
Petalia, Túnel Fervergal, Senda Ígnea y la primera sala de Cascada Meteoro. Los
viajes de Arenque usan las llegadas de caminata reales; el teleférico usa sus
destinos y movimiento de salida literales, con el episodio del Monte Cenizo
resuelto. Se permite Corte y Golpe Roca. No se supone vuelo, Surf ni un
teletransporte arbitrario de script. Las ciudades de Arborada, Calagua y
Algaria y la Ruta119 no resultan alcanzables en ese perfil.

El selector de una entrada procedural debe comprobar tanto la celda del
marcador como su aproximación contra ese conjunto, además de validar el
terreno ya generado. La pertenencia del mapa a una lista de rutas tempranas
por sí sola no demuestra que todas sus zonas sean accesibles.

## Reproducción

```sh
python3 tools/genesis/genesis2_event_islands_test.py
python3 tools/genesis/genesis2_progression_test.py
python3 tools/genesis/genesis2_progression_test.py --seeds 100
```

El último comando compila `genesis2_progression_export.c`, prepara mundos con
el generador C real y verifica sus celdas físicas. Incluye rechazo de uniones
prematuras, interfaces obstruidas, formato truncado y la separación de las
capas de un puente. No sustituye una partida completa en Android.
