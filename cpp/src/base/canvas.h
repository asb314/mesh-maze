#pragma once

#include "base/gl.h"

#include <SDL3_ttf/SDL_ttf.h>

#include <array>
#include <functional>
#include <map>
#include <string>
#include <utility>

namespace meshmaze {

enum class Align { Left, Center, Right };

struct Rect {
	float x = 0;
	float y = 0;
	float w = 0;
	float h = 0;

	bool contains(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

struct Rgba {
	float r, g, b, a = 1;
};

// Dibujo en 2D para menús y marcador: rectángulos y texto.
// Las medidas no son píxeles, sino «unidades»: la ventana mide siempre 720 de alto, sea cual sea su
// tamaño real. Así la interfaz crece con la ventana sin tener que hacer cuentas. Con setZoom, mide menos, y todo sale más grande.
class Canvas {
public:
	static constexpr float kHeight = 720;

	Canvas();
	~Canvas();
	Canvas(const Canvas&) = delete;
	Canvas& operator=(const Canvas&) = delete;

	// Al principio de cada fotograma, después del 3D. Recibe la ventana en píxeles.
	void begin(int pixelWidth, int pixelHeight);
	float width() const { return m_width / m_scale; }
	float height() const { return kHeight / m_zoom; }
	// Lo que se dibuje desde ahora, hasta el próximo begin, sale tantas veces más grande.
	void setZoom(float zoom);
	float scale() const { return m_scale; } // píxeles por unidad

	void fillRect(const Rect& rect, const Rgba& color, float radius = 0);
	// Mientras haya uno puesto, cada rectángulo se dibuja con sus puntos donde él diga (los círculos, enteros, con su centro). Vacío, lo quita.
	using Warp = std::function<std::array<float, 2>(float, float)>;
	void setWarp(const Warp& warp) { m_warp = warp; }
	// Una punta de flecha: su centro, lo que hay de él a la punta, y hacia dónde señala, que mide uno en total.
	void fillArrow(float x, float y, float size, float aimX, float aimY, const Rgba& color);
	// Una figura de cuatro lados, sin entrantes: sus puntos, en orden, dando la vuelta.
	void fillQuad(std::array<std::array<float, 2>, 4> points, const Rgba& color);
	// Una barra de un punto a otro, así de gruesa. Se alarga `extra` por cada punta.
	void fillBar(const std::array<float, 2>& from, const std::array<float, 2>& to, float thickness, const Rgba& color, float extra = 0);
	// Un triángulo de lados iguales, con la punta hacia arriba: su centro, y lo que hay de él a cada punta.
	void fillTriangle(float x, float y, float size, const Rgba& color);
	// La ventana entera, con otro programa de sombreadores: el de vértices tiene que ser kCanvasVertex (canvas_shaders.h).
	void drawEffect(const ShaderProgram& program);
	// Dibuja una línea de texto. `x` es su izquierda, su centro o su derecha, según `align`.
	void drawText(const std::string& text, float size, float x, float y, const Rgba& color, Align align = Align::Left);
	// Centrado en un rectángulo, en horizontal y en vertical.
	void drawTextIn(const Rect& rect, const std::string& text, float size, const Rgba& color);
	float textWidth(const std::string& text, float size);
	// El texto, cortado con puntos suspensivos si no cabe en ese ancho.
	std::string shorten(const std::string& text, float size, float width);

private:
	// Un texto ya convertido en imagen, en píxeles.
	struct TextImage {
		GLuint texture = 0;
		int width = 0;
		int height = 0;
	};

	TTF_Font* fontOf(int pixelSize);
	const TextImage& imageOf(const std::string& text, float size);
	void clearImages();
	void clearFonts();

	Warp m_warp;
	ShaderProgram m_program;
	GLuint m_array = 0;
	std::string m_fontPath;
	std::string m_symbolPath; // fuente de reserva para las estrellas y las flechas
	std::map<int, TTF_Font*> m_fonts; // por tamaño
	std::map<int, TTF_Font*> m_symbols;
	std::map<std::pair<int, std::string>, TextImage> m_images; // textos ya dibujados, para no repetirlos
	float m_width = 1;
	float m_height = 1;
	float m_scale = 1;
	float m_zoom = 1;
	float m_fitted = 1; // m_scale, sin contar m_zoom
};

} // namespace meshmaze
