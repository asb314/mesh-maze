# Estructura

```
cpp/
├── CMakeLists.txt      las partes, en orden: cada carpeta de `src/` tiene el suyo, con una biblioteca o un programa
├── CMakePresets.json   configuraciones `debug` y `release`
├── assets/             los iconos de los dos programas y, en `sprites/`, los dibujos de las criaturas, las armas y los barriles (de Freedoom) y, en `sounds/`, las grabaciones: las voces (sintéticas), los gritos, los disparos, las puertas y los ascensores (de Freedoom) y lo que se rompe (de rubberduck)
├── cmake/              cómo se hace una biblioteca o un programa (`parts.cmake`), la carpeta de niveles que va con el juego (`levels.cmake`) y el ZIP para compartirlo (`package.cmake`); copia las DLL junto al exe y mete los dibujos dentro
├── tools/              `make_sprites.py` y `make_sounds.py`: preparan `assets/sprites` y `assets/sounds` a partir de Freedoom y de las voces de Piper; `export_levels.cpp` escribe los laberintos de la campaña en ficheros y hace los paquetes de `packs`, al compilar; `play_level.cpp` prueba un laberinto con el jugador simulado (`mesh_maze_play`), y `take_photos.py` hace las fotos del README
├── docs/photos/        las fotos del README
├── levels/             lo que va en la carpeta `levels` del juego, con esos ficheros: su README.txt y, en `extra/`, los niveles de regalo
├── packs/              los paquetes que vienen con el juego, uno por carpeta: sus laberintos y `pack.txt`. `hotel-of-the-dead/` es la campaña del hotel
├── package/            lo que va en el ZIP para compartir el juego: su README.txt
├── src/
│   ├── core/           las reglas del juego, los niveles y sus ficheros; sin ventana, gráficos ni sonido
│   ├── net/            jugar hasta cuatro personas en red; sin ventana ni menús
│   ├── base/           lo de cualquier programa con ventana: abrirla, el bucle principal, dibujar en 2D, menús, guiones y ficheros. No sabe de laberintos
│   ├── render/         el laberinto en 3D: las formas y los dibujos, y pintarlo con OpenGL
│   ├── audio/          calcular los sonidos y la música, y tocarlos
│   ├── video/          escribir un vídeo MP4
│   ├── view/           cómo se ve un laberinto, por dentro, desde fuera y en un plano; lo comparten el juego y el editor
│   ├── editor/         el editor de niveles: un programa aparte
│   ├── game/           el juego: menús, partida, marcador y mando
│   └── windows/        lo que solo hay en Windows: usar sus servicios por COM (`com.h`)
├── tests/              pruebas de core/, de la red (con una de mentira y con la de verdad, sin salir del ordenador), de los objetos y de las figuras, con un jugador automático (`bot.h`)
└── third_party/        doctest (pruebas) y la licencia de ENet
```

Cada carpeta de `src/` es una biblioteca, o dos: lo que se puede probar sin ventana va aparte de lo que la necesita.

| Carpeta | Bibliotecas | Conoce a |
|---|---|---|
| `core` | `mesh_maze_core` | nadie |
| `net` | `mesh_maze_net` | `core` |
| `base` | `mesh_maze_base` | nadie: vale tal cual para otro juego |
| `render` | `mesh_maze_shapes`, sin ventana, y `mesh_maze_render` | `core`; la segunda, también a `base` |
| `audio` | `mesh_maze_synth`, sin altavoces, y `mesh_maze_audio` | `core` |
| `video` | `mesh_maze_video_file`, sin ventana, y `mesh_maze_video` | nadie; la segunda, a `render` |
| `view` | `mesh_maze_view` | `core`, `base` y `render` |
| `editor` | `mesh_maze_editing`, sin ventana, y el programa `mesh_maze_editor` | `core`; el programa, también a `view` y `audio` |
| `game` | el programa `mesh_maze` | todas menos `editor` |

Un `#include` se escribe siempre desde `src/` (`"core/maze.h"`), y así se ve de qué parte es cada cosa. Con `-DMESH_MAZE_BUILD_APP=OFF` se compila
solo lo que no necesita ventana, y las pruebas, sin SDL.

## core: las reglas

