# Génesis 2 — fauna por hábitat

La fauna de un mundo G2 listo usa su geografía generada. Las tablas originales
del número de ruta no deciden qué especies viven allí. Fuera del catálogo G2,
sin mundo compatible o en modo Native se conserva el comportamiento anterior,
incluidas las adiciones de Genesis 1.

## Comunidad y encuentros

`G2_Habitat` contiene semilla, región ecológica, bioma dominante, bioma vecino,
mezcla, progresión geográfica y medio. El runtime proporciona el clima de una
región de 24 casillas, cuantiza la mezcla y conserva su última consulta. Cambiar
de mapa no debe cambiar la comunidad de una misma región espacial.

`G2_FaunaBuild` es C99 puro: no asigna memoria, no utiliza MMIO, no guarda estado
global ni llama al RNG del juego. Construye tablas estables con los mismos
12/5/5/10/3 slots de tierra, agua, rocas, pesca y ocultos que utiliza Emerald.
Los encuentros concretos siguen usando el RNG normal, las probabilidades de
slots, habilidades de atracción, Repel, nivel, naturaleza y creación de Pokémon.

Los pools de llanura, bosque, jungla, desierto, tundra, humedal y ceniza son
curados por hábitat. No son una clasificación automática por tipo elemental:
por ejemplo, la fauna forestal incluye insectos, aves y mamíferos además de
especies Planta. Hay comunidades separadas para agua dulce, mar, agua fría,
profundidades y cuevas; las rocas de desierto y ceniza tienen pools propios.
Wingull puede aparecer sobre el mar, pero no se pesca con caña.

Los slots frecuentes usan candidatos comunes. Los slots menos probables
permiten candidatos infrecuentes o raros. Se prefieren especies distintas;
solo se repiten al agotarse los candidatos válidos de ese hábitat y progreso.
Una transición de biomas admite parte de la comunidad vecina mediante la mezcla
estable. Los pools no incluyen legendarios, singulares, Ultraentes ni la última
evolución de los pseudolegendarios.

La progresión pertenece a la región, no al número actual de medallas del
jugador. La zona inicial mantiene niveles 2–5 aunque se visite después. La
escala geográfica llega a 42–58 en las regiones de nivel 8; las especies
evolucionadas o especialmente fuertes tienen mínimos geográficos propios.
La Caña Vieja conserva un máximo de nivel 15. La disponibilidad de HM, ciudades
y rutas depende del contrato de navegación, no del generador de fauna.

## Integración nativa

`GetWildMonInfoForArea` y `GetWildMonInfoAt` sustituyen el acceso directo a
tablas para el hábitat generado. `At` utiliza coordenadas con `MAP_OFFSET`;
las consultas G2 puras reciben coordenadas interiores. Esto permite que un
estanque nuevo tenga encuentros y pesca incluso si la ruta original no tenía
tabla de agua. Si el agua desaparece, no se recupera su población original.

El adaptador mantiene un pequeño caché nativo por contexto con los cinco
métodos. El contenido participa en guardado de estado y rewind como el resto
de EWRAM; se reconstruye de manera determinista cuando cambia el contexto.
Los lectores del catálogo no gastan RNG ni escriben en la partida.

Consumidores adaptados:

- Encuentros por pasos, Surf, buceo, Dulce Aroma, Golpe Roca y pesca.
- Apariciones automáticas del overworld y segundo Pokémon de combates dobles.
- Gritos ambientales, DexNav y Pokélocator, con pesos y niveles reales.
- Consultas remotas de Pokédex y Match Call.

Una consulta remota usa la comunidad representativa del centro del mapa. No
representa la unión de todas las comunidades de una ruta con varios biomas.
El catálogo de la ubicación actual usa la comunidad local del jugador.
`HEADER_NONE` sigue siendo el sentinel original: no se añade un índice ficticio
a `gWildMonHeaders`. Pokélocator puede representar la comunidad G2 actual sin
tabla nativa y nunca indexa ese sentinel como si fuese un header válido.

En buceo solo se publican tablas acuáticas y ocultos acuáticos; no aparecen
catálogos de hierba ni de Golpe Roca submarinos. Los ocultos acuáticos mantienen
la convención `encounterRate == 1` de DexNav. Las ciudades adaptadas no adquieren
encuentros terrestres nuevos cuando el runtime marca `NO_LAND`.

Los encuentros de guion, errantes y brotes conservan sus reglas especiales.
La numeración de puntos Feebas de la Ruta 119 deja de aplicarse a un mapa G2:
Feebas puede pertenecer a comunidades de agua dulce adecuadas. Su ubicación
especial original tampoco se anuncia en la Pokédex para una Ruta 119 generada.

Cambiar pools o reglas de construcción cambia el mundo: debe acompañarse de
la versión de generador/catálogo correspondiente, sin migrar silenciosamente
la identidad de una partida existente.

## Verificación

```
gcc -std=c99 -O2 -Wall -Wextra -Wconversion -Werror -Iinclude \
    src/genesis2/fauna.c tools/genesis/genesis2_fauna_test.c -o /tmp/genesis-fauna-test
/tmp/genesis-fauna-test
python3 tools/genesis/genesis2_fauna_adapter_test.py
python3 tools/genesis/genesis2_fauna_adapter_test.py --sanitize
```

La prueba pura verifica 161.280 contextos, semillas y órdenes de consulta,
ecotonos, progresión, comunidades saladas/dulces/frías, límites y diversidad.
Contiene expectativas ecológicas independientes de las tablas de producción,
incluidos conjuntos comunes de bosque, tundra y desierto y exclusión de aves
en la pesca marítima. Se ejecuta también con ASan/UBSan.

El harness de adaptación enlaza `wild_encounter.c` y `pokelocator_data.c`
reales. Solo proporciona las fronteras de guardado, posición y consulta de
mundo. Comprueba el fallback nativo exacto, agua nueva en Ruta 101, agua
eliminada, mapas sin header, índices inválidos, resúmenes remotos y suma de
probabilidades por método y caña. También pasa ASan/UBSan. La compilación ARM
verifica los consumidores nativos modificados. Estas pruebas no sustituyen
una partida completa ni mediciones físicas en Android.
