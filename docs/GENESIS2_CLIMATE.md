# Clima compartido por geografía, terreno y fauna

`G2_ClimateSampleAt(seed, worldX, worldY, &sample)` es una función C99 pura.
No consulta MapID, reloj, estado del juego ni RNG global. Los siete biomas
terrestres son llanura, bosque, jungla, desierto, tundra, humedal y cenizal.
Una muestra contiene temperatura, humedad, elevación climática,
continentalidad y actividad geotérmica, junto con pesos cuya suma es 255.

Los pesos se calculan por distancia a perfiles ambientales y se cuantizan por
restos mayores. Permiten que un compositor mezcle terreno y vegetación y que
la fauna comparta especies en una transición. `G2_ClimateSecondary` selecciona
el segundo peso más fuerte; `G2_ClimateBlend` devuelve su proporción respecto
a los dos mayores, entre 0 y 127.

Los campos de ruido usan smoothstep entero, con periodos de 256 y 64 tiles.
Siete de dieciséis regímenes de semilla favorecen un clima regional; los otros
nueve permiten regiones más variadas. Es posible tener una región dominada
por desierto o tundra sin imponer dónde estaba ese bioma en Emerald.

La elevación de esta muestra es una variable ambiental. No equivale a la
capa de elevación/colisión nativa y no debe inundar ciudades automáticamente.
La geografía decide dónde existen océanos, cuevas y cuerpos de agua; el clima
describe su ambiente. Un mapa solo adopta efectos visuales y fauna cuando el
adaptador de runtime publica el correspondiente mundo preparado.

## Atlas de Hoenn

`tools/genesis/genesis2_georef.py` conserva un atlas por componente conectado.
La versión anterior aislaba todos los mapas del continente al detectar un solo
ciclo inconsistente; ahora las aristas inconsistentes se informan con origen,
destino, coordenadas esperadas/reales y residual. No se modifica ninguna
conexión de gameplay ni se deriva un clima distinto a partir de cada MapID.

En los assets actuales hay 82 mapas exteriores/submarinos y un borde inconsistente:
OldaleTown ↔ Route103, con dos tiles de diferencia vertical. El helper
`seam_corrections` propone desplazar únicamente el muestreo del clima un tile
en cada lado, diluyendo esa corrección en siete tiles. `corrected_point`
documenta esa operación con coordenadas Q8. Para un residual impar se usan
mitades complementarias, evitando un salto por redondear ambos lados igual.

Las correcciones describen una entrada del compositor, no una alteración de
la posición del jugador. Su aplicación efectiva corresponde al adaptador
que importa estos metadatos. No basta con generar el atlas para afirmar que
todo el renderer comparte esas coordenadas.

## Verificación

```
cc -std=c99 -Wall -Wextra -Wconversion -Werror -Iinclude \
  tools/genesis/genesis2_climate_test.c src/genesis2/climate.c \
  -o /tmp/genesis2-climate-test
/tmp/genesis2-climate-test
python3 tools/genesis/genesis2_georef_test.py
```

El test C comprueba 256 semillas, diversidad y climas dominantes de los siete
biomas, determinismo, límites int32, suma de pesos y continuidad entre tiles
con coordenadas negativas y cambios de celda del ruido. La muestra de
continuidad observada tiene una diferencia máxima de 10/255 entre pesos
vecinos. ASan/UBSan también pasa; es una prueba del campo, no de rendimiento
del renderer ni de todas las transiciones Android.

Las rutas oceánicas también forman parte del atlas. Los pares dive/emerge
comparten origen, porque `SetDiveWarp` conserva las coordenadas x/y del jugador.
Los exteriores aislados que tienen warps hacia otra zona exterior conocida
se anclan al promedio de sus entradas. Así Petalburg Woods permanece junto a
Route104; su distinta escala impide hacer coincidir todas las entradas con
una sola traslación. `warp_climate_anchors` expone sus puntos para un adaptador
que necesite una interpolación local adicional.

`include/genesis2/atlas.h` / `src/genesis2/atlas.c` ofrecen la corrección Q8
equivalente en C99, muestreo de clima fraccional e interpolación de cuatro
muestras de una caché. La interpolación conserva la suma255 de los pesos.
El test `genesis2_atlas_test.c` revisa 128 semillas, las dos caras del borde
real, coordenadas negativas y rechazo atómico de metadatos/valores inválidos.

Los tests Python comprueban las ecuaciones de todas las conexiones nativas,
el único borde conflictivo actual, su transición, el desvanecimiento fuera
del tramo compartido, conexiones exactas, superficie/buceo, el anclaje del
bosque y un residual impar sintético.