| Fichero | Qué hay |
|---|---|
| `vec3.h` | puntos (`Vec3`), celdas (`Cell`) y sus cuentas |
| `look.h` | hacia dónde se mira (`Look`) y los ejes que salen de ahí (`Basis`) |
| `random.h` | `Random`: números al azar a partir de una semilla |
| `maze.h` | `Maze`: crear el laberinto, buscar caminos, listar paredes y chocar con ellas |
| `movement.h` | un instante de movimiento, volando (`stepFlight`) o andando (`stepWalk`) |
| `traveler.h` | `Traveler`: quien se mueve solo de celda en celda, y en qué postura va; lo usan vigilantes, arañas pequeñas y personajes. Se para delante de una prensa (`Maze::perils`), y si cierran el paso que iba a coger, busca otro. `setClimb` dice lo deprisa que sube y baja |
| `guard.h` | `Guard`: un vigilante de cualquiera de las clases de `GuardKind` (normal, araña grande, tirador, cazador, jefe, espectro, volador, perseguidor o zombi), con su ronda, lo que ve y oye, cómo persigue, cómo se pelea con otro (`duel`) y los tiros que aguanta |
| `guard_traits.h` | las clases de vigilante (`GuardKind`) y cómo es cada uno (`GuardTraits`): si es astuto, cómo ve a oscuras, lo que aguanta y lo que corre. `Usual` es lo de su clase; en el editor se cambia uno a uno. En qué dificultades está es `Presence`, de `skill.h` |
| `missile.h` | `Missile`: algo que vuela y revienta: la bola de fuego de un tirador o de un jefe, o el plasma, los cohetes, el puñal y lo demás que lanza el jugador. Los mueve `Session::stepMissiles` |
| `throwable.h` | `Throwable`: lo que se recoge para lanzarlo (botellas, granadas y bombas de humo), y cómo vuela, rebota y rueda lo que va en arco (`stepLob`) |
| `smoke.h` | `SmokeCloud`: el humo de una bomba: qué celdas llena (`listSmokeCells`), cuánto dura y lo espeso que es en cada momento |
| `weapon.h` | `Weapon`: las armas y sus números, lo que se encuentra por el suelo (`ItemPlan`) y hasta dónde llega una bala (`traceShot`) |
| `spiderling.h` | `Spiderling`: una araña pequeña: cómo sigue a su madre, se sube al jugador y huye de la linterna |
| `character.h` | `Character`: un explorador, un robot o un bicho: por dónde pasea, cómo se aparta y, si es un bicho, a dónde huye |
| `door.h` | `Door`: una puerta sin llave o la tapa de una trampilla, y cómo se reparten solas (`placeDoors`) |
| `search.h` | los vigilantes astutos: dónde buscan al jugador cuando lo pierden (`pickSpots`) y hasta dónde se oye que lo han visto |
| `secret.h` | `Secret`: una puerta secreta durante la partida, y cómo se reparten solas (`placeSecrets`) |
| `ambush.h` | Las emboscadas: qué abre cada una (`triggerOf`) y cómo se reparten solas, con su vigilante (`placeAmbushes`) |
| `barrel.h` | `Barrel`: un barril que explota durante la partida, a qué celdas llega (`listBlastCells`), en qué esquina se pone (`standInCorner`, que también usan las palancas), y cómo se reparten solos, con la pared agrietada que tiran (`placeBarrels`) |
| `cell_height.h` | la altura de cada celda, entre su suelo y su techo: dónde puede bajar el techo (`fitsDrop`, `setDrop`), qué cabe y por dónde se pasa (`fitsHeights`, `hasOpenWays`), cómo se arregla lo que no puede ser (`settleHeights`), cómo se reparte al azar (`placeHeights`) y lo que se dibuja (`listDropPanels`) |
| `raised_floor.h` | los suelos elevados, de uno a tres escalones: dónde caben (`fitsRaise`), cómo se ponen (`setRaise`) y lo que se dibuja (`listRaisePanels`) |
| `ceiling_shape.h` | los techos con vigas, arcos o bóveda (`Blueprint::ceilings`), que solo adornan: dónde caben (`fitsCeilingShape`) y, en `CeilingPlan`, hacia dónde cruzan, dónde va cada arco (`listArches`) y qué altura tienen en cada punto |
| `bent_wall.h` | las paredes torcidas (`Maze::bends`): a dónde puede ir cada esquina de la cuadrícula (`fitsBend`), y cómo se redondea una sala (`roundRoom`), se endereza un zigzag (`alignCorners`) o se tuercen al azar (`bendWalls`). También, dónde queda cada pared (`Maze::lineOf`) y en qué celda se está (`Maze::placeOf`) |
| `low_wall.h` | los muros bajos: dónde caben (`fitsLowWall`: basta con que se pueda estar a un lado, porque al otro puede haber un mueble) y si tapan a quien se agacha detrás (`isBehindLowWall`) |
| `window.h` | `Window`: una ventana durante la partida, qué cielo se ve por ella (`skyOf`), dónde caben y cómo se reparten solas (`placeWindows`) |
| `trap.h` | `Trap` y `Volley`: un lanzaclavos durante la partida y una salva suya, por dónde pasa (`listTrapLine`), dónde caben y cómo se reparten solos (`placeTraps`). Los mueve `Session::stepTraps` |
| `crusher.h` | `Crusher`: una prensa durante la partida (`height`, `secondsLeft`), dónde cabe y cómo se reparten solas (`placeCrushers`). Las mueve `Session::stepCrushers` |
| `hoist.h` | `Hoist`: un montacargas durante la partida (`stepHoist` lo mueve, con quienes lleva encima), el hueco de cada uno en un plano (`listShafts`), dónde cabe (`fitsShaft`) y cómo se reparten solos (`placeHoists`) |
| `hall.h` | Las salas altas, de varias plantas: qué celdas pueden ser su parte alta (`fitsHall`), cómo se marcan en `Maze::halls` (`setHall`) y por dónde las cruzan los voladores (`openHalls`) |
| `raft.h` | `Raft`: una plataforma que va y viene sobre fuego o por un estanque (`centerAt` dice dónde está en cada momento), por qué celdas pasa la de un plano (`listRow`), dónde cabe (`fitsRaft`, `findRun`), cuánto hace esperar (`waitAlong`) y cómo se reparten solas (`placeRafts`) |
| `low_passage.h` | Los pasadizos bajos: dónde caben (`fitsLow`), cómo se apuntan en un laberinto (`markLows`), qué se dibuja (`listLowPanels`) y cómo se reparten solos (`placeLows`) |
| `cable.h` | `Cable`: un cable roto durante la partida: cuánto chisporrotea (`sparkAt`), cuándo da la descarga y a qué celdas llega; dónde cabe (`fitsCable`) y cómo se reparten solos (`placeCables`). Los mueve `Session::stepCables` |
| `security_camera.h` | `SecurityCamera`: una cámara de seguridad durante la partida: a qué pasillo mira, cuándo avisa y cuándo da la alarma; dónde cabe (`fitsCamera`) y cómo se reparten solas (`placeCameras`). `Session::stepCameras` le dice si ve al jugador |
| `spot.h` | `Spot`: lo que se señala en un plano, una celda o uno de sus lados, y `BlockArea`, un rectángulo de una planta. Los usan el editor y quien dibuja el plano |
| `teleport.h` | los teletransportes: cómo unen dos celdas de un laberinto (`openTeleports`), dónde caben y cómo se reparten solos (`placeTeleports`) |
| `fog.h` | la niebla: si la hay entre dos celdas (`isFogBetween`), lo espesa que es en cada una para dibujarla y cómo se reparte sola (`placeFog`) |
| `gas.h` | el gas tóxico: cuánto se aguanta, lo que se tarda en ponerse la careta, si se lleva desde el principio (`startsWithMask`) y cómo se reparten solas las nubes y la careta (`placeGas`) |
| `water.h` | el agua: cuánto dura el aire, lo que frenan los estanques y a dónde llega su ruido, lo que se aguanta en la tóxica, dónde cabe cada una (`fitsWater`), por dónde se saldría (`findSpill`), los caminos que quitan de en medio los vigilantes (`closeWater`) y cómo se reparten solos los rincones inundados (`placeWater`), sus corrientes (`placeCurrents`) y los estanques (`placePonds`). `pushAt`: hacia dónde empuja la corriente |
| `fountain.h` | las fuentes: de qué pared cuelga cada una (`wallOfFountain`) y cómo se reparten solas (`placeFountains`) |
| `follower.h` | `Follower`: un `Traveler` que va detrás de otro y se aparta para dejar pasar; lo usan el amigo y las personas rescatadas |
| `friend.h` | `Friend`: el amigo que acompaña al jugador: cuándo lo sigue, cuándo dispara, y dónde se pone solo (`placeFriend`) |
| `survivor.h` | `Survivor`: una persona atrapada: espera, sigue al jugador o, si un vigilante la toca, se queda asustada. Y cómo se reparten solas (`placeSurvivors`) |
| `bystander.h` | `Bystander`: una persona inocente: se esconde agachada en un rincón y, si un vigilante la descubre, huye a donde más tarde en llegar. Y cómo se esconden solas (`placeBystanders`) |
| `talk.h` | `Talk`: qué dicen el amigo, los exploradores, las personas atrapadas y las inocentes, y cuándo. Mira la partida desde fuera |
| `cry.h` | `CryListener`: qué monstruo grita y por dónde se le oye; también mira desde fuera |
| `thing_sound.h` | `ThingListener`: lo mismo con las puertas, los ascensores, las paredes que se mueven, los lanzaclavos, las prensas, los golpes, lo que se rompe (también las cámaras) y lo que explota |
| `caption.h` | lo que suena, escrito: cómo se llama cada sonido (`captionOf`), cuáles hay en la pantalla (`CaptionBoard`) y hacia dónde va su flecha (`bearingOf`) |
| `lift.h` | `Lift`: un ascensor durante la partida, cómo lleva a quien va encima (`stepLift`), dónde caben y cómo se reparten solos (`placeLifts`) |
| `escape.h` | la huida con el ídolo: cuánto tiempo se da y dónde se pone (`placeIdol`). La cuenta atrás la lleva `Session::stepEscape` |
| `power.h` | `Power`: los poderes que duran un rato, cuánto duran y cómo se reparten solos (`placePowers`); y lo que ayuda a aguantar (botiquín, corazón extra, armadura, traje y fuerza): cómo se reparte (`placeSupplies`), dónde van las botellas (`placeBottles`), las granadas y las bombas de humo (`placeGrenades`) y qué guardan las cajas y las vasijas (`surpriseIn`) |
| `fire.h` | el suelo que quema: cuánto se aguanta, dónde cabe y cómo se reparte solo (`placeFires`) |
| `lock.h` | `Lock`: una puerta de color y su llave o su palanca, dónde se ponen, cuánto está abierta la que tiene tiempo (`setTimer`), desde dónde se le da a la que es una diana (`listAims`), por dónde conviene pasar antes de nadar (`pool`), qué hace falta abrir y el camino entero a la salida |
| `cheats.h` | `Cheats`: qué trucos están puestos, y los códigos que los ponen |
| `language.h` | `tr`: los textos del juego en el idioma elegido, y sus traducciones |
| `level.h` | `Level`, la receta de un nivel, y la lista de los del juego. También `Material`, de qué son las paredes: seis son de habitación (`isRoom`) y por fuera se ven de ladrillo (`facadeOf`). Los ocultos (`hiddenBehind`) van al final, y `levelAfter` dice cuál sigue a cada uno. `exposedFrom` marca los que no se pueden pasar sin ser visto. Cada elemento es un laberinto; en el juego van en niveles de diez (`kMazesPerChapter`, `chapterOf`), y `numberOf` les da el nombre: `N3L06` |
| `handmade_levels.h` | los dibujos de los niveles hechos a mano, cada uno con su idea explicada en el `.cpp` |
| `blueprint.h` | `Blueprint`: el plano de un nivel, con todo en su sitio. Sale de una receta, de un fichero o del editor. `planToPlay` le quita los vigilantes si se juega de paseo |
| `cell_layers.h` | lo que un plano guarda para cada celda (paredes, luz, agua, música...), en una tabla: vaciarlo, copiarlo y compararlo |
| `blueprint_text.h` | el plano como texto dibujado: escribirlo y leerlo. Los dibujos de una letra por celda salen de otra tabla, `kLetterGrids` |
| `level_code.h` | un nivel en una línea de letras, para mandarlo en un mensaje: el texto del plano, comprimido. Lee también el de un fichero, y dice por qué no se entiende lo que llega |
| `level_pack.h` | `LevelPack`, un paquete: título, quién lo ha hecho y varios laberintos en orden. Se guarda como un ZIP normal, con un fichero de texto por laberinto; al leerlo se comprueban todos (`readPack`). Hasta cuál se puede jugar lo dice `Progress::lastOpenOf` |
| `zip_file.h` | leer y escribir un ZIP en memoria (`readZip`, `writeZip`), con límites, porque lo que se lee puede venir de cualquiera |
| `blueprint_check.h` | revisa un plano: si se puede terminar, qué sobra o falta y, si basta con quitar algo, cómo se quita |
| `difficulty.h` | `Difficulty` y `createRandomLevel`: inventa un laberinto al azar de una dificultad. `createDescentLevel`: el de un piso de un descenso |
| `skill.h` | `Skill`: las cuatro dificultades de la campaña y de los niveles propios, y qué cambia en cada una (`traitsOf`): lo que ven, corren y oyen los vigilantes, lo que tardan en reaccionar y en olvidar, y si apuntan adonde se va. `Presence`: en cuáles está cada vigilante; los demás los quita `planToPlay`. La lleva el plano (`Blueprint::skill`) |
| `daily.h` | el laberinto del día: la fecha como texto, qué dificultad toca (`difficultyOf`) y su receta (`createDailyLevel`) |
| `ghost.h` | `GhostTrack`: el recorrido de una partida, diez puntos por segundo, para verlo después como un fantasma |
| `recording.h` | `Recording`: una partida grabada, con su laberinto y todas las órdenes (`Order`) que se le dieron al jugador; `giveOrder` las cumple y `Playback` las repite. Todo lo que hace quien juega pasa por ahí, también «Volver al inicio» (`Session::returnToStart`) |
| `pilot.h` | los trucos que enseñan el camino: `steer`, hacia dónde va en cada momento el vuelo guiado (`Session::glide`), y `pointAlong`, hacia dónde señala la flecha (`Scene::addArrow`) |
| `decor.h` | de qué es cada pared: las zonas (`paintCells`) y las grietas y tuberías (`dressPanels`) |
| `outdoors.h` | las zonas al aire libre: de qué clase es cada celda (`spacesOf`), por qué lados hay aire (`listAirs`), qué fachadas y tejados se dibujan (`listOutdoorWalls`) dónde hay vallas y almenas (`listRailings`), de qué es un balcón o un puente (`materialUnder`) y a qué altura siguen el campo y el mar más allá (`groundOutside`) |
| `prop.h` | `Prop`: los objetos (barriles, plantas, cuadros, muebles...), dónde caben (`fitsProp`), cuáles llenan su celda (`fillsCell`) u ocupan el lugar de un muro bajo (`replacesLowWall`), cómo giran las rayas del suelo (`turnMarking`), cuáles van por fuera de una pared (`isOutward`), qué árbol toca en cada paisaje (`treeFor`) y cómo se reparten solos: los sueltos (`placeProps`) y lámparas, apliques, alcantarillas y desagües (`placeFixtures`), y espejos y charcos (`placeReflections`), qué lámparas quedan flojas (`loosenLamps`), y encenderlas o apagarlas en un sitio (`switchLamps`) |
| `light.h` | `Light`: cuánta luz hay en cada celda, cómo llega a las paredes (`lightPanels`), a qué ritmo fallan las lámparas (`flickerAt`), cómo parpadean las flojas (`loosePowerAt`) y desde dónde se ve al jugador (`sightAt`) |
| `discovery.h` | `Discovery`: lo que el jugador ha descubierto, pisándolo o viéndolo; es lo que sale en el mapa. También si se ve un punto desde otro (`isInSight`), o algo de una persona (`isPersonInSight`) |
| `player.h` | `Player`: lo que es de quien juega: dónde está, cómo se mueve, cómo se encuentra (corazones, calor, aire, poderes) y lo que lleva; y `Downfall`, dónde ha caído por última vez y si ha reventado, que es solo para verlo (`addDownfalls`, en `scene_builder.cpp`) |
| `trig.h` | seno, coseno y arco tangente propios: dan lo mismo en cualquier ordenador, y por eso las reglas del juego no usan los de `<cmath>` |
| `game_event.h` | `GameEvent`: lo que acaba de pasar, para que la app lo haga sonar o lo cuente; y cuáles son heridas (`isWound`) o la muerte de alguien (`isDowning`) |
| `rumble.h` | `Rumble`: cuánto vibra el mando con cada cosa que pasa (`rumbleOf`) y con cada explosión, según lo cerca que esté (`rumbleOfBlast`) |
| `photo_camera.h` | `PhotoCamera`: la cámara del modo foto: vuela sin atravesar paredes ni alejarse más de la cuenta, y acerca lo que se ve |
| `stair.h` | Las escaleras de peldaños y las rampas: dónde caben (`fitsStair`), cómo se marcan en `Maze::stairs` con sus pasos (`buildStair`), cómo se cambia una por otra (`remakeStair`) y los paneles con los que se dibujan (`listStairPanels`) |
| `session.h` | `Session`: una partida, con un `Player` por persona y lo que es del laberinto: cristales, llaves, puertas, secretos, ventanas, vigilantes, arañas, personajes, barriles, reloj, pista, estrellas y medallas (`challenges`, los retos que hay; `medals`, los que no ha perdido) |
| `versus.h` | cómo juegan varias personas (`PartyMode`), las reglas que elige quien crea la partida (`PartyRules`, que también lleva el fuego amigo y las oleadas), las caídas (`Fall`) y lo que tarda en volver cada cosa (`secondsToReturn`) |
| `horde.h` | aguantar oleadas: quiénes vienen en cada una (`listWave`), cuántos a la vez, qué puntos dan y cómo se prepara la arena (`planOfHorde`). En `horde.cpp` está también lo que hace la `Session` |
| `descent.h` | el descenso: lo que pasa de un piso al siguiente (`Kit`, que va en `PartyRules`), los puntos de cada uno (`pointsOfFloor`), las mejoras entre las que se elige (`Offer`, `listOffers`, `accept`) y el que está a medias (`Descent`, en el progreso) |
| `arena.h` | los laberintos para jugar todos contra todos y para aguantar oleadas: los hechos a mano (`listArenas`), al azar (`createRandomArena`) o a partir de cualquier nivel (`arenaOf`), y dónde se puede aparecer (`listSpots`) |
| `arena_drawings.h` | los planos de las arenas hechas a mano, en el formato de los ficheros de nivel |
| `soundscape.h` | lo que suena en un nivel porque lo ha puesto quien lo ha hecho: los estilos de música (`MusicStyle`), la que pide cada sitio (`Tune`), las clases de sonido (`Noise`) y los que están en una celda (`SoundPlan`) |
| `chalk.h` | las marcas de tiza (`ChalkMark`): dónde queda la que se hace al mirar así (`aimChalk`), cómo cambia al insistir (`putChalk`) y si sigue ahí su pared (`hasWallFor`) |
| `sign.h` | los carteles que se leen al ponerse delante (`SignPlan`): dónde caben (`fitsSign`) y cuál se está leyendo (`findSignAhead`) |
| `trigger.h` | los disparadores: cuándo salta cada uno (`Cause`), qué pasa (`Effect`), dónde (`TriggerPlan`) y cómo va en la partida (`Trigger`). Los hacen saltar `fire` y `stepTriggers`, de `Session`. También las paredes que se cierran con uno (`Shutter`), que mueve `moveShutters`, y las celdas a las que les cambia la luz (`listRelit`), que cambia `switchLights` |
| `flood.h` | el agua que sube o que baja con un disparador: a qué celdas llega (`listFlood`), cuáles se vacían (`listDrain`), cuánto ha subido o bajado en cada planta (`riseAt`) y si ya hay que nadar (`waterAfter`). La lleva `stepFloods`, de `Session`, que guarda en `now()` el plano con el agua de ese momento |
| `hearing.h` | con qué fuerza llegan a cada oído los vigilantes, la salida, el suelo que quema, el agua tóxica, el gas, las fuentes, las lámparas, los cables rotos y los sonidos del nivel (`hearNoises`), por dónde vienen (`Hearing::way`) y cuánto eco hay |
| `score.h` | los puntos de una partida (`pointsOf`) y `ScoreTable`: los diez mejores de cada laberinto, con su nombre |
| `controls.h` | con qué tecla y con qué botón del mando se hace cada cosa (`Action`): las de siempre, las elegidas, y las fijas que también valen mientras no se elijan para otra cosa. Cada una se llama como en SDL (`Left Shift`, `Mouse left`, `Pad a`) |
| `letters.h` | lo que se escribe con el teclado: limpiar un nombre (`cleanName`) y borrar la última letra |
| `progress.h` | `Progress`: lo que se guarda entre partidas. Las estrellas, las medallas y los tiempos de la campaña, por dificultad (`recordIdOf`), y qué niveles ocultos se han encontrado (`isListed`). También los ajustes (`Settings`), con el tamaño del texto (`TextSize`) y cómo es el punto de mira (`SightSize`, `SightColor`), y la calidad de los gráficos (`Quality`), que cambia varios de una vez |

