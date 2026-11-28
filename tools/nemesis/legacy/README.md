# Nemesis Engine 1.0.2 — revisión independiente de Partes I–II

Objetivo: generar adversarios interesantes, no reproducir Smogon al pie de la letra. Esta es una reconstrucción revisada de las interfaces y algoritmos entregados en el chat, no un diff aplicado al repositorio real. Sustituye al parche provisional 1.0.1 para una prueba aislada. No copiar automáticamente sobre Partes III–IV.

## Ejecutar

    make test
    make san
    make clean && make CC=clang test

Compilado en PC con GCC y Clang, C99 y advertencias estrictas con `-Werror`. GCC ASan + UBSan: PASS. Ver `RESULTADOS.txt`. Las pruebas usan una pequeña base de datos sintética, con IDs dispersos y learnsets explícitos de prueba; no es el catálogo canónico. No se ha compilado ni medido en GBA ni integrado en Unholy Emerald.

## Qué cambia

- Reutiliza el RNG de 1.0.1 con derivación versionada, sin solapamiento de bits y muestreo acotado exacto cuando se usa TryRange. La revisión 1.0.2 cambia las semillas; no mezclar snapshots de versiones distintas.
- Mantiene los IDs de los 36 arquetipos, los 27 roles y los nueve perfiles originales. Cambia la selección, ponderación y composición de los perfiles; añade una excepción controlada de nivel y perfiles básicos más utilizables. No todos los arquetipos están implementados o probados; los no soportados o inviables caen en una alternativa identificada como Balanced Offense, no se etiquetan falsamente como la estrategia solicitada.
- El proveedor expone catálogo de movimientos, legalidad, nivel y opcionalmente restricciones de especies, objetos y megaevolución. El núcleo ya no usa IDs demo para elegir movimientos u objetos. Los proveedores deben inicializarse a cero y recompilarse (las estructuras crecen). Para producción, `move_legal`, `species_allowed`, `item_allowed`, `trainer_level`, tabla de tipos completa y catálogo de efectos son esenciales: el fallback de `species_can_learn` no comprueba nivel ni progreso.
- Cada equipo aceptado pasa por el validador, incluso si es fallback. Se rechazan counts fuera de rango, EV excesivos, movimientos duplicados o desconocidos, habilidades ajenas a especie, formas marcadas solo para combate y megas incompatibles con el contrato. Las extensiones con ID no cero requieren un efecto registrado. Un error final devuelve equipo vacío para que el anfitrión use sus equipos originales; nunca usar el buffer como equipo válido en ese caso.
- Los candidatos se puntúan por cobertura, tipo temático, rol, sinergia y variación determinista. Hasta 24 candidatos por slot y cuatro intentos; se escanea un máximo de 2048 movimientos por selección. No es un presupuesto GBA medido; para producción conviene proporcionar learnsets compactos y precalcular candidatos. Generación fuera del bucle de combate.
- A dificultad inferior a 75 se reducen EV/IV de Pokémon que no son nivel 1. El nivel real viene del anfitrión. Esta curva es provisional; el módulo de progresión de Parte III puede sustituirla.
- Baton Pass comprueba emisor y receptor diferentes, mejoras de ataque/ataque especial compatibles, velocidad mediante movimiento o habilidad, y dos movimientos ofensivos en el receptor. La prueba obtiene Scolipede (Impulso) y Salamence con megapiedra. FEAR exige Endeavor, prioridad y objeto etiquetado como Focus Sash. Dual Screens exige ambas pantallas; Rain requiere clima correcto y un usuario compatible; Toxic Stall exige Tóxico y recuperación; Perish Trap exige atrapamiento, Canto Mortal y Protección. Son condiciones de construcción, no simulaciones de combate.
- Evaluador de counters heurístico: usa tipos, movimientos y velocidad aproximada; no es un simulador, ni se inyecta aún el snapshot del jugador en el builder. No afirmar que sus resultados garantizan counters. El adaptador/Parte III deberá pasar información pública explícitamente.

## Compatibilidad / integración posterior

Las funciones principales de Partes I–II siguen disponibles y se agregaron APIs (`NemesisOptimizer_ForPlan`, `NemesisBuilder_BuildForArchetype`, `NemesisValidator_ValidateContext`, `NemesisArchetype_CheckTeam`). Las estructuras `NemesisMove` y `NemesisDataProvider` crecen y `NemesisRoles_DamageKind` devuelve 3 para ausencia de ataques directos; revisar los usos de Parte III antes de fusionar. No hay compatibilidad binaria ni verificación de compatibilidad con una Parte III todavía no entregada. `species_can_learn` sigue disponible, pero ya no es permisivo cuando falta. La demo sustituye la original de 30 especies por fixtures acotados; no copiarla a la ROM. El Makefile original y tests antiguos se sustituyen por la suite revisada; no se ejecutaron los tests originales sin modificaciones.

