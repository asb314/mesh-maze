# Mesh Maze

Laberinto cúbico en 3D de verdad: los pasillos van en las seis direcciones y hay que llegar a la
salida, la celda con luz dorada. Se juega desde dentro, con las paredes en malla, sólidas o al
estilo DOOM, o desde fuera, viendo todo el laberinto como una red de nodos y pasillos.

Este es el prototipo web. El juego completo, con niveles, está en [cpp/](cpp/README.md). La idea parte de [3D Maze](https://github.com/chrisraff/3d-maze), de Chris Raff; el
código es propio, no lleva nada suyo.

## Ejecutar

Abrir `index.html` con doble clic. No hay que instalar ni compilar nada, ni hace falta servidor.

Pruebas (Node.js ≥ 20; se han pasado con Node 24), desde esta carpeta:

```
node --test
```

## Cómo se juega

| Tecla | Dentro (malla, sólido, DOOM) | Exterior |
|---|---|---|
| `W` `S` | adelante y atrás, hacia donde miras | alejarse y acercarse, celda a celda |
| `A` `D` | a los lados | izquierda y derecha |
| `Espacio` `Mayús` | subir y bajar | subir y bajar |
| Ratón | clic para capturarlo y mirar; `Esc` lo suelta | arrastrar para girar, rueda para el zoom |
| Flechas | mirar | girar |

- `1` malla · `2` sólido · `3` exterior · `4` DOOM · `Tab` pasa a la siguiente vista.
- La vista DOOM es la sólida con la luz de aquel juego: solo depende de la profundidad y baja a
  escalones. Llega más lejos que en la sólida, para ver cómo se estrecha el pasillo.
- `L` pasillos largos: tramos rectos de más celdas, para que se note la profundidad. Cambia la forma
  del laberinto, así que empieza otro. Se recuerda.
- `G` pone o quita la gravedad (ver abajo). Se recuerda.
- `T` cambia la textura de las vistas sólida y DOOM: ladrillo, piedra, metal o lisa. Se recuerda la elegida.
- Al llegar a la salida, un aviso a pantalla completa da el tiempo y las celdas pisadas. `Intro`
  empieza otro laberinto; «Ver el recorrido» lo enseña desde fuera.
- `H` pista: pinta en amarillo el camino a la salida. `N` laberinto nuevo.
- **Por dónde se puede ir:** en la barra de abajo se encienden las teclas que llevan a algún sitio,
  en blanco si no has cruzado ese paso y en verde si sí. Avisan también de los pasos que quedan
  encima, debajo o detrás. En la malla, además, los pasos de tu celda llevan un marco fino con los
  mismos colores: lo que no tiene marco es pared.
- En el exterior, en blanco, los pasillos que salen de tu celda y, en verde, los recorridos.
- Tamaño de 3 a 12 celdas de lado.
- La dirección guarda tamaño, semilla y pasillos largos (`#size=5&seed=malla&long=1`): copiarla
  repite el laberinto.

## Con gravedad

Se anda por el suelo en vez de volar. Los pasos verticales son trampillas en una esquina de la celda,
con una escalera; alrededor siempre queda suelo para rodearlas.

- `Espacio` sube por la escalera si estás en ella; en otro sitio, salta. `Mayús` baja agarrado.
- Al soltar las teclas te quedas agarrado. Echa a andar para bajarte; si aún estás a media
  trampilla, terminas de subir.
- Si pisas una trampilla sin agarrarte, te caes. No hay daño.
- La vista exterior no cambia: ahí te mueves de celda en celda, sin gravedad.

## Detalles que no se ven a simple vista

- Los `.js` son scripts clásicos, no módulos ES: los módulos no cargan desde `file://`.
- Las texturas las genera `src/textures.js`: desde `file://`, el navegador no deja usar imágenes
  sueltas en WebGL. La primera vez que se usa cada una hay una pausa de medio segundo a un segundo.
- Necesita WebGL2, teclado y ratón. No hay controles táctiles.
- Cambiar `CORRIDOR_BIAS`, `STRAIGHT_BIAS` o el generador cambia el laberinto de cada semilla. Una prueba lo vigila.