## net: jugar en red

| Fichero | Qué hay |
|---|---|
| `lockstep.h` | `Lockstep`: juega la misma partida en todos los ordenadores mandando solo lo que hace cada persona. La 0, que ha creado la partida, habla con todas, les pasa lo de las demás, decide el margen (`tune`) y dice quién se ha ido (`drop`); las otras solo hablan con ella. También lleva el ritmo y el resumen con el que se comparan. No sabe de conexiones: da y toma bytes |
| `company.h` | `Company`: hasta cuatro personas juntas (`kMostPlayers`), desde que una crea la partida hasta que se va; saluda a las que se unen, les dice quiénes están, reparte los laberintos y lleva su `Lockstep`. Quien entra a mitad de un laberinto espera al siguiente. También lleva los niveles que ofrece cada persona (`offer`, `offers`) |
| `connection.h` | `Connection`: la conexión con uno o con varios ordenadores, con ENet: lo que tiene que llegar seguro y lo que va sin garantía, y por qué se corta (`Farewell`) |
| `finder.h` | encontrar partidas en la red: `Finder` pregunta a todos los ordenadores y `Beacon` contesta |
| `network_test.h` | `NetworkTest`: probar la red antes de jugar. Los ordenadores que lo abren se buscan y miden cuánto tardan sus mensajes, en un hilo aparte; `rateNetwork` dice qué tal irá |
| `firewall.h` | `checkFirewall`: si el cortafuegos de Windows deja entrar al juego. Solo mira |
| `datagram.h` | `DatagramSocket`: paquetes UDP sueltos, para `finder.cpp` y `network_test.cpp`; solo para los `.cpp` de esta carpeta |
| `bytes.h` | escribir y leer los paquetes, con los números en los menos bytes posibles; lo que llega mal no se lee nunca de más |
| `enet_library.h` | enciende y apaga ENet, y hace que el editor no herede los puertos del juego (`keepPrivate`); solo para los `.cpp` de esta carpeta |

## base: lo de cualquier programa

| Fichero | Qué hay |
|---|---|
| `program.h` | `Program`: un programa con ventana, lo que hace con lo que se pulsa y lo que dibuja; y `runProgram`, que abre la ventana y lleva el bucle principal o, para probar, un guion |
| `canvas.h` | `Canvas`: rectángulos, puntas de flecha y texto en 2D, para menús y marcador. Con `setZoom` se ve todo más grande, y la pantalla mide menos (`width`, `height`) |
| `canvas_shaders.h` | sus programas de la tarjeta gráfica |
| `menu.h` | `Menu`: lista de opciones con teclado y ratón, con la letra tan grande como se pida y quepa |
| `theme.h` | los colores de los menús |
| `gl.h` | carga de OpenGL, `ShaderProgram`, `VertexList` y `OffscreenCanvas`, para dibujar fuera de la ventana |
| `window_frame.h` | `WindowFrame`: el trozo de la ventana en el que se dibuja, y pasar de un punto suyo a las unidades de `Canvas` |
| `window_size.h` | cuánto mide la ventana, cuánto puede medir y cambiarlo |
| `child_program.h` | `ChildProgram`: abrir otro programa de la misma carpeta |
| `text_file.h` | leer y guardar ficheros, casi siempre de texto, y lo que comparten esas dos carpetas |
| `script.h` | `Script`: manejar un programa con un guion, para probarlo. Su mando de mentira escribe lo que vibra |

## render: el laberinto en 3D

