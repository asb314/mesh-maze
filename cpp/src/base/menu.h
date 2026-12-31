#pragma once

#include "base/canvas.h"

#include <functional>
#include <string>
#include <vector>

namespace meshmaze {

// Una opción de un menú. Hay dos clases:
// - un botón, con `pick`: se elige con Intro o con un clic;
// - un ajuste, con `value` y `change`: se cambia con las flechas izquierda y derecha o con un clic.
struct MenuItem {
	std::string label = {};
	std::function<void()> pick = {};
	std::string value = {};
	std::function<void(int)> change = {}; // recibe -1 o 1
	bool enabled = true;
	Rect rect = {}; // dónde está; lo rellenan placeRows y placeCards
};

// Lista de opciones que se maneja con el teclado o con el ratón.
class Menu {
public:
	// Con más de una columna, las flechas izquierda y derecha pasan de una opción a otra.
	void setItems(std::vector<MenuItem> items, int columns = 1);
	const std::vector<MenuItem>& items() const { return m_items; }
	int selected() const { return m_selected; }
	void select(int index) { m_selected = index; }

	// Estas cuatro devuelven true si ha pasado algo, para que suene.
	bool move(int columns, int rows);
	bool pick();
	bool hover(float x, float y);
	bool click(float x, float y);

	// Reparten las opciones por la pantalla, centradas en `centerX`. Las `loose` últimas se colocan aparte, con `place`.
	void placeRows(float centerX, float top, float width, float bottom = Canvas::kHeight - 8, int loose = 0);
	// Lo mismo, en dos columnas; se recorren enteras, primero una y luego la otra.
	void placeTwoColumns(float centerX, float top, float width, float bottom = Canvas::kHeight - 8, int loose = 0);
	void placeCards(float centerX, float top, float cardWidth, float cardHeight);
	void place(int index, const Rect& rect) { m_items[index].rect = rect; } // una suelta
	void drawRows(Canvas& canvas) const;
	// Las letras de las filas, tantas veces más grandes. Un texto que no quepa, solo lo que quepa.
	void setTextScale(float scale) { m_textScale = scale; }

private:
	float fitText(Canvas& canvas, const std::string& text, const Rect& rect, float room) const;

	std::vector<MenuItem> m_items;
	float m_textScale = 1;
	int m_columns = 1;
	int m_selected = 0;
};

} // namespace meshmaze
