# Mesh Maze (C++)

El juego completo: laberintos cúbicos en 3D, con pasillos en las seis direcciones. Hay 18 niveles con
tres estrellas cada uno, y laberintos al azar con cuatro dificultades. Sale de la
[versión web](../README.md), que sigue aparte como prototipo.

## Jugar

Abrir `build/release/mesh_maze.exe`. La carpeta `release` lleva todas las DLL que necesita.

Hay que llegar a la celda dorada. Cada nivel da tres estrellas: llegar, coger todos los cristales y
tardar menos del tiempo marcado. Se pueden ganar en partidas distintas.

| Teclado | Mando | Qué hace |
|---|---|---|
| `W` `A` `S` `D` | palanca izquierda | moverse hacia donde miras |
| `Espacio` `Mayús` | `A` `B`, o los gatillos | subir y bajar; con gravedad, por las escaleras (fuera de ellas, subir es saltar) |
| Ratón o flechas | palanca derecha | mirar |
| `1` `2` `3` | `X` | paredes en malla, sólidas o al estilo DOOM |
| `Tab` | `LB` | mapa de lo explorado; el tiempo sigue corriendo |
| `H` | `Y` | pista: enseña por dónde seguir 8 segundos y suma 15 al reloj |
| `Esc` | `Start` | pausa |
| `F11` | | pantalla completa |

Las letras del mando son las de Xbox. Vale cualquiera que reconozca SDL; se puede enchufar con el juego
abierto, y si se desenchufa a media partida, se pone en pausa. Los textos del juego dicen teclas o
botones según lo último que se haya tocado.

Desde el nivel 5, el laberinto está partido en zonas, cada una con su pared: ladrillo, piedra, metal, madera
o azulejo. Una zona es un trozo seguido, así que si cambia la pared, has pasado a otra parte. En la malla se
distinguen por el dibujo de las líneas, y en el mapa, por el color de los puntos. Las grietas, las tuberías y
las lámparas, que solo salen en las otras dos vistas, están siempre en los mismos sitios de cada nivel y
sirven de referencia. En los laberintos al azar a tu gusto, la opción es «Pared: Por zonas».

En unos niveles se vuela en todas las direcciones. En otros hay gravedad: se anda, los pasos verticales
son trampillas con escalera y pisar una te hace caer, sin daño.

### Los laberintos al azar

Cada vez sale uno distinto. Se elige la dificultad:

| Dificultad | Tamaño | Qué trae | Lo que se tarda, más o menos |
|---|---|---|---|
| Fácil | 4 o 5 | nada | 1 minuto |
| Media | 5 o 6 | un vigilante o una puerta | 3 minutos |
| Difícil | 7 | dos vigilantes o dos puertas | 7 minutos |
| Extrema | 8 o 9 | tres vigilantes o tres puertas | 11 minutos |

La gravedad y los pasillos largos se echan a suertes. Los tiempos son la mediana de un jugador simulado que
no conoce el laberinto: lo más corto y lo más largo se alejan bastante. Con «A mi gusto» se elige todo a
mano, de tamaño 3 a 12.

Las dificultades están en `src/core/difficulty.cpp`.

### Los vigilantes

Son luces rojas que patrullan los pasillos. Salen en los niveles 13, 14, 15 y 18, y en los
laberintos al azar (de 0 a 3).

- Ven en línea recta, hasta 5 celdas. Al descubrirte se paran un momento y luego te siguen, algo más
  despacio que tú; por las escaleras, a la mitad. Si te pierden de vista dos segundos y medio, vuelven a su
  ronda.
- Si te tocan, vuelves al principio. Conservas los cristales y lo explorado; el reloj no se para. La celda
  de inicio es un refugio: ahí ni te ven ni te atrapan.
- En la vista de malla se ven a través de las paredes. En las otras dos hay que guiarse por su luz y por su
  zumbido, que suena por el lado por el que llegarían.
- Donde hay vigilantes, el laberinto tiene más pasos abiertos, para poder rodearlos.
- Las puertas de color no los paran, pero cerradas les tapan la vista.

Para cambiar su velocidad o su memoria, están al principio de `src/core/guard.cpp`.

### Las llaves y las puertas

Hay puertas violetas, naranjas y blancas, y cada una se abre con la llave de su color. Salen en los niveles
16, 17 y 18, y en los laberintos al azar (de 0 a 3).

- Las llaves se cogen al pasar. Si se tiene la suya, la puerta se abre sola al acercarse y ya no se cierra.
- La llave de una puerta está siempre antes de ella, así que no hay forma de quedarse encerrado.
- Las puertas que hay son justo las del camino a la salida: hay que abrirlas todas.
- Arriba se ve qué llaves se tienen. La tecla que lleva a una puerta cerrada se ve hueca, con el borde de su
  color, y el mapa enseña las llaves y las puertas desde el principio.
- La pista lleva a lo siguiente que hace falta: la llave, su puerta o la salida.
- Si un vigilante te atrapa, conservas las llaves y las puertas siguen abiertas.

Muchas puertas y vigilantes en un laberinto pequeño salen a veces muy difíciles: los pasillos son
estrechos y no siempre hay por dónde rodear.

### El sonido

Conviene jugar con auriculares: el sonido ayuda a orientarse.

- La salida canta. Se oye a unas diez celdas de camino y suena por el lado por el que se llega. Si hay una
  puerta cerrada en medio, calla.
- En los pasillos largos y rectos hay eco y corre algo de aire. En los recodos, no.
- La música va aparte: en Opciones se baja o se quita. Mientras te persiguen baja sola, para que se oiga el
  zumbido del vigilante.

## Compilar

Hace falta [CMake](https://cmake.org) 3.21 o posterior y [MSYS2](https://www.msys2.org) en `C:\msys64`,
con estos paquetes (en su terminal UCRT64):

```
pacman -S mingw-w64-ucrt-x86_64-{gcc,make,sdl3,sdl3-ttf}
```

Desde esta carpeta, en cualquier terminal:

```
cmake --preset release
cmake --build --preset release
ctest --preset release
```

Para depurar, lo mismo con `debug`.

## Por dónde empezar a leer el código

1. `src/core/level.cpp`: la lista de niveles. Añadir uno es añadir una línea.
2. `src/core/session.cpp`: qué pasa en una partida.
3. `src/app/app.cpp`: cómo se junta todo en cada fotograma.
4. `src/render/shaders.h`: cómo se pintan las paredes. Es la parte más técnica.

[schema.md](schema.md) dice qué hay en cada fichero.

## Probar el juego sin tocarlo

`mesh_maze.exe --script guion.txt` juega solo, sin enseñar la ventana, y guarda capturas. Las órdenes
están en `src/app/script.h`. Un guion no hace ruido ni toca el progreso guardado.

## Detalles que no se ven a simple vista

- El progreso y las opciones se guardan en `%APPDATA%\Mesh Maze\progreso.txt`, en texto. Borrarlo
  empieza de cero.
- La misma semilla da el mismo laberinto que en la versión web. Una prueba lo vigila: si cambia el
  generador, cambian todos los niveles. Con vigilantes o puertas no coincide, porque se abren y se
  cierran pasos.
- La partida avanza a pasos fijos de 1/120 s, así que va igual en cualquier pantalla.
- No hay ficheros de imagen ni de sonido: las texturas y los sonidos se calculan con código al arrancar.
- El texto usa las fuentes de Windows (Segoe UI).
- Solo se ha probado en Windows. Necesita una tarjeta gráfica con OpenGL 3.3.