| Fichero | Qué hay |
|---|---|
| `camera.h` | `Camera`: desde dónde se mira y cuánto se inclina, y en qué punto de la pantalla cae cada cosa (`viewProjectionOf`); `clipAt` corta lo que se dibuja por un plano, para los reflejos y la maqueta; `Cut`, por dónde se corta esta |
| `reflection.h` | los reflejos: dónde está cada espejo y cada charco (`Mirror`), la cámara al otro lado (`reflectedViewProjection`) y cuáles se dibujan (`listReflections`) |
| `shaders.h` | los programas de la tarjeta gráfica (GLSL) |
| `renderer.h` | `Scene`, lo que hay que dibujar, y `Renderer`, que lo dibuja en 3D: primero en una imagen aparte, según `DrawQuality`, y luego en la ventana |
| `bloom.h` | `Bloom`, el resplandor de lo que más brilla: lo muy claro de la vista, emborronado, para sumarlo encima |
| `texture_maker.h` | ladrillo, piedra, metal, madera, azulejo, sillares de castillo, hierba, seto, maíz, hojas de selva, hielo y el casco de una nave, pintados con código. Cada dibujo es un `Pattern`, y `patternOf` dice cuál lleva cada pared, suelo o techo, según el paisaje |
| `room_textures.h` | los dibujos de las paredes, los suelos y los techos de habitación: papel pintado, moqueta, mármol, azulejo de cocina y de piscina, hormigón, parqué... |
| `surface.h` | lo que comparten los que pintan texturas: cómo es un material en cada punto (`Surface`) y los ruidos que le dan aspecto natural |
| `room_props.h` | la forma de los muebles, de las lámparas y de los apliques de un hotel. Los pone `prop_maker` |
| `prop_maker.h` | la forma de cada objeto, de cada fuente y del marco de cada ventana (en el espacio, `addPorthole`), con triángulos (`buildProps`) |
| `ceiling_maker.h` | los triángulos de los techos con forma: vigas, arcos y nervios, con los objetos (`addCeilings`), y las bóvedas, aparte (`buildVaults`) |
| `outdoor_props.h` | lo mismo para el campo, las casas y los castillos: vallas, almenas, barandillas, tejados, setos, hierba, árboles, arbustos, lápidas, paja, estandartes, armaduras, antorchas y lámparas de velas; muelles, murallas en ruinas, maíz, palmeras, nieve, estatuas, muñecos de nieve, mástiles, proas y el eje del molino; en el espacio, peñas, pasamanos, y las antenas y los paneles solares de una estación (`addStationGear`); y los árboles y rocas de más allá de la valla (`addScenery`) |
| `relief.h` | el volumen de los dibujos (`makeRelief`): cuánto se hincha cada parte y hacia dónde mira cada punto. Con él, el sombreador de figuras les da luz y sombra, y los gira entre un dibujo y el siguiente |
| `figure.h` | los vigilantes, las arañas, los personajes, las armas, los barriles y las chispas: qué hoja de dibujos usa cada uno, y qué dibujo toca y dónde se pone (`placeBoard`), y cuáles tienen volumen (`isRound`) |
| `picture.h` | `Picture`: leer un PNG, escribirlo y agrandarlo sin que se noten los píxeles |
| `image_loader.h` | `ImageLoader`: prepara todas las imágenes, cada una en un hilo. `main` lo crea antes que la ventana, y así se arranca antes |
| `sprite_files.h` | los PNG de `assets/sprites`, que van dentro del programa |
| `shape.h` | `Shape`: cajas, bolas y figuras de torno con triángulos, para los objetos |
| `sign_maker.h` | `addSign`: un cartel de madera, una nota o una placa, con una raya por palabra |

## audio: sonidos y música

| Fichero | Qué hay |
|---|---|
| `sound_player.h` | `SoundPlayer`: calcula los sonidos y los toca, con su eco, y el ambiente en estéreo; también toca las grabaciones. Para un vídeo, en vez de ir a los altavoces, lo que suena se le pide (`detach`, `render`) |
| `sound_files.h` | los WAV de `assets/sounds`, que van dentro del programa, como los PNG (`cmake/embed_files.cmake`) |
| `music.h` | `Music`: la música de fondo del estilo elegido, su volumen y el paso de una canción a otra |
| `noise_maker.h` | `makeNoise`: calcula los sonidos que se ponen en los niveles (viento, campana, grillos...), unos segundos que se repiten sin que se note |
| `metal_tune.h` | `MetalTune`: una canción cañera, con sus guitarras, bajo y batería; los riffs están escritos en el `.cpp` |
| `calm_tune.h` | `CalmTune`: la música tranquila, de acordes largos |
| `synth.h` | lo que usan las dos: notas, cuerdas pulsadas (`PluckedString`) y filtros |

## video: hacer un vídeo

| Fichero | Qué hay |
|---|---|
| `video_file.h` | `VideoFile`: un MP4 que se va escribiendo, fotograma a fotograma, con su sonido |
| `video_picture.h` | `VideoPicture`: la imagen donde se dibuja cada fotograma, en vez de en la ventana (`setScreen`), y su paso a los colores de los vídeos |

## view: cómo se ve un laberinto

| Fichero | Qué hay |
|---|---|
| `scene_builder.h` | convierte la partida en una `Scene`, desde los ojos de quien juega, con una cámara suelta (el modo foto), como maqueta cortada por una planta, una fila o una columna (la del editor, con `Scene::cut`) o como mapa |
| `world_setup.h` | lo que se le da a `Renderer` antes de dibujar: la calidad de los ajustes (`drawQualityOf`), las paredes (`raiseWalls`) y los objetos (`showProps`) |
| `plan_view.h` | `PlanView`: el plano de una planta, y qué celda hay bajo el ratón; lo usan el editor y el mapa |
| `icons.h` | los dibujos pequeños de las llaves y de lo que se recoge, para el marcador, el plano y el editor |
| `sign_board.h` | un cartel o un mensaje, abierto para leerlo |
| `palette.h` | los colores del laberinto y de lo que hay en él |
| `steering.h` | moverse por un laberinto con el teclado y el ratón: la partida y el editor por dentro |
| `player_files.h` | los ficheros de quien juega que usan el juego y el editor: dónde está el progreso, leer y guardar un nivel, y cuáles vienen con el juego (`isBundledLevel`) |

## editor: el editor de niveles

| Fichero | Qué hay |
|---|---|
| `editor_app.h` | `EditorApp`: el programa: abrir y guardar ficheros, preguntar antes de perder cambios, los ajustes y abrir el juego para probar |
| `autosave.h` | `Autosave`: la copia que se guarda sola mientras se edita, y recuperarla si el editor se cerró de golpe |
| `editor.h` | `Editor`: lo que hace cada herramienta del editor de niveles, deshacer y rehacer |
| `block.h` | Un trozo de una planta: copiarlo, girarlo, reflejarlo, pegarlo y vaciarlo. Es un `Blueprint` pequeño, sin inicio ni salida |
| `level_camera.h` | `LevelCamera`: desde dónde se mira el 3D del editor (entero, desde arriba, de frente o de lado), por dónde se corta y qué punto hay bajo el ratón |
| `editor_screen.h` | `EditorScreen`: la pantalla del editor, con sus botones (las cosas del suelo, en una rejilla de dibujos), el ratón y el teclado |
| `contents.h` | lo que hay puesto en un nivel, por clases y con sus celdas: la lista para buscarlo (`F3`) |
| `tool_options.h` | lo que se puede elegir en cada herramienta del editor, en tablas: el nombre, el color y la ayuda de cada opción. De ahí salen sus botones |
| `help_sheet.h` | la hoja de ayuda del editor (`F1` o el botón «?»): los seis pasos para hacer un nivel, cada uno con su dibujo, y las teclas |

## game: el juego

