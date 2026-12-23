# Estructura

```
mesh-maze/
├── index.html          página: lienzo, barra de controles, panel de victoria
├── src/
│   ├── maze.js         `Maze`: lógica pura, sin DOM ni WebGL
│   ├── walker.js       `Walker`: andar con gravedad, caer, saltar y trepar; lógica pura
│   ├── textures.js     `Textures`: texturas generadas por código, sin DOM ni WebGL
│   ├── renderer.js     `Renderer`: dibujo con WebGL2
│   ├── game.js         `game`: estado, entrada, cámaras y marcador
│   └── style.css
├── cpp/                el juego completo en C++, con su propio README.md y schema.md
└── tests/
    ├── maze.test.js    pruebas con node --test
    ├── walker.test.js
    └── textures.test.js
```

Los scripts se cargan en ese orden y cada uno deja un objeto global.

## Piezas

- **`Maze`**: `generateMaze(size, seed, isLong)` crea un laberinto perfecto (un único camino entre dos
  celdas) y pone la salida en la celda más lejana del inicio. `findPath` da el camino,
  `listWalls` y `listPassages` lo que se dibuja, y `moveBox` mueve un cuerpo sin atravesar paredes.
  `HATCH` es la trampilla de los pasos verticales con gravedad y `listHatchPanels`, el suelo que la
  rodea.
- **`Walker`**: `step(maze, walker, input, seconds)` devuelve el estado siguiente: posición de los
  ojos, velocidad vertical, si trepa y si pisa suelo. `getStand` da un sitio con suelo en cada celda.
- **`Textures`**: `generate(name, size, random)` devuelve dos imágenes RGBA que casan por los bordes:
  `color` (alfa = brillo) y `normal` (relieve). Materiales: `brick`, `stone` y `metal`.
- **`Renderer`**: `create(canvas)` devuelve `setWalls(walls)`, `setTexture(image)` y `draw(scene)`. En malla
  dibuja primero todo el laberinto en rejilla, sin profundidad, y encima las paredes visibles medio
  opacas; en sólido, solo las visibles; en `depth` (DOOM), igual pero con otra luz.
  `getBasis` da los ejes de la cámara.
- **`game`**: bucle de `requestAnimationFrame`, vistas `mesh`, `solid`, `outside` y `depth`, marcos de los
  pasos (solo en malla), pista, estela y victoria. `getKeyDirections` dice a dónde lleva cada tecla y si hay paso;
  lo usan el movimiento exterior y las teclas encendidas de la barra.

## Datos

- Laberinto: `{ size, seed, isLong, links, start, exit }`. `links` lleva 6 bits por celda, uno por dirección
  (+x, -x, +y, -y, +z, -z); la opuesta de `d` es `d ^ 1`. Índice de celda: `x + size * (y + size * z)`.
- El generador está también en `cpp/src/core/maze.cpp`, con los mismos resultados: si cambia uno, cambiar el otro.
- Una celda mide 1; el eje `y` es la vertical.

## Dependencias

Ninguna.
