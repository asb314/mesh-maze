#include "core/language.h"

#include <string_view>
#include <unordered_map>

namespace meshmaze {

namespace {

Language currentLanguage = Language::English;

// En inglés y en español. Las palabras entre llaves no se traducen: {} es un hueco, y {up}, {map}... son
// teclas (ver app/gamepad.cpp).
const std::unordered_map<std::string_view, const char*> kSpanish = {
	// Sueltas
	{"Yes", "Sí"},
	{"No", "No"},
	{"Off", "No"},
	{"Back", "Volver"},
	{"{} of {}", "{} de {}"},

	// Menú principal
	{"A maze in all three dimensions", "Un laberinto en las tres dimensiones"},
	{"Play", "Jugar"},
	{"Continue: level {}", "Continuar: nivel {}"},
	{"Choose level", "Elegir nivel"},
	{"Random maze", "Laberinto al azar"},
	{"My levels", "Mis niveles"},
	{"Options", "Opciones"},
	{"How to play", "Cómo se juega"},
	{"Quit", "Salir"},

	// Elegir nivel
	{"Locked", "Cerrado"},
	{"Not finished yet", "Sin terminar"},
	{"Best time: {}", "Mejor tiempo: {}"},
	{"{select}: play · {back}: back", "{select}: jugar · {back}: volver"},
	{"Arrows and Enter, or mouse · {back}: back", "Flechas e Intro, o ratón · {back}: volver"},

	// Opciones
	{"Language", "Idioma"},
	{"Volume", "Volumen"},
	{"Music", "Música"},
	{"Look speed", "Velocidad al mirar"},
	{"Invert up and down", "Arriba y abajo al revés"},
	{"View", "Vista"},
	{"Mesh", "Malla"},
	{"Solid", "Sólida"},
	{"DOOM", "DOOM"},
	{"Key lights", "Teclas encendidas"},
	{"Full screen", "Pantalla completa"},

	// Laberinto al azar
	{"Begin", "Empezar"},
	{"Difficulty", "Dificultad"},
	{"Custom", "A mi gusto"},
	{"Easy", "Fácil"},
	{"Medium", "Media"},
	{"Hard", "Difícil"},
	{"Extreme", "Extrema"},
	{"A different one each time, with what you choose here", "Cada vez sale uno distinto, con lo que elijas aquí"},
	{"Small, for a stroll of a couple of minutes", "Pequeño, para dar un paseo de un par de minutos"},
	{"Medium-sized, with one guard or one door", "Mediano, con un vigilante o una puerta"},
	{"Large, with two guards or two doors", "Grande, con dos vigilantes o dos puertas"},
	{"Huge, with three guards or three doors", "Enorme, con tres vigilantes o tres puertas"},
	{"Size", "Tamaño"},
	{"Gravity", "Gravedad"},
	{"Long corridors", "Pasillos largos"},
	{"Wall", "Pared"},
	{"Guards", "Vigilantes"},
	{"Doors", "Puertas"},

	// De qué son las paredes
	{"Plain", "Lisa"},
	{"Brick", "Ladrillo"},
	{"Stone", "Piedra"},
	{"Metal", "Metal"},
	{"Wood", "Madera"},
	{"Tile", "Azulejo"},
	{"By zones", "Por zonas"},

	// Mis niveles
	{"New level", "Nuevo nivel"},
	{"Open the folder", "Abrir la carpeta"},
	{"More levels", "Más niveles"},
	{"Incomplete", "Sin acabar"},
	{"Can't be read", "No se entiende"},
	{"Each level is a text file: to share one, copy its file into this folder", "Cada nivel es un fichero de texto: para compartir uno, copia su fichero a esta carpeta"},
	{"Edit", "Editar"},
	{"Duplicate", "Duplicar"},
	{"{} (copy)", "{} (copia)"},
	{"Delete", "Borrar"},
	{"Press again to delete it", "Pulsa otra vez para borrarlo"},
	{"Maze {}", "Laberinto {}"},
	{"1 floor", "1 planta"},
	{"{} floors", "{} plantas"},
	{"with gravity", "con gravedad"},
	{"flying", "volando"},
	{"1 guard", "1 vigilante"},
	{"{} guards", "{} vigilantes"},
	{"1 door", "1 puerta"},
	{"{} doors", "{} puertas"},

	// Pausa y final
	{"Paused", "Pausa"},
	{"Continue", "Seguir"},
	{"Restart", "Empezar de nuevo"},
	{"Main menu", "Menú principal"},
	{"Save to My levels", "Guardar en «Mis niveles»"},
	{"Saved to My levels", "Guardado en «Mis niveles»"},
	{"You reached the exit!", "¡Has llegado a la salida!"},
	{"caught once", "te han atrapado 1 vez"},
	{"caught {} times", "te han atrapado {} veces"},
	{"Reach the exit", "Llegar a la salida"},
	{"All the crystals: {} of {}", "Todos los cristales: {} de {}"},
	{"Under {} · {}", "Antes de {} · {}"},
	{"Your best time!", "¡Tu mejor tiempo!"},
	{"Next level", "Siguiente nivel"},
	{"Another maze", "Otro laberinto"},
	{"Play again", "Repetir"},
	{"See your route", "Ver el recorrido"},

	// Cómo se juega
	{"Find the golden cell. Crystals and time give more stars.", "Encuentra la celda dorada. Los cristales y el tiempo dan más estrellas."},
	{"Left stick", "Palanca izquierda"},
	{"Right stick", "Palanca derecha"},
	{"Mouse or arrows", "Ratón o flechas"},
	{"Move towards where you look", "Moverse hacia donde miras"},
	{"Up and down. With gravity: ladder, or jump", "Subir y bajar. Con gravedad: escalera, o saltar"},
	{"Look around", "Mirar"},
	{"See the walls as a mesh, solid or DOOM style", "Ver las paredes en malla, sólidas o al estilo DOOM"},
	{"Map of what you have explored. The clock keeps running", "Mapa de lo que has explorado. El tiempo sigue corriendo"},
	{"Hint: shows the way for 8 seconds and adds 15 to the clock", "Pista: enseña por dónde seguir 8 segundos y suma 15 al reloj"},
	{"Pause", "Pausa"},
	{"The keys below light up where there is a way: white if you have not crossed it, green if you have.", "Abajo se enciende por dónde hay paso: en blanco si no lo has cruzado y en verde si sí."},
	{"With gravity, stepping on a hatch drops you to the floor below. It doesn't hurt.", "Con gravedad, si pisas una trampilla te caes a la planta de abajo. No duele."},
	{"Guards follow you if they see you in a straight line. If they touch you, you go back to the start.", "Los vigilantes te siguen si te ven en línea recta. Si te tocan, vuelves al principio."},
	{"Each door opens with the key of its color, which is always before it.", "Cada puerta se abre con la llave de su color, que está siempre antes de ella."},

	// Teclas
	{"Space", "Espacio"},
	{"Shift", "Mayús"},
	{"1, 2 and 3", "1, 2 y 3"},
	{"Enter", "Intro"},
	{"Mouse", "Ratón"},
	{"up", "subir"},
	{"down", "bajar"},

	// En la partida
	{"With gravity", "Con gravedad"},
	{"Flying", "Volando"},
	{"Test · {}", "Prueba · {}"},
	{"exit", "salida"},
	{"chasing", "te sigue"},
	{"You've been caught! Back to the start, with your crystals", "¡Te han atrapado! Vuelves al principio, con tus cristales"},
	{"Locked: find the {} key", "Cerrada: busca la llave {}"},
	{"violet", "violeta"},
	{"orange", "naranja"},
	{"white", "blanca"},
	{"Gold: exit · Green: your route · Loose ends: ways not taken · {map}: back", "Dorado: salida · Verde: recorrido · Cabos sueltos: pasos sin cruzar · {map}: volver"},
	{"Gold: exit · Green: your route · Dots: zones · Loose ends: ways not taken · {map}: back", "Dorado: salida · Verde: recorrido · Puntos: zonas · Cabos sueltos: pasos sin cruzar · {map}: volver"},
	{"The whole maze; your route, in green · {look}: turn · {select}: back", "El laberinto entero; en verde, tu recorrido · {look}: girar · {select}: volver"},

	// Editor: herramientas
	{"Passages", "Pasos"},
	{"Ways up", "Subidas"},
	{"Start", "Inicio"},
	{"Exit", "Salida"},
	{"Crystals", "Cristales"},
	{"Walls", "Paredes"},
	{"Drag to open a corridor; with the right button, to close it. A click next to a wall removes it or puts it back", "Arrastra para abrir un pasillo; con el botón derecho, para cerrarlo. Un clic junto a una pared la quita o la pone"},
	{"Click: open the way to the floor above · Right button: close it", "Clic: abrir el paso a la planta de encima · Botón derecho: cerrarlo"},
	{"Click, or drag: the player starts here", "Clic, o arrastrar: aquí empieza el jugador"},
	{"Click, or drag: the player wins here", "Clic, o arrastrar: aquí se gana"},
	{"Click, or drag: add · Right button: remove", "Clic, o arrastrar: poner · Botón derecho: quitar"},
	{"Click: add a guard · Drag: move it · Right button: remove it", "Clic: poner un vigilante · Arrastrar: moverlo · Botón derecho: quitarlo"},
	{"Click near a side of the cell, or on ▲ ▼: the door · In the middle: its key · Right button: remove", "Clic junto a un lado de la celda, o en ▲ ▼: la puerta · En el medio: su llave · Botón derecho: quitar"},
	{"Click, or drag: what the walls of the cell are made of · Right button: plain", "Clic, o arrastrar: de qué son las paredes de la celda · Botón derecho: lisas"},
	{"Click: add a stop to its route · Right button: remove it · Drag the guard: move it", "Clic: añadir un punto a su ronda · Botón derecho: quitarlo · Arrastrar el vigilante: moverlo"},
	{"Random", "Al azar"},
	{"Still", "Quieto"},
	{"Route", "De ronda"},

	// Editor: botones y avisos
	{"Undo", "Deshacer"},
	{"Redo", "Rehacer"},
	{"Test · F5", "Probar · F5"},
	{"Save", "Guardar"},
	{"Saved", "Guardado"},
	{"Close", "Salir"},
	{"Floor", "Planta"},
	{"Larger 3D · Tab", "3D en grande · Tab"},
	{"Larger plan · Tab", "Plano en grande · Tab"},
	{"Width", "Ancho"},
	{"Depth", "Fondo"},
	{"Floors", "Plantas"},
	{"Way out", "Camino a la salida"},
	{"Way out · 1 step", "Salida · a 1 paso"},
	{"Way out · {} steps", "Salida · a {} pasos"},
	{"Random passages", "Pasillos al azar"},
	{"Clear", "Vaciar"},
	{"Tip at the start", "Consejo al empezar"},
	{"Type a name here", "Escribe aquí un nombre"},
	{"None", "Ninguno"},
	{"Drag the background: turn · Wheel: zoom", "Arrastrar el fondo: girar · Rueda: acercar"},
	{"Wheel: floor · F6: test from here", "Rueda: planta · F6: probar desde aquí"},
	{"To test from a cell, point at it and press F6", "Para probar desde una celda, pon el ratón encima y pulsa F6"},
	{"There is nothing to test from the exit", "Desde la salida no hay nada que probar"},
	{"It can't be tested yet: {}", "Aún no se puede probar: {}"},
	{"It could not be saved", "No se ha podido guardar"},
	{"No problems: it can be finished", "Sin fallos: se puede terminar"},
	{"Back to the editor", "Volver al editor"},
	{"There are unsaved changes", "Hay cambios sin guardar"},
	{"Save and close", "Guardar y salir"},
	{"Close without saving", "Salir sin guardar"},
	{"Keep editing", "Seguir editando"},

	// Fallos de un nivel
	{"The start and the exit are in the same cell", "El inicio y la salida están en la misma celda"},
	{"There is no way from the start to the exit", "No hay camino del inicio a la salida"},
	{"The {} door has no key", "A la puerta {} le falta su llave"},
	{"The {} key opens no door", "La llave {} no abre ninguna puerta"},
	{"The {} key can't be reached", "No se puede llegar a la llave {}"},
	{"There is a crystal that can't be reached", "Hay un cristal al que no se llega"},
	{"There are {} crystals that can't be reached", "Hay {} cristales a los que no se llega"},
	{"Guard {} is at the start", "El vigilante {} está en el inicio"},
	{"Guard {} is too close to the start", "El vigilante {} está pegado al inicio"},
	{"Guard {} stands still in the only way to the exit", "El vigilante {} no se mueve del único camino a la salida"},
	{"Guard {} has no stops in its route", "El vigilante {} no tiene puntos en su ronda"},
	{"Guard {} can't reach a stop of its route", "El vigilante {} no puede llegar a un punto de su ronda"},

	// Ficheros de nivel mal escritos
	{"Line {}: {}", "Línea {}: {}"},
	{"a number was expected instead of '{}'", "se esperaba un número y pone «{}»"},
	{"the file has to begin with '{}'", "el fichero tiene que empezar por «{}»"},
	{"'{}' is not understood", "no se entiende «{}»"},
	{"'{}' is repeated", "«{}» está repetido"},
	{"the file is empty", "el fichero está vacío"},
	{"gravity is 'yes' or 'no'", "la gravedad («gravity») es «yes» o «no»"},
	{"the drawing is missing ('floor 1')", "falta el dibujo («floor 1»)"},
	{"floors are numbered in order, from 1", "las plantas se numeran seguidas, desde la 1"},
	{"the drawing is not complete: each cell is '+---' wide and two lines high", "el dibujo no está completo: cada celda son «+---» de ancho y dos líneas de alto"},
	{"size not allowed: from {} to {} wide and deep, up to {} floors and {} cells in all", "medidas no admitidas: de {} a {} de ancho y de fondo, hasta {} plantas y {} celdas en total"},
	{"all the floors have to be the same size", "todas las plantas tienen que medir lo mismo"},
	{"this line is longer than the first one of the drawing", "esta línea es más larga que la primera del dibujo"},
	{"door {} is there twice", "la puerta {} está dos veces"},
	{"guard {} is there twice", "el vigilante {} está dos veces"},
	{"key {} is there twice", "la llave {} está dos veces"},
	{"there is no floor above to climb to", "no hay planta encima a la que subir"},
	{"there are two things in the same cell", "hay dos cosas en la misma celda"},
	{"there is no floor with that number", "no hay ninguna planta con ese número"},
	{"one line of letters is needed for each row of cells", "hace falta una línea de letras por cada fila de celdas"},
	{"one letter is needed for each cell", "hace falta una letra por celda"},
	{"there are no '{}' walls", "no hay paredes «{}»"},
	{"a stop of the route is outside the maze", "un punto de la ronda se sale del laberinto"},
	{"a guard is 'random', 'still' or on a 'route'", "un vigilante va al azar («random»), quieto («still») o de ronda («route»)"},
	{"that guard is not in the drawing", "ese vigilante no está en el dibujo"},
	{"there has to be one start (S), and only one", "tiene que haber un inicio (S), y solo uno"},
	{"there has to be one exit (E), and only one", "tiene que haber una salida (E), y solo una"},

	// Los niveles del juego (level.cpp)
	{"First steps", "Primeros pasos"},
	{"You fly here. Look for the golden light: it is the exit.", "Aquí vuelas. Busca la luz dorada: es la salida."},
	{"The ladder", "La escalera"},
	{"You have weight here. {up} climbs the ladders; {down} goes down.", "Aquí pesas. {up} sube por las escaleras; {down} baja."},
	{"Three dimensions", "Tres dimensiones"},
	{"The keys below light up where there is a way.", "Abajo se enciende por dónde hay paso."},
	{"Four floors", "Cuatro plantas"},
	{"Step on a hatch and you fall. It doesn't hurt.", "Si pisas una trampilla, te caes. No duele."},
	{"The duct", "El conducto"},
	{"{map} opens the map. Each zone has its own walls and, there, its own color.", "{map} abre el mapa. Cada zona tiene su pared y, ahí, su color."},
	{"The basement", "El sótano"},
	{"The crystals are in the dead ends.", "Los cristales están en los callejones sin salida."},
	{"The factory", "La fábrica"},
	{"{hint} shows the way for a moment, but adds 15 seconds.", "{hint} enseña el camino un momento, pero suma 15 segundos."},
	{"The swarm", "El enjambre"},
	{"Change how you see the walls with {view}.", "Cambia la forma de ver las paredes con {view}."},
	{"Catacombs", "Catacumbas"},
	{"Each star can be won in a different run.", "Cada estrella se puede ganar en una partida distinta."},
	{"Straight line", "Línea recta"},
	{"The corridor narrows in the distance: try the DOOM view.", "A lo lejos el pasillo se cierra: prueba la vista DOOM."},
	{"The tower", "La torre"},
	{"Look at the map before you climb.", "Mira el mapa antes de subir."},
	{"The cube", "El cubo"},
	{"The biggest one: a thousand cells.", "El más grande: mil celdas."},
	{"The patrol", "La ronda"},
	{"A red light is on patrol. If it sees you in a straight line, it follows you. Run!", "Una luz roja patrulla. Si te ve en línea recta, te sigue. ¡Corre!"},
	{"The night watch", "El sereno"},
	{"Listen: the hum comes from the side it would reach you from.", "Escucha: el zumbido viene por el lado por el que llegaría."},
	{"The escape", "La fuga"},
	{"In long corridors they see you from afar. Turn corners.", "En los pasillos largos te ven de lejos. Dobla esquinas."},
	{"The key", "La llave"},
	{"The violet door opens with the violet key. Find it.", "La puerta violeta se abre con la llave violeta. Búscala."},
	{"Two locks", "Dos cerrojos"},
	{"Each key is before its door. {hint} leads to the next one.", "Cada llave está antes de su puerta. {hint} lleva a la que toca."},
	{"The vault", "La cámara"},
	{"If they catch you, you keep the keys and the doors stay open.", "Si te atrapan, conservas las llaves y las puertas siguen abiertas."},
};

} // namespace

void setLanguage(Language language) {
	currentLanguage = language;
}

const char* tr(const char* english) {
	if (currentLanguage == Language::Spanish) {
		if (const auto found = kSpanish.find(english); found != kSpanish.end()) {
			return found->second;
		}
	}
	return english; // también si falta la traducción: mejor en inglés que nada
}

} // namespace meshmaze