| Fichero | Qué hay |
|---|---|
| `app.h` | `App`: pantalla actual, entrada, partida y ajustes |
| `gamepad.h` | `Gamepad`: el mando, con qué palanca se anda, cómo se llama cada botón según la marca y hacerlo vibrar |
| `control_names.h` | `ControlNames`: cómo se llama en los textos la tecla o el botón de cada cosa (`{light}`, `{map}`), según lo que se esté usando |
| `screens.cpp` | los menús de `App` |
| `controls_screen.cpp` | Opciones, Controles, en `App`: elegir con qué se hace cada cosa, y si el mando vibra |
| `hud_screen.cpp` | Opciones, En pantalla, en `App`: el tamaño del texto, las teclas encendidas, las etiquetas y el punto de mira, con su muestra |
| `menu_values.h` | lo que comparten los menús de opciones: «Sí» o «No» (`yesOrNo`) y pasar de un valor al siguiente (`cycle`) |
| `graphics_screen.cpp` | Opciones, Gráficos, en `App`: la calidad, la ventana, la resolución, los fotogramas por segundo... |
| `sound_screen.cpp` | Opciones, Sonido, en `App`: los cuatro volúmenes, la música y los sonidos escritos |
| `level_screens.cpp` | «Mis niveles», en `App`: la lista, la ficha de cada uno, copiarlo y pegarlo como texto, y mirar los que llegan de fuera antes de guardarlos (`receiveLevel`) |
| `replay_screens.cpp` | las grabaciones, en `App`: guardarlas, la lista y verlas |
| `photo_screen.cpp` | el modo foto, en `App`: la cámara suelta con la partida parada, y guardar lo que se ve en un PNG |
| `video_screens.cpp` | hacer un vídeo de una grabación, en `App`: jugarla otra vez sin mirar el reloj y enseñar por dónde va. Lo que hace falta mientras tanto está en `VideoMaking` (`game/video_making.h`) |
| `pack_screens.cpp` | los paquetes, en `App`: sus laberintos (`openPack`), jugarlos en orden (`startPackMaze`, `addNextInPack`) y hacerlos o cambiarlos (`openPackMaking`, `savePack`) |
| `score_screens.cpp` | los nombres y las puntuaciones, en `App`: pedir el nombre al acabar (`openResult`, `acceptName`) y ver las tablas |
| `save_screens.cpp` | las partidas guardadas, en `App`: guardar (`saveGame`), la lista de diez y cargar; y la que se queda a medias al salir (`keepSession`, `resumeGame`) |
| `company_screens.cpp` | jugar con otras personas, en `App`: crear una partida, unirse, probar la red (`drawNetworkTest`), esperar, y lo que cambia en la partida y en los menús (`updateCompany`, `playTogether`) |
| `exchange_screens.cpp` | intercambiar niveles con quienes están en la partida, en `App`: elegir cuáles se ofrecen y ver los de las demás |
| `versus_screens.cpp` | jugar todos contra todos, en `App`: elegir la arena (también para las oleadas), los puntos y el tiempo, y cómo ha quedado |
| `horde_screens.cpp` | aguantar oleadas, en `App`: la pausa, el final, en qué tabla van los puntos (`hordeTable`) y lo que ve quien ha caído (`watchPartner`) |
| `descent_screens.cpp` | el descenso, en `App`: empezar o seguir (`enterFloor`), qué pasa al acabar un piso (`finishFloor`), elegir la mejora, la pausa y el final |
| `floor_map.h` | `FloorMap`: el mapa por plantas de la partida, con lo que el jugador ha descubierto |
| `level_library.h` | `LevelLibrary`: la carpeta de «Mis niveles», con sus paquetes, y detrás los niveles de regalo |
| `pack_library.h` | `PackLibrary`: los paquetes de esa misma carpeta, que son sus «.zip», y detrás los que vienen con el juego, que no se borran y tienen los textos traducidos. Al mirar otra vez, los que no han cambiado no se vuelven a leer |
| `recording_library.h` | `RecordingLibrary`: una carpeta de partidas, la de «Grabaciones» o la de las guardadas |
| `hud.h` | marcador, teclas encendidas, barra de herramientas, armas y mira (con el tamaño, el color y la opacidad de `SightStyle`), y las etiquetas que señalan (`drawLabels`): la salida y los vigilantes, solo si se piden en las opciones, y las demás personas |
| `caption_view.h` | los sonidos escritos, con su flecha (`drawCaptions`) |
| `mask_view.h` | `MaskView`: lo que tapa la careta antigás, vista desde dentro |
| `scope_view.h` | `ScopeView`: la mira telescópica del rifle, con su cruz |
| `downfall_view.h` | `DownfallView`: lo que ve quien acaba de morir: lo último que se dibujó, desde el suelo. A solas, la partida espera mientras tanto (`App::updateDownfall`) |
| `wound_pulse.h` | `WoundPulse`: cuánta sangre se ve en los bordes y cuándo late el corazón, cuando solo queda uno |
| `marks.h` | dónde va cada etiqueta (la salida, los vigilantes y las personas con las que se juega) y hacia dónde señala su flecha, sin que se tapen (`placeMark`, `spreadMarks`) |
| `versus_hud.h` | lo de jugar varias personas en una arena: los puntos, quién acaba de caer y la tabla del final |
| `notice_board.h` | `NoticeBoard`: los avisos de la partida (consejo, puerta cerrada, linterna, armas, barriles, trucos), cuánto duran y cuál va primero |

## Un fotograma

1. `runProgram` (`base/program.h`) pasa los eventos a `App::handleEvent`.
2. `App::update` da a `Session::step` los pasos de 1/120 s que toquen, y convierte sus avisos en sonidos.
   En compañía, en cambio, los da `Lockstep`: `App::command` no cumple las órdenes, sino que se las pasa a `Lockstep::command`, y se
   cumplen unos pasos después, a la vez en todos los ordenadores. `Company::update` recibe lo que haya llegado antes de avanzar, y
   `Company::send` manda lo hecho después; las dos, en todas las pantallas.
3. `App::draw` pide la `Scene` a `scene_builder`, la dibuja con `Renderer` y pone encima el marcador o el
   menú con `Canvas`. En el editor es igual, con `EditorApp` en vez de `App`: `EditorScreen` prepara la `Scene` y dibuja los botones.

## El editor

- Es otro programa, como en DOOM o en Quake: así el juego no lleva nada del editor, y se puede probar el nivel en una ventana mientras se cambia en la otra.
- Los dos se abren el uno al otro con `ChildProgram`, y solo se hablan por ficheros. El editor deja el nivel en `test.txt`, al lado del progreso, y abre
  `mesh_maze --test test.txt` (`App::startTest`). Mientras se prueba no se guarda el progreso, solo los ajustes (`App::save`), porque puede haber otro
  juego abierto. El juego abre el editor con la ruta del nivel (`App::openEditor`) y, al volver a su ventana, mira otra vez la carpeta.
- Los ajustes son los del juego: `EditorApp` los lee de su progreso al empezar y cada vez que se vuelve a su ventana. Lo que es solo suyo (la medida de la
  ventana, la vista de las paredes, si el 3D es una maqueta y si un clic acerca) va en `editor.txt`.
- Lo que se abre de la carpeta `levels` del juego queda sin ruta, como un nivel nuevo: al guardarlo va a «Mis niveles».
- El 3D de fuera es una maqueta (`EditorScreen::buildModel`) o solo líneas (`buildLines`). La maqueta es la escena del juego vista desde arriba:
  `Scene::cut` dice por dónde se corta, y `isFar`, en `scene_builder.cpp`, deja de mirar la distancia. Sale de otra `Session`, `m_model`, sin los
  techos que bajan (`withoutCeilings`), porque taparían lo de debajo; `addCutWalls` dibuja el canto de las paredes y tapa la roca. Para saber
  qué se señala, `spotOnModel` lleva la mirada hasta el suelo, o hasta lo alto de la roca, y pregunta al plano.
- «Frente» y «Lado» son la misma maqueta cortada de arriba abajo, con sus techos; ahí señala `spotOnSection`. Las vistas planas se miran desde lejos y con
  aumento (`kLens`), para que lo de atrás salga casi igual de grande. La cámara queda siempre del lado que se ha quitado.
- `EditorScreen` pasa del ratón a un `Spot` (una celda o uno de sus lados), en el plano o en el 3D, y se lo da
  a `Editor` como un trazo: `press`, `drag` y `release`. `Editor` no sabe de ventanas; por eso se prueba solo.
- Para deshacer se guarda el plano entero antes de cada trazo. Ocupa unos pocos kilobytes.
- La revisión, la vista 3D, el camino a la salida y la ronda de los vigilantes se calculan del plano cada vez que cambia.
- Por dentro (F8), `spotAhead` (`editor/editor.h`) da el `Spot` que hay bajo la cruz, y las herramientas no cambian. Se dibuja con
  `buildPlayScene`, como una partida, a partir de una `Session` que no avanza (`Session::placeAt`); `raiseWalls` vuelve a subir las
  paredes con cada cambio.
- Copiar, pegar, girar y reflejar son la misma función, `transfer` (`editor/block.cpp`): solo cambia a qué celda va cada una y hacia
  dónde queda cada dirección. Lo que lleve un plano nuevo y se pueda copiar, hay que ponerlo ahí y en `emptyCell`.
- Lo que `EditorScreen` no puede hacer solo (abrir, guardar, probar) se lo pide a `EditorApp` con un `Request`.

## Datos

- `Level` (receta) → `createBlueprint` → `Blueprint` (plano) → `Session` (partida). Un nivel propio entra
  directamente como plano. En los hechos a mano, `Level::drawing` lleva el dibujo y `createBlueprint` lo lee.
- Una celda mide 1 y la `y` es la altura. `Maze::size` lleva una medida por eje; índice de celda:
  `x + ancho * (y + plantas * z)`.
- `Blueprint::props` está vacío mientras los objetos se reparten solos; `propsOf` da los que haya. En el fichero, los
  objetos, las luces y la linterna solo se escriben si se usan: así los niveles de antes conservan su récord, que va
  con su contenido.
- La salida secreta es `Blueprint::secretExit`, una celda aparte: la de `Maze::exit` es la que cuenta para buscar caminos, dar
  pistas y puntuar. Al pisarla, la partida termina igual, y `Session::hasTakenSecretExit` lo dice.
- `Blueprint::characters` va igual, con `charactersOf`. Cada personaje lleva su trozo de laberinto (`groundOf`), solo con
  los pasos por los que puede ir: así no hay que comprobar nada mientras anda.
- Una figura es una lámina plana que da la cara al jugador, como en DOOM. La hoja de una criatura tiene cinco columnas (los
  lados; los otros tres salen en espejo) y una fila por paso, más la del gesto y la del dolor. El paso sale de lo que
  lleva andado: por eso va a la par de su velocidad. Las caídas, las cosas del suelo, los barriles, las chispas y
  las armas en la mano son hojas de una sola fila, y `Figure::age` dice qué dibujo toca.
- Un disparo se resuelve al instante: `Session::shoot` sigue cada bala con `traceShot` por `walls()`, hiere con
  `Guard::hurt` y llama con `Guard::hear` a los vigilantes que estén a menos pasos que el ruido del arma. Quien
  lo oye se para un momento y va; si ya iba, no se vuelve a parar. Los muertos siguen en la lista, para que nadie cambie de número.
- El plasma y los cohetes no: `Session::launch` los pone en la lista de `Missile`, con las bolas de fuego, y `stepMissiles` los mueve
  hasta que dan en algo. Un cohete acaba en `explode`, como un barril. El hacha va como una bala que solo llega a `reach`, y
  `Guard::isUnready` dice si pilla a alguien desprevenido.
- El puñal lanzado también es un `Missile`. Al dar en algo, `Session::dropKnife` lo deja en el suelo como una cosa más de `Session::items()`
  (`Item::isThrown`), siempre en una celda a la que se puede ir.
