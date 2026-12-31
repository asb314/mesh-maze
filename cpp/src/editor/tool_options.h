#pragma once

#include "base/canvas.h"
#include "editor/editor.h"

#include <string>
#include <vector>

namespace meshmaze {

// Los textos de cada herramienta del editor (editor/editor.h) y, en tablas, lo que se puede elegir en ella. De aquí salen los botones de la
// izquierda y la ayuda de abajo.

struct ToolText {
	const char* name;
	const char* help;
};

ToolText textOf(Tool tool);
const char* nameGuard(GuardKind kind);

struct ToolOption {
	int value = 0;		   // lo que se elige: Editor::way, Editor::lock...
	const char* name = ""; // las seguidas que se llaman igual van juntas en una línea, con un botón pequeño cada una
	Rgba color = {0, 0, 0, 0};
	const char* help = nullptr; // sin ella, la de la herramienta
};

inline constexpr int kNoItem = -1;						  // con Tool::Crystal, el cristal; los demás, por su ItemKind
inline constexpr int kFirstCeiling = kMaterialCount; // con Tool::Material, los techos con forma van detrás de las paredes

// En el orden de los botones. Vacía si la herramienta no tiene, o si no son una simple lista: los personajes, los objetos, los sonidos...
std::vector<ToolOption> optionsOf(Tool tool);

// La que tiene elegida la herramienta de ahora, y cómo se elige otra.
int chosenOption(const Editor& editor);
void chooseOption(Editor& editor, int value);

// La ayuda de la opción elegida o, si no tiene, la de la herramienta.
const char* helpOf(const Editor& editor);

} // namespace meshmaze