Pendiente: dobles (se rechazan explícitamente en esta revisión), planes tácticos y ejecución de estrategias, detección real de recarga de Hiperrayo, Mofa/Niebla, PP, stamina y encadenamiento, integración de mutaciones/artefactos/encantamientos en generación, adaptación a amenazas del jugador, perfiles individuales para cada gimnasio/Alto Mando, persistencia de equipos, Genesis, modo Set, API final y rendimiento real. Los streams están derivados pero todavía no todos se consumen de manera independiente; no se certifica aislamiento completo de la generación. El catálogo de estrategias sigue siendo parcial y sus requisitos son heurísticos. La IA aún no toma decisiones: este código prepara equipos.

### Contrato recomendado para Parte III

El planificador debe recibir el equipo ya validado y su arquetipo real, incluyendo fallback. Las acciones deben consultar legalidad del anfitrión, coste de stamina, PP, recarga, información observada, cambios legales y efectos. Reevaluar antes de cada turno. No ejecutar una cadena de Relevo si el receptor ha caído, no utilizar Esfuerzo si no puede reducir PS, ni gastar turnos poniendo pantallas activas. Mantener un fallback táctico legal. El criterio es que el jugador tenga que pensar, no que la IA siempre encuentre la jugada perfecta.

## Parte III revisada — IA táctica, revisión 3

Se integra una implementación corregida de los contratos de DeepSeek con la
base revisada de las partes I–II. Se conserva `NEMESIS_VERSION_WORD` 1.0.2
para no alterar las semillas de generación ya verificadas. Esta entrega añade
estructuras de combate nuevas; no es compatible a nivel binario con las
estructuras tácticas originales de DeepSeek. Recompilar todos los módulos.
`F3_PERISH` ya identifica Canto Mortal; no añadir `F2_PERISH=0x2000` porque
colisionaría con `F2_TERRAIN` en esta base.

### Contrato táctico obligatorio

- `NemesisPlanner_Init` recibe el equipo y arquetipo **realmente generado**,
  incluido el arquetipo alternativo si el builder usó fallback.
- `NemesisBattleSnapshot`: el juego debe proporcionar todos los movimientos
  propios en sus slots reales, PP disponibles, stamina, estado y boosts.
  Para el adversario, solamente información pública/observada. No exponer HP
  absoluto, objetos, habilidades o movimientos ocultos; dejar los campos
  desconocidos en cero, y `opponent_hp_exact_known=0` si procede.
- `legality_known=1` indica que las máscaras `legal_moves`, `legal_switches`,
  `legal_recipients` y `legal_pass` se han construido con el motor real de
  combate. Incluir bloqueo por Encore, Choice, recarga, objetivos, PP, estados,
  atrapamiento y mecánicas custom. Si falta este contrato se devuelve error.
- `NemesisBattleEvaluator` permite estimar daño, daño entrante y filtrar
  acciones usando las reglas del juego. El cálculo interno es una heurística
  basada en estadísticas base, no la fórmula completa de Unholy Emerald.
- `NemesisAction.recipient` es el slot propio de destino de Relevo; el juego
  debe ejecutar el movimiento y efectuar el cambio mediante sus reglas reales.
  `target` indica adversario; para movimientos propios/de campo, el adaptador
  debe interpretar el objetivo según el efecto del movimiento.
- `NEMESIS_ACTION_NONE` + error significa delegar al selector legal nativo;
  no es una orden de pasar turno. PASS solo si el anfitrión lo autoriza.
- Llamar una vez por decisión/turno confirmado; los contadores de diagnóstico
  no son un registro de acciones efectivamente ejecutadas. Singles solamente.
- Se evalúan hasta cuatro movimientos y cinco cambios en turno normal;
  hasta seis candidatos al elegir reemplazo sin Pokémon activo. No hay búsqueda
  profunda ni simulación completa. Los campos de presupuesto se mantienen como
  contrato, no como un multiplicador de búsqueda. Los estimadores deben ser
  baratos y no modificar el estado de combate ni consumir RNG de combate.

### Qué se ha comprobado

`make test` y `make san` (ASan + UBSan). `test_tactics.c` utiliza equipos del
constructor y ejecuta decisiones en un intérprete mínimo de efectos. Se prueban
Relevo con receptor, F.E.A.R. (supuesto de Banda Focus y turno favorable),
pantallas distintas, trampa/canto/salida, tóxico/recuperación, PP, stamina,
Mofa, reinicio de setup tras perder mejoras, cambio forzado, recarga rival,
máscaras dispersas, ausencia de acción legal y determinismo. No demuestra
que Perish Trap garantice un KO: la liberación de la trampa, los cambios del
rival y el contador dependen del anfitrión. El simulador no es una batalla
real; tampoco demuestra competitividad contra jugadores reales.

### Limitaciones y Parte IV

No hay adaptador real de Emerald/Genesis, ni compilación GBA, ni combates
 dobles, ni acciones encadenadas. No todos los arquetipos tienen FSM propia.
La IA genérica no modela todos los efectos de movimientos, objetos o habilidades.
La progresión devuelve políticas; no activa por sí sola modo Set ni cambia
el nivel del entrenador (el provider sigue siendo la autoridad). No se
completó la parte IV ni la prueba masiva de 100 000 generaciones. Falta conectar
los callbacks con el juego, medir rendimiento y probar batallas reales.