- Una botella es otro `Missile`, que lanza `Session::throwThing` con una orden suya (`Order::Kind::Throw`, que con el puñal en la mano lo lanza). Donde se rompe,
  `Session::smash` llama a los vigilantes con `makeNoise`, igual que un disparo. Si atrapan al jugador, vuelven a su sitio.
- Una granada y una bomba de humo también son `Missile`, pero van en arco (`Missile::isLobbed`): en `Session::stepLobbed`, `stepLob` las mueve y las hace
  rebotar por `walls()`. La granada acaba en `explode`. La de humo añade una `SmokeCloud`, que `stepSmoke` escribe cada instante en `m_now.foggy`: por eso
  lo que ya cuenta con la niebla (vigilantes, cámaras) cuenta con el humo sin saber que existe. `Session::smoke()` dice lo espeso que es en cada celda,
  para dibujarlo (`thickenFog`).
- `Blueprint::currents` dice hacia dónde corre el agua en cada celda inundada (una dirección, o -1). Al final de `Session::swim` empuja
  al jugador (`pushAt`), y solo a él. `Session` la copia en `maze().currents`: con ella `findPath` busca el camino que menos cuesta
  (`Maze::effortOf`), y no el más corto, y el comprobador cuenta mejor el aire.
- Una prensa abajo es una pared más: `Session::stepCrushers` cierra su celda en `walls()` y la abre al subir. Antes de caer lo avisa en
  `Maze::perils`, y por ahí se guían quienes esperan delante: `Traveler`, el vuelo guiado (`steer`) y el robot de las pruebas.
  `Session::crush` dice qué le pasa a quien esté debajo.
- A un perseguidor no lo derriba nada (`isInvincible`, de `guard_traits.h`): `Guard::hurt` solo le dice por dónde anda quien le ha dado, y el disparo
  avisa con `GameEvent::EnemyUnharmed`. `Session::sendPursuers` lo manda cada pocos segundos cerca de la persona más próxima (`Guard::track`), y sus
  pisadas las cuenta `ThingListener`, por lo que ha andado. Al añadir algo que hiera, hay que mirar `isInvincible`.
- Un zombi que cae queda en `Guard::isDown` hasta que `Session::canStandUp` deja que se levante (`Guard::standUp`), salvo que lo remate un golpe de
  `kFinishingBlow` puntos o más. Un disparo de escopeta son varios golpes de uno: por eso `strikeWith` los cuenta antes y se lo dice a `hurtTarget`
  con `isHeavy`. Lo que mata de golpe (una explosión, una prensa, el agua) llama a `Guard::finish` también con los que ya están en el suelo.
- `Maze::lows` dice qué celdas tienen el techo bajo. Lo miran `hitsWall` (de pie no se cabe), `canSee` e `isInSight` (por la boca solo ve
  quien está delante) y `traceShot`. Los vigilantes andan por `m_roads`, que no pasa por ellas, y las arañas por `m_tunnels`, que sí
  (`Session::roadsOf`). Los voladores, por `m_skies`, que tampoco, pero sí por los huecos de los montacargas: `Session::blockShaft` les
  cierra el paso donde esté la plataforma. `Walker::crouch` es cuánto está agachado el jugador, y `Walker::body`, lo que ocupa.
- El hueco de un montacargas son subidas seguidas de `Maze::shafts`: ahí el paso es la celda entera, y no la trampilla (`isInOpening`). Su
  plataforma está en `Maze::platforms`, solo en `walls()`: para quien anda es un suelo más (`hitsWall`), y tapa la vista y los
  disparos. `Session::push` lo llama, si `hoistHere` dice que hay uno al lado, y `Session::stepHoists` lo mueve antes que a las personas.
- `Blueprint::music`, `tunes`, `ambiences` y `sounds` son lo que se oye en el nivel. `Session` ni los mira: es la aplicación quien, en cada fotograma, pregunta
  qué música toca en la celda del jugador (`App::updateMusic`) y cómo se oyen (`hearNoises`), y `levelIdOf` los quita para que los récords sigan.
- `Blueprint::rafts` son las plataformas que van y vienen: solo las dos puntas. No se guarda por dónde van, porque depende nada más que del
  tiempo (`Session::age`). `Session::stepRafts` las mueve antes que a las personas, y arrastra a las que estén encima; `isOnRaft` libra del
  calor y del agua. En `walls()` no hay nada: el suelo es el de siempre.
- `Blueprint::hardFalls`: caer desde muy alto duele. `Player::peak` guarda lo más alto que han estado los pies desde que dejaron el
  suelo o la escalera, y `Session::land` mira cuánto ha caído al llegar abajo.
- `Maze::stairs` dice en qué celdas hay una escalera de peldaños y hacia dónde sube. Ocupa esa celda y la de encima, que es su hueco, sin suelo. Para
	andar no son peldaños, sino una cuesta (`slopeAt`), y lo que va de celda en celda pasa por el centro de esa cuesta (`middleOf`). Por eso una rampa es una
	escalera más, que `Maze::ramps` dice que es lisa: solo cambia cómo se dibuja (`Panel::slope`).
- `Maze::raises` dice cuántos escalones (de `kRaiseStep`) se eleva el suelo de cada celda; vacío, ninguno. Quien juega choca con el canto (`hitsWall`), salvo que sea
	bajo: `stepWalk` lo pasa por encima y le sube los pies poco a poco. Los que van de celda en celda suben por una cuesta corta (`raiseUnder`), que
	`Traveler::moveTo` suma al final: sus cuentas van como si todo estuviera a la altura de la planta. Lo que flota o se coge está en `middleOf`.
- `Maze::drops` dice cuántos escalones baja el techo de cada celda; vacío, ninguno. `squeezeBetween` cuenta lo que ocupan entre el suelo más alto y el techo más bajo de dos
	celdas: con `kCrouchSqueeze` hay que agacharse (`needsCrouch`), y más no puede ser. Por todos los pasos se va en los dos sentidos, así que los caminos no cambian; para los
	vigilantes, `closeLows` cierra los estrechos. En una sala alta, quien está sobre un suelo a tres escalones tiene los ojos en la celda de aire de encima: `standingAt` da la suya.
- `Maze::halls` marca la parte alta de las salas de varias plantas. Una celda marcada sin pasos es solo aire (`isHollow`), y con ellos, una galería.
  `opensHall` dice qué lados dan al hueco: `listWalls` no dibuja ahí nada, `listAirs` los añade a `Maze::airs`, y `listRailings` pone la barandilla. Lo
  demás ya lo hace el aire: ver, disparar y no pasar. Hay que preguntárselo al plano y no a `walls()`, donde una puerta cerrada quita pasos.
- `Blueprint::items` lleva las armas, las cajas de munición y los barriles que explotan. Como las luces, en el fichero solo
  se escriben si los hay. `Session` aparta los barriles en su propia lista, porque no se cogen.
- Un tiro solo prende el barril (`Barrel::ignite`); a los dos décimos de segundo, `Session::explode` tira las paredes
  agrietadas, rompe los vidrios, hiere a quien alcance y prende los barriles de las celdas de al lado, que harán lo mismo
  cuando les toque.
- Un cazador recibe sus órdenes de `Session::callHunters`: mientras alguien persigue al jugador, le dice cada poco a qué celda ir.
- Una araña grande es un vigilante con `GuardKind::Spider`: anda, ve y persigue igual, y solo cambia lo que pasa al
  tocar al jugador, que lo decide `Session`. Las cuatro pequeñas no están en el plano: las pone `Session` en su nido.
- `Maze::links` lleva 6 bits por celda, uno por dirección (+x, -x, +y, -y, +z, -z). La contraria de `d` es
  `d ^ 1`.
- En una `Session` juegan de una a cuatro personas, cada una con su `Player`. Todo lo que se le pregunta sobre «el jugador», y las órdenes que se
  le dan, son de la que se mira (`watch`); por dentro, `me()` es esa, y `forEach` hace algo con cada una. `stepAll` avanza la partida
  con lo que hacen todas, y **nunca puede depender de a quién se mire**: en red, cada ordenador mira a la suya y todas las partidas tienen
  que salir iguales (`company_tests.cpp` lo comprueba). Son de todas las llaves, las puertas, los cristales, el ídolo, el mapa y el reloj;
  las demás cosas del suelo están para cada una (`Item::takenBy`, `hasTaken`). Cada vigilante va a por una (`choosePrey`), y la
  partida acaba cuando están todas en la misma salida: a quien espera en ella no la ve nadie (`isWaiting`). Quien se va
  (`leave`) sigue en la lista, para que las demás no cambien de número, pero ya no cuenta para nada (`Player::isGone`). Con el fuego amigo, las demás
  personas también son blancos (`listTargets`, `canShoot`), y lo que les pasa va aparte, en `shootPartner`.
- Todos contra todos (`Session::isVersus`) es la misma `Session` con otras reglas (`PartyRules`). Lo suyo está en `stepVersus` (el reloj, lo que
  vuelve y quién ha ganado), `fall` (los puntos), `appear` (dónde se vuelve) y `blame` (de quién es la culpa: `Player::foe`). Lo que se coge
  desaparece para todas y vuelve al rato (`Item::returnLeft`). El plano tiene que pasar antes por `arenaOf`, que le quita lo que solo vale jugando
  juntas. Tiene inicio y salida, porque un plano no puede ir sin ellos, pero no se usan ni se dibujan. Al dibujar, `addPlayers` esconde a quien
  está detrás de una pared: con la malla se vería.
- Aguantar oleadas (`Session::isHorde`) también. Lo que comparten las dos maneras de jugar en una arena se pregunta con `isArena`. Los
  vigilantes son siempre los mismos: `planOfHorde` pone todos los que pueden llegar a estar a la vez, esperan fuera (`Guard::hide`) y van
  saliendo (`bringIn`, `Guard::comeAt`); el que cae deja su sitio a otro al cabo de un rato. Así, quien los dibuja o los oye no tiene que saber nada
  de las oleadas. No hay refugio: a los laberintos por los que andan se les quita el inicio. Quien cae (`Player::isDown`) sigue en la lista, como quien se va,
  hasta que acaba la oleada; las dos cosas se preguntan con `Player::isAway`. Cuántas oleadas son y el número de la partida van en la
  grabación (`Recording::rules`).
