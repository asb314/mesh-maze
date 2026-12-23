#include "core/level.h"

namespace meshmaze {

const std::vector<Level>& campaignLevels() {
	// id, nombre, consejo, tamaño, semilla, gravedad, pasillos largos, material, cristales, vigilantes,
	// puertas
	static const std::vector<Level> levels = {
		{"n01", "Primeros pasos", "Aquí vuelas. Busca la luz dorada: es la salida.", 3, "n01", false, false, Material::Brick, 2},
		{"n02", "La escalera", "Aquí pesas. {subir} sube por las escaleras; {bajar} baja.", 3, "n02", true, false, Material::Brick, 2},
		{"n03", "Tres dimensiones", "Abajo se enciende por dónde hay paso.", 4, "n03", false, false, Material::Stone, 3},
		{"n04", "Cuatro plantas", "Si pisas una trampilla, te caes. No duele.", 4, "n04", true, false, Material::Stone, 3},
		{"n05", "El conducto", "{mapa} abre el mapa. Cada zona tiene su pared y, ahí, su color.", 5, "n05", false, true, Material::Mixed, 3},
		{"n06", "El sótano", "Los cristales están en los callejones sin salida.", 5, "n06", true, false, Material::Mixed, 4},
		{"n07", "La fábrica", "{pista} enseña el camino un momento, pero suma 15 segundos.", 6, "n07", true, true, Material::Mixed, 4},
		{"n08", "El enjambre", "Cambia la forma de ver las paredes con {vista}.", 6, "n08", false, false, Material::Mixed, 4},
		{"n09", "Catacumbas", "Cada estrella se puede ganar en una partida distinta.", 7, "n09", true, false, Material::Mixed, 5},
		{"n10", "Línea recta", "A lo lejos el pasillo se cierra: prueba la vista DOOM.", 8, "n10", false, true, Material::Mixed, 5},
		{"n11", "La torre", "Mira el mapa antes de subir.", 8, "n11", true, false, Material::Mixed, 5},
		{"n12", "El cubo", "El más grande: mil celdas.", 10, "n12", false, false, Material::Mixed, 6},
		{"n13", "La ronda", "Una luz roja patrulla. Si te ve en línea recta, te sigue. ¡Corre!", 5, "n132", false, false, Material::Mixed, 3, 1},
		{"n14", "El sereno", "Escucha: el zumbido viene por el lado por el que llegaría.", 6, "n14f", true, false, Material::Mixed, 3, 2},
		{"n15", "La fuga", "En los pasillos largos te ven de lejos. Dobla esquinas.", 8, "n15", false, true, Material::Mixed, 4, 3},
		{"n16", "La llave", "La puerta violeta se abre con la llave violeta. Búscala.", 5, "n16e", false, false, Material::Mixed, 3, 0, 1},
		{"n17", "Dos cerrojos", "Cada llave está antes de su puerta. {pista} lleva a la que toca.", 6, "n17i", true, false, Material::Mixed, 3, 0, 2},
		{"n18", "La cámara", "Si te atrapan, conservas las llaves y las puertas siguen abiertas.", 7, "n18b", false, false, Material::Mixed, 4, 2, 3},
	};
	return levels;
}

} // namespace meshmaze
