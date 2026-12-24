# Mesh Maze (C++)

El juego completo: laberintos en 3D, con pasillos en las seis direcciones. Hay 18 niveles con
tres estrellas cada uno, laberintos al azar con cuatro dificultades y un editor de niveles. Sale de la
[versión web](../README.md), que sigue aparte como prototipo.

Sale en inglés. Para ponerlo en español: «Options» → «Language». Aquí las opciones se nombran en español.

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

### El editor de niveles

«Mis niveles» («My levels») → «Nuevo nivel», o «Editar» en uno que ya exista. Se maneja con ratón y teclado.

En medio está el plano de una planta y, a la derecha, el nivel entero en 3D; `Tab` los cambia de sitio. Se
edita igual en los dos: en el 3D se pincha en el punto de cada celda. Un nivel nuevo tiene tres plantas; con una
sola, el laberinto es 2D.

| Tecla | Herramienta | Botón izquierdo | Botón derecho |
|---|---|---|---|
| `1` | Pasos | arrastrar abre un pasillo; un clic junto a una pared la quita o la pone | arrastrar lo cierra |
| `2` | Subidas | abre el paso a la planta de encima | lo cierra |
| `3` `4` | Inicio y salida | los pone o los arrastra | |
| `5` | Cristales | pone; también arrastrando | quita |
| `6` | Vigilantes | pone, elige o arrastra uno | quita |
| `7` | Puertas | junto a un lado de la celda, o en `▲` `▼`, la puerta; en el medio, su llave | quita |
| `8` | Paredes | de qué son las de esa celda | las deja lisas |

- **Vigilantes**: al elegir uno se ve por dónde anda, y se decide si va al azar, está quieto o hace una ronda.
  Con «De ronda», cada clic añade un punto; vuelve a empezar al acabar.
- **Plantas**: la rueda, `RePág` y `AvPág` o los números de la izquierda. Si se cambia de planta a medio
  arrastrar un pasillo, el pasillo sube o baja.
- **3D**: arrastrar el fondo lo gira y la rueda lo acerca. La planta del plano sale encendida y las demás,
  apagadas.
- **Camino a la salida**: el botón «Salida · a 32 pasos» lo dibuja, pasando por las llaves que hagan falta. Se ve
  de un vistazo si los cristales quedan fuera de él y los vigilantes, en medio.
- **Probar**: `F5` juega el nivel desde el principio y `F6`, desde la celda que señala el ratón. `F5` o `Esc`
  vuelven al editor, que está como se dejó.
- **Fallos**: abajo dice si el nivel se puede terminar y qué sobra o falta. Un clic ahí enseña dónde. Un
  nivel a medias se puede guardar, pero no jugar.
- `Ctrl+Z` y `Ctrl+Y` deshacen y rehacen hasta 200 pasos; `Ctrl+S` guarda.
- «Pasillos al azar» hace un laberinto nuevo sin tocar lo demás: es buen punto de partida.

### Mis niveles

Cada nivel propio es un fichero de texto en `%APPDATA%\Mesh Maze\levels`. La primera vez hay uno de ejemplo.
Para compartir un nivel basta con pasar su fichero; para añadir uno, copiarlo en esa carpeta («Abrir la
carpeta» la enseña). Un laberinto al azar que guste se guarda ahí desde la pausa o al terminarlo.

El fichero está dibujado, planta a planta, y también se puede cambiar con cualquier editor de texto. Va siempre
en inglés, sea cual sea el idioma del juego, para poder compartirlo:

```
mesh-maze 1
name: Two floors
gravity: yes
guard 1: route 3,2,1 1,2,1

floor 1
+---+---+---+
|S   a   ^  |
+   +---+---+
|          *|
+---+---+---+

floor 2
+---+---+---+
|  1        |
+-A-+---+---+
|          E|
+---+---+---+
```

- `S` inicio (*start*), `E` salida (*exit*), `*` cristal, `1` `2` `3` vigilantes.
- `a` `b` `c` son las llaves, y `A` `B` `C`, sus puertas: violeta, naranja y blanca. Una puerta va en el
  hueco de una pared, o en lugar de `^` si está en una trampilla.
- `^`: se puede subir a la planta de encima. Es lo único que se apunta en vertical, y solo en la de abajo.
- Cada celda tiene tres letras de ancho; dentro de ella, el orden da igual.
- Un vigilante va al azar (`random`), quieto (`still`) o de ronda (`route`) por unos puntos: columna, planta y
  fila, desde 1.
- Son opcionales `tip:`, el consejo que sale al empezar; `seed:`, que decide las grietas y los paseos al azar; y
  un bloque `walls 1` por planta, con una letra por celda: `B` ladrillo, `S` piedra, `M` metal, `W` madera,
  `T` azulejo y `.` lisa.
- Mide lo que mida el dibujo: de 2 a 24 celdas de ancho y de fondo y hasta 12 plantas, con 2000 celdas en
  total. Con una sola planta es un laberinto en 2D.

Si algo está mal escrito, el juego dice qué y en qué línea. También avisa si no se puede terminar.

El récord de un nivel propio va con su contenido: si se cambia el nivel, empieza de cero; si solo se cambia
el nombre, no.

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

1. `src/core/level.cpp`: la lista de niveles. Añadir uno es añadir una línea, y su traducción en `language.cpp`.
2. `src/core/blueprint.h`: el plano de un nivel, lo que hay antes de empezar a jugar.
3. `src/core/session.cpp`: qué pasa en una partida.
4. `src/app/app.cpp`: cómo se junta todo en cada fotograma.
5. `src/core/editor.cpp`: qué hace cada herramienta del editor.
6. `src/render/shaders.h`: cómo se pintan las paredes. Es la parte más técnica.

[schema.md](schema.md) dice qué hay en cada fichero.

### Los idiomas

En el código, los textos que ve el jugador se escriben en inglés y dentro de `tr`: `tr("Play")`. La traducción se
añade en `src/core/language.cpp`. Una prueba busca en el código los textos sin traducir y avisa si falta alguno.
Para otro idioma hacen falta otra tabla en ese fichero y su nombre en `kLanguageNames` (`src/app/screens.cpp`).

## Probar el juego sin tocarlo

`mesh_maze.exe --script script.txt` juega solo, sin enseñar la ventana, y guarda capturas. Las órdenes
están en `src/app/script.h`. Un guion no hace ruido ni toca el progreso guardado.

## Detalles que no se ven a simple vista

- El progreso y las opciones se guardan en `%APPDATA%\Mesh Maze\progress.txt`, en texto. Borrarlo
  empieza de cero; los niveles propios están aparte. Con `--data otra/progress.txt`, los dos van a esa carpeta.
  Antes se llamaba `progreso.txt`: al abrir el juego se le cambia el nombre solo.
- La misma semilla da el mismo laberinto que en la versión web. Una prueba lo vigila: si cambia el
  generador, cambian todos los niveles. Con vigilantes o puertas no coincide, porque se abren y se
  cierran pasos.
- La partida avanza a pasos fijos de 1/120 s, así que va igual en cualquier pantalla.
- No hay ficheros de imagen ni de sonido: las texturas y los sonidos se calculan con código al arrancar.
- El texto usa las fuentes de Windows (Segoe UI).
- Solo se ha probado en Windows. Necesita una tarjeta gráfica con OpenGL 3.3.