- Un descenso (`Session::isDescent`) no es una arena: cada piso es un laberinto normal, con su inicio, su salida y su grabación. Solo cambia con
  qué se empieza (`PartyRules::kit`, que va también en la grabación) y que no se vuelve al inicio: `sendToStart` acaba la partida
  (`hasLost`). Pasar de un piso a otro es cosa de `App`, que guarda el `Descent` en el progreso.
- `Session` tiene tres laberintos. `layout()`, con todas las puertas abiertas menos las secretas sin descubrir, que para
  todos son una pared: con él se mueven los vigilantes. `maze()`, por dónde puede pasar el jugador: faltan además los
  pasos cerrados con llave, y con él se buscan caminos. `walls()`, lo que hay en este instante: faltan también las
  puertas sin llave que estén cerradas, y con él se choca y se ve.
- Hay dos clases de puerta en el plano: `locks`, las tres de color con su llave o, con `isLever`, su palanca (con `isTimed`, la puerta se vuelve a cerrar; con `isTarget`, es una diana y también se le dispara: `Session::hurtTarget`), y `doors`, las que no llevan. De
  estas se guarda siempre el mismo lado (este, arriba o sur; `doorAt`), para que no haya dos en el mismo sitio.
- Una puerta secreta es una de `doors` con `isSecret`. En `Blueprint::layout` tiene su paso, como las demás;
  `layoutWithoutSecrets` da el laberinto como se ve al empezar, y con él se reparte y se comprueba todo lo que no debe
  depender de ellas. `Session::push` la abre y `raiseSecrets` la sube: con tres cuartos de su altura ya se pasa, y
  entonces se abre en los tres laberintos. Una pared agrietada es una secreta con `isCracked`: no se empuja, sino que
  `Session::breakWall` la abre de golpe. Una emboscada es otra, con `isAmbush`: `Session::spring` la abre al coger lo que
  tiene más cerca, y no cuenta como secreto.
- Los teletransportes van en `Blueprint::teleports`, por parejas. `openTeleports` los apunta en `Maze::jumps`, que solo se
  rellena en `Session::maze()` y al revisar un plano: así cuentan como un paso para la pista y no para los vigilantes. En
  un camino, dos celdas seguidas que no son vecinas (`areNeighbors`) son uno.
- Los ascensores van en `Blueprint::lifts`: cada uno, la celda de abajo de su trampilla, que en el laberinto está abierta
  como las demás. `markLifts` los apunta en `Maze::lifts` cuando hay gravedad, para que ahí no se trepe. La plataforma no
  es una pared: `Session` le dice a `stepWalk` a qué altura está la que haya debajo del jugador.
- El ídolo, los poderes y el plano son cosas del suelo (`ItemKind`), como las armas. Mientras falta el ídolo, `Session::goal()` es
  su celda; después, la salida. La pista, la etiqueta, los exploradores y el canto de la salida van a donde diga.
- El botiquín, el corazón extra, la armadura, el traje y la fuerza son también cosas del suelo. `Session::isNeeded` dice si hace falta
  cogerlas ya, y si no, se quedan. El traje y la fuerza duran un rato, como los poderes (`Power`). Todo golpe pregunta antes a
  `breakArmor`, menos el calor del suelo. Los corazones cuentan si hay algo que los quite (`Blueprint::takesHearts`).
- Lo que guarda una caja no está en el plano: `surpriseIn` lo saca de su sitio y de la semilla, así que es siempre lo mismo. Al
  romperla (`Session::breakProp`) pasa a ser una cosa del suelo más, con su propio punto (`Item::position`) en vez del centro de la celda.
- Las personas atrapadas también son, en el plano, cosas del suelo (`ItemKind::Survivor`), pero en la partida van aparte, en
  `Session::survivors()`: se mueven. `stepSurvivors` lleva la fila (`Player::line`). Mientras falte alguna, `goal()` es la más cercana
  (`findNearest`), y no cambia hasta que se recoge o se asusta otra. `findWayOut` pasa a por todas antes que a por el ídolo.
- Las personas inocentes, igual (`ItemKind::Bystander`): en la partida van en `Session::bystanders()`, y no cuentan para salir. `stepBystanders`
  mira qué vigilante libre ve a alguna (`sightOf`: agachada, la mitad de lejos), lo manda a por ella (`hunt`) y le dice a ella por dónde
  huir (`warn`), con los pasos que le quedan a cada vigilante hasta cada celda.
- Las cámaras de seguridad también son, en el plano, cosas de una celda (`ItemKind::Camera`), y en la partida van en
  `Session::cameras()`. Ven con los mismos ojos que un vigilante (`sightFrom`), y su alarma es un `makeNoise` que llega a todas partes.
  Para los disparos van detrás de los adornos que se rompen (`listBreakable`).
- Los cables rotos, igual: en el plano son `ItemKind::Cable`, y en la partida van en `Session::cables()`. Su tiempo corre desde el
  principio y no vuelve a cero, y de él sale todo lo que se ve: cada chispa nace en un instante fijo (`addCables`), así que no hay que
  guardarlas y en una grabación salen iguales.
- El amigo es, en el plano, una cosa más de las que se cogen (`ItemKind::Friend`): así el fichero, el editor y las
  comprobaciones ya saben de él. En la partida es `Session::companion()`; `stepFriend` le dice a quién ve y, cuando dispara,
  deja aturdido a ese vigilante (`Guard::rest`).
- `Blueprint::cleverGuards` hace que los vigilantes trabajen en equipo. Todo pasa por `Session::stepGuards`: al descubrir al
  jugador se avisa a los demás con `makeNoise`, como un disparo, y cuando uno lo pierde (`Guard::takeTrail`), `searchFrom` le da
  los sitios en los que mirar, sin repetir los de los otros. El vigilante no sabe si es astuto: solo dice que lo ha perdido.
  Quién lo es lo dice `Blueprint::isClever`: el nivel, la dificultad o lo que se haya elegido para él.
- A cuántas celdas ve cada vigilante lo dice `Session::sightOf`, según sus ojos (`Guard::eyes`). `listBeam` da las celdas que alumbra el que lleva
  linterna, y con ellas se dibuja también su luz: un foco (`Scene::Beam`) metido en una caja, para que no atraviese las paredes.
  Las linternas de las demás personas se dibujan igual. El haz se ve también en el aire: lo suma `getBeams`, en `render/shaders.h`.
- El que no ve a oscuras (`Session::isBlind`) va a tientas (`Guard::grope`): a la mitad de velocidad y parándose al cambiar de celda.
- `Blueprint::foggy` dice en qué celdas hay niebla. `Session::sightFrom` acorta con ella la vista de los vigilantes, y
  `Discovery::look`, la del mapa. Para dibujarla, `Renderer::setFog` sube a la tarjeta una imagen en 3D con un punto por
  celda, y `getFog`, en `shaders.h`, suma la que hay entre el ojo y cada píxel, celda a celda.
- `Blueprint::gases` dice en cuáles hay gas tóxico, y de qué color (`Gas`). Para la vista es niebla: `Blueprint::isMisty` junta las dos cosas, y
  la usan los vigilantes, el mapa y el dibujo, que guarda el color en el cuarto valor de esa imagen. El daño lo lleva `touchFire`, como el
  del suelo que quema. La careta es una cosa más de las que se cogen (`ItemKind::Mask`); si hay gas y ninguna careta, se lleva desde el
  principio. Ponérsela es una orden (`Order::Kind::Mask`), así que también se graba, y `Session::maskShare` dice cuánto la lleva puesta.
- El gas marea a quien lo respira (`Player::dizziness`, de 0 a 1). Solo cambia lo que se ve y se oye: lo dibuja `kScreenFragment` al pasar la
  vista a la ventana, y `DrawQuality::canSway` le quita el balanceo.
- `Blueprint::waters` dice en cuáles hay agua y de qué clase (`Water`): hasta el techo o un estanque, limpia o tóxica. Si llega al techo (`isDeep`), `Session::step` llama a `swim` en vez de a `walk`, y
  `breathe` lleva el aire. Los vigilantes y sus crías andan por `Session::m_roads`, que es `layout()` sin los pasos al agua. Se
  dibuja con la niebla: es el tercer valor de la misma imagen en 3D, y `getFog` pone también el brillo de la superficie.
- Un estanque (`isShallow`) está a ras de suelo y no cambia la altura de nada: quien se mete se dibuja hundido, para que el
  suelo le tape los pies (`sinkFigures`), y al jugador se le bajan los ojos (`Session::positionAt`). El agua limpia es un espejo tumbado más
  (`pondIn`, en `render/reflection.h`), una por celda. La tóxica también, sin reflejo; `findGlows` tiñe de verde las paredes de al lado, y
  el daño lo lleva `touchFire`, como el del suelo que quema.
- Una fuente es, en el plano, una cosa más de las que se cogen (`ItemKind::Fountain`), como el amigo. En la partida, `Item::taken` dice si ya se
  ha bebido de ella. La piedra se dibuja con los objetos (`buildProps`), y el agua que cae, en cada instante (`addFountains`).
- `Blueprint::burning` dice en qué celdas quema el suelo. El calor lo lleva `Session::touchFire`, y el dibujo del suelo
  sale del mismo sitio que el resplandor de las lámparas (`findGlows`).
- Los muros bajos van en `Maze::lowWalls`, un bit por lado, como los pasos: `setLowWall` los pone y `setLink` los quita. Lo demás lo hace el aire, como en
  una sala alta: `listAirs` los añade a `Maze::airs` y `listRailings` da su murete. `Session::sightFrom` es quien esconde al que se agacha detrás.
