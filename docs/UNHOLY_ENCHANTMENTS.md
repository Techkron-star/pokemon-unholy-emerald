# Encantamientos pasivos — primera tanda

Estado: beta experimental sobre Genesis PR #146. Una runa por Pokémon,
independiente de su objeto, artefacto, habilidad y mutación. No consume ni
regenera stamina. Reutiliza la mochila de artefactos, el selector de Pokémon,
el fabricador y la revisión/confirmación de equipo del resumen.

## Catálogo funcional

| Runa | Familia | Efecto |
| --- | --- | --- |
| Bondad / Kindness | Soporte | +5% EXP por cada nivel que el rival derrotado supere al portador. Respeta el tope duro de EXP. |
| Ira / Wrath | Ofensivo | Daño normal +`floor(15 * PS perdidos / PS máximos)`%. No altera daño fijo, residual ni autoinfligido. |
| Pereza / Sloth | Soporte | Con un portador vivo, cura 5% de los PS máximos del equipo vivo cada 50 pasos voluntarios. No revive, no cura huevos, no se acumula entre portadores. |
| Paciencia / Patience | Defensivo | -10% de daño normal mientras carga/recarga, durante preparación pública de Focus Punch/Beak Blast/Shell Trap o tras ejecutar un movimiento de estado durante ese turno. |
| Avaricia / Greed | Joker | +8% de premio por rival distinto debilitado mientras el portador vivo estaba en campo. Cada identidad rival cuenta una vez; el portador debe sobrevivir hasta el premio. Se usa el mayor registro de un portador, sin sumar varios. |

El 5% de Bondad, 5%/50 pasos de Pereza y 8% de Avaricia vienen del diseño
acordado. El máximo de 15% de Ira, 10% de Paciencia y las recetas son valores
provisionales de esta implementación. Los cinco grupos (incluido Control)
tienen IDs propios; esta primera tanda aún no incluye una runa de Control.
Se reutilizan gemas/paletas nativas por familia como iconos provisionales.
Gluttony, Pride, Lust, Envy, Charity, Diligence, Obese/Skinny/Scavenger y el
resto del catálogo todavía no están implementados.

Las runas de combate del jugador se suprimen en Link, grabaciones, Frontier y
Cofradía en esta primera etapa. No se asignan runas a NPC ni se copian por
Transform/Envy. Los pasos usan un filtro barato; CRC y custodia se verifican antes de curar,
sin recorrer/checksumear el guardado en cada cuadro de caminata.
Los cálculos de vista previa no tiran RNG ni gastan ciclos,
activaciones o recursos. Paciencia usa preparación visible y acciones ya
ejecutadas, nunca lee el movimiento oculto que seleccionó el adversario.

## Obtención y equipo

Cinco recetas con requisito de segunda medalla se añaden al fabricador
existente; el desbloqueo general de esa interfaz se conserva. La runa creada
aparece en el bolsillo visual de artefactos. EQUIPAR permite instalarla en un
Pokémon sin runa. Para sustituirla, el menú indica hacerlo desde Resumen →
START → Encantamiento; allí compara y pide confirmar. También se puede quitar.
La pestaña RUNA muestra nombre y descripción en español/inglés.

Una médium con el sprite nativo Hex Maniac vende las cinco runas en Monte
Pírico, primer piso, en (15,8), fuera de puertas y pasillos estrechos. El
mostrador usa el PokéMart nativo con cantidades, confirmación, dinero y espacio
de mochila; permite comprar más copias aunque ya haya una en mochila o PC.
Solo sus diálogos de entrada/salida cambian entre español e inglés; las
opciones generales de tienda conservan la localización actual del juego.

Precios provisionales del mostrador: Bondad 8.000, Ira 12.000, Pereza 12.000,
Paciencia 10.000 y Avaricia 15.000. No aplica el descuento PokéNews ni cambia
los precios de otras tiendas. El precio global de las runas sigue siendo cero
y mantienen su protección de objeto clave contra venta/intercambio ordinario.

El intercambio devuelve la runa anterior a la mochila. Si no cabe, revierte
el inventario y conserva la anterior. La confirmación comprueba tanto los
bytes del Pokémon como la asociación persistente para rechazar una revisión
que quedó obsoleta. Los objetos y artefactos se siguen editando por separado.

## Guardado y límites de esta etapa

No cambian BoxPokemon, Pokemon, cajas, SaveBlock1/2 ni el tamaño del .sav.
El registro versionado ocupa 300 bytes desde el offset 1280 de SaveBlock4,
protegido por su CRC32. La reserva de Cofradía tiene una aserción de no solape.
Los IDs de objeto 942–946 se añaden al final; los IDs de encantamiento son u16.

El adaptador estándar admite **24 Pokémon encantados simultáneamente**. Al
llenarse rechaza una instalación nueva sin expulsar a otro Pokémon. Quitar
una runa libera un registro; una identidad liberada que ya no existe en el
juego puede reutilizarse sin crear un objeto de la nada. Ampliar esta capacidad
requiere conectar el backend extendido con un UID y directorio compartido;
no se apropia del payload privado SAVX de Genesis ni roba bits de Pokémon.

La asociación heredada personalidad+OT no es un UID global. Antes de leer o
instalar se comprueba unicidad entre equipo, PC, guardería, fusiones y custodia
de Cofradía. Los clones ambiguos (incluida una pareja Ninjask/Shedinja con la misma huella) quedan sin efecto y no admiten instalación.
Se conserva la asociación al mover el ejemplar entre esos lugares. Los
formatos desconocidos y los CRC inválidos no se sobreescriben.

El protocolo nativo de intercambio no transporta esta tabla. La selección y
confirmación de Link y las selecciones comunes de intercambios NPC (equipo/PC) requieren quitar
la runa primero; Spin Trade también la rechaza. La transferencia de runas entre
partidas y la integración con los entrenadores de Nemesis quedan pendientes.

## Verificación

- ASan/UBSan sobre los servicios reales de registro, identidad, inventario,
  confirmación, campo y batalla; únicamente se simulan las fronteras nativas
  del codec Pokémon, mochila y contexto de batalla del test de host.
- Prueba ARM aislada contra la ROM compilada: codec Pokémon cifrado real,
  mochila, ida/vuelta al PC, clones, CRC, sustitución, pasos, los cinco efectos,
  modificador de daño real/preview y exclusión de daño fijo.
- Prueba con cuadros y botones reales: pestaña RUNA, lista, comparación,
  cancelación y sustitución; comprueba el ID equipado después de cancelar y
  confirmar, además de la imagen del tab seleccionado.
- Compilación GBAX dentro de los límites de memoria. La validación de Android
  físico, economía y balance durante una aventura sigue pendiente.

```sh
python3 tools/unholy/enchantments_test.py --sanitize
make GBAX=1 -j4 -O all
python3 tools/unholy/enchantments_arm_test.py --core ../mgba/build-libretro/mgba_libretro.so --ui-output build/enchantments-ui
```