- Las ventanas van en `Blueprint::windows`, dichas siempre desde el mismo lado (`windowAt`), como las puertas. `openWindows`
  las apunta en `Maze::windows`, que solo se rellena en `walls()` y al dibujar: así, quien busca caminos no se entera de
  que existen, y la vista (`canSee`, `Discovery::look`) y las balas (`traceShot`) sí. Si al otro lado no se puede estar,
  dan afuera (`beyondWindow` da -1).
- La pared de una ventana se dibuja en cuatro trozos alrededor del hueco (`cutPanel`). El hueco se dibuja aparte y dos
  veces: antes de las figuras, el paisaje, y después, el vidrio, que deja ver lo de detrás.
- El exterior son dos materiales más de `Blueprint::materials` (`Material::Field` y `Material::OpenAir`), así que ni el plano ni el fichero
  tienen nada nuevo: qué es cada celda se saca de ahí y de si tiene pasos (`spacesOf`). Por los lados que dan al aire no se pasa, porque no hay
  paso; solo se ve y se dispara. Van en `Maze::airs`, que se rellena en `walls()`, como las ventanas; el murete de las almenas para las balas hasta `kRailHeight`.
- Las paredes de fuera se dibujan por las dos caras: `listOutdoorWalls` añade las fachadas de lo macizo, y su capa de textura lleva 100 de más, que
  es como sabe el programa de la tarjeta gráfica que les da la luz del día (`getOutdoors`). El cielo es un cubo que se dibuja detrás de todo cuando
  `Scene::hasOutdoors`; las ventanas no llevan entonces paisaje pintado, porque se ve el de verdad.
- El paisaje (`Land`, la línea `land:` del fichero) es solo cómo se ve: prado, costa, campo de cultivo, selva, nieve o el espacio. No cambia ninguna regla. De él salen el árbol
  que toca (`treeFor`), el dibujo de setos y paredes (`patternOf`), los remates (`outdoor_props.cpp`) y, en el programa de la tarjeta gráfica (`land`), el suelo y lo que se ve a lo lejos.
- En el espacio (`Land::Space`) el cielo es otro (`getSpace`, en `render/shaders.h`): estrellas, la Tierra y el sol, sin aire que aclare lo lejano. Si hay campo, es el suelo de la Luna;
  si no, `groundOutside` da `kNoGround`, y debajo no hay nada.
- Lo que se mueve fuera se dibuja en cada imagen, en `scene_builder.cpp`: las aspas de los molinos (`addWindmills`, con los que da `Session::windmills`) y la nieve que cae (`addSnowfall`).
- Los reflejos: `Renderer::draw` dibuja primero, para cada espejo a la vista, el laberinto desde el otro lado del cristal, en
  una imagen aparte del tamaño de la pantalla. Como cada punto cae ahí donde caerá su reflejo, el espejo solo tiene que copiar
  los píxeles que ocupa. Los que están en el mismo plano, como los charcos de una planta, comparten imagen. El jugador no sale
  en su propia vista, ni los espectros (`Guard::isUnseen`) en ninguna, pero sí en esas (`Scene::reflectedFigures`). Un espejo es un objeto más (`Prop`); `Session::reflectors` da los que hay.
- El mapa se descubre con la vista: en cada instante, `Discovery::look` sigue cuatro miradas repartidas por la pantalla,
  de celda en celda, hasta la primera pared o puerta cerrada, y apunta los lados que tocan. Con eso, `FloorMap` recorta
  el plano y se lo da a `PlanView`, y `buildMapScene` dibuja el mapa en 3D.
- Las paredes se suben a la tarjeta gráfica una sola vez, con las secretas al final. Cada una de estas se dibuja aparte
  con lo que ha subido (`lift`, en `shaders.h`), que además le pinta la rendija; las normales llevan -1. En las agrietadas,
  `crack` vale 1 para pintar las grietas y 2 para recortar el boquete.
- Las lámparas y los apliques son objetos: los modelos 1 a 3, encendidos, y los 4 a 6, los mismos apagados.
  `lightsOf` suma su luz a la del plano, y `Session::lights()` la da ya sumada. Las que se ponen solas están apagadas
  donde no hay luz, así que no cambian el nivel. Su resplandor en la pared lo pinta el sombreador (`findGlows` le
  dice en qué caras).
- Los materiales van en dos pilas de imágenes (`sampler2DArray`): color y brillo, y relieve y distancia a la
  junta. Cada panel dice qué capa toca en cada cara. Las grietas y tuberías las dibuja el sombreador.
  Con las paredes de color sólido (`Settings::wallTextures`), `drawQualityOf` pasa los colores del mapa en `DrawQuality::wallColors`
  y `getSolidSkin` los pone en lugar de la textura; ni la geometría ni las reglas cambian.
- El borde oscuro de cada celda lo pinta `getBeam`. Sin la cuadrícula (`Settings::cellGrid`, `DrawQuality::hasGrid`) se queda solo donde la pared no
  sigue: `dressPanels` apunta en `PanelLook::lowJoins` y `highJoins` por qué lados continúa cada cara en el panel de al lado.
- La luz de cada cara va en sus cuatro esquinas y el sombreador la mezcla. Cada esquina es la media de las celdas que
  se comunican ahí, así que no pasa a través de las paredes. La linterna es un foco que sale de los ojos: su cuenta
  está en `shaders.h` y, para lo que se dibuja con líneas, repetida en `renderer.cpp` (`flashlightAt`).
- Donde fallan las lámparas (`Light::Flickering`), `Session::lights()` va cambiando entre las otras tres luces y
  `plannedLights()` sigue diciendo que ahí parpadea. Las paredes y los objetos no se vuelven a subir a la tarjeta: cada
  número lleva juntas la luz fija y la que falla (`packLight`), y el sombreador las separa y mezcla según `power`.
- Una lámpara floja es un modelo más de `Prop::variant` (`isLoose`). Para las reglas está encendida. Su parpadeo solo es del dibujo:
  `scene_builder` pasa las ocho más cercanas (`Scene::LooseLamp`), con los lados por los que sale su luz, y `looseLight`, en `shaders.h`,
  baja con ellas la luz que ya tenía cada punto.
- La música se calcula en el hilo de sonido de SDL, que la pide cuando le hace falta. La canción sale de la semilla del nivel;
  `SoundPlayer::setMusic` la cambia, con ese hilo parado un momento. El resto del sonido se
  prepara en cada fotograma, unas ocho centésimas de segundo por delante.
- Las estrellas son 3 bits: salida 1, cristales 2, tiempo 4. Con trucos solo se gana la primera, y el tiempo no
  se guarda.
- `App` tiene los trucos (`Cheats`) y se los pasa a `Session`, que aplica los de la partida. La velocidad y el mapa
  entero los aplica `App`.
- `progress.txt`: una línea por dato, por ejemplo `level n01 7 23.45` (estrellas y mejor tiempo). Van por nombre
  interno (`n01` a `n23`, generados; `h01` a `h58`, hechos a mano), así que se puede cambiar el orden, y con la dificultad detrás si no es la
  normal (`n01-nightmare`). Los niveles propios van igual, con un número sacado de su contenido (`levelIdOf`). Sale
  de `App::m_maze`, el laberinto entero: al de la partida (`Session::blueprint`) le faltan los vigilantes que no están en esa dificultad.
- `ghosts/*.txt`: la mejor partida de cada laberinto: de cuál es y, en cada línea, el sitio y el giro en centésimas.
- `recordings/*.txt`: las partidas grabadas: título, fecha, tiempo y estrellas; una orden por línea (`s` pasos, `t` giros, `k` dónde
  tiene que estar...); y, desde `level`, el laberinto, escrito como los niveles.
- `saves/*.txt`: las partidas guardadas, diez como mucho. Son grabaciones sin acabar, con una línea más, `source`, que dice de qué
  laberinto es cada una (`App::sourceOf`). El orden de la lista sale de ahí y de la fecha, no del nombre del fichero.
- `saved-game.txt`: igual, la que se quedó a medias al salir, si hay.
- `scores.txt`: una línea por puntuación, `score n01 3250 21.40 normal 2026-12-26 Ana`: laberinto, puntos, segundos, dificultad, fecha y
  nombre. Los nombres no son usuarios: las estrellas y lo que está abierto (`progress.txt`) es de todos. El último nombre que se ha puesto
  va en `progress.txt` (`player`), y en cada partida guardada, el de quien la guardó.
- `levels/*.txt`: un nivel propio por fichero, siempre en inglés. El formato está en el README.

## Dependencias

- **SDL3**: ventana, teclado, ratón, mando y sonido.
- **SDL3_ttf**: convertir texto en imágenes.
- **libpng**: leer los dibujos de las figuras; SDL3_ttf ya la necesitaba.
- **zlib**: comprimir los niveles que se mandan en un mensaje, y los ZIP de los paquetes; ya la necesitaba libpng.
- **Freedoom**: esos dibujos, libres (licencia BSD). El corazón, el hacha, el puñal, las botellas, las granadas, las bombas de humo y la careta son nuestros: los dibuja `make_sprites.py`.
- **ENet** (MIT): mandar y recibir por UDP. Hace lo que le falta a UDP y siempre hay que escribir: saber si la otra persona sigue ahí, y que lo
  que tiene que llegar (el saludo, el laberinto) llegue, aunque sea grande. Va dentro del exe. SDL no trae red.
- **Media Foundation**: los codificadores de vídeo y de sonido que trae Windows. Se carga al hacer un vídeo: las ediciones «N» no la tienen.
- **OpenGL 3.3**: dibujo en 3D; lo trae el controlador de la tarjeta gráfica.
- **CPack** (viene con CMake): hace el ZIP. Lleva las licencias de las DLL, que son de MSYS2.
- **doctest**: pruebas; va incluido en `third_party/`.
