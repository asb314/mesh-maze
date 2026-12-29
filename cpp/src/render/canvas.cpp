#include "render/canvas.h"

#include "render/shaders.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace meshmaze {

namespace {

constexpr std::size_t kMaxImages = 300;

// El juego usa fuentes del sistema: la primera de la lista que exista.
std::string firstExisting(std::initializer_list<const char*> paths) {
	for (const char* path : paths) {
		if (SDL_GetPathInfo(path, nullptr)) {
			return path;
		}
	}
	return "";
}

} // namespace

Canvas::Canvas()
	: m_program(std::string(shaders::kVersion) + shaders::kCanvasVertex, std::string(shaders::kVersion) + shaders::kCanvasFragment),
	  m_maskProgram(std::string(shaders::kVersion) + shaders::kCanvasVertex, std::string(shaders::kVersion) + shaders::kMaskFragment) {
	glGenVertexArrays(1, &m_array); // vacío, pero OpenGL exige tener uno puesto para dibujar
	m_fontPath = firstExisting({
		"C:/Windows/Fonts/seguisb.ttf",
		"C:/Windows/Fonts/segoeui.ttf",
		"C:/Windows/Fonts/arial.ttf",
		"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
		"/usr/share/fonts/TTF/DejaVuSans.ttf",
		"/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
	});
	m_symbolPath = firstExisting({
		"C:/Windows/Fonts/seguisym.ttf",
		"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
	});
	if (m_fontPath.empty()) {
		SDL_Log("No font was found: the text will not be seen.");
	}
}

Canvas::~Canvas() {
	clearImages();
	clearFonts();
	glDeleteVertexArrays(1, &m_array);
}

void Canvas::clearFonts() {
	for (const auto& [size, font] : m_fonts) {
		TTF_CloseFont(font);
	}
	for (const auto& [size, font] : m_symbols) {
		TTF_CloseFont(font);
	}
	m_fonts.clear();
	m_symbols.clear();
}

void Canvas::begin(int pixelWidth, int pixelHeight) {
	m_width = static_cast<float>(pixelWidth);
	m_height = static_cast<float>(pixelHeight);
	if (m_scale != m_height / kHeight) {
		// Otro tamaño de ventana, otros tamaños de letra: los de antes ya no sirven.
		m_scale = m_height / kHeight;
		clearImages();
		clearFonts();
	}
	glDisable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // transparencia normal
	glActiveTexture(GL_TEXTURE0);
	glBindVertexArray(m_array);
	m_program.use();
	m_program.set("viewport", m_width, m_height);
	m_program.set("letters", 0);
}

void Canvas::fillRect(const Rect& place, const Rgba& color, float radius) {
	Rect rect = place;
	if (m_warp && 2 * radius < std::min(rect.w, rect.h)) {
		fillQuad({m_warp(rect.x, rect.y), m_warp(rect.x + rect.w, rect.y), m_warp(rect.x + rect.w, rect.y + rect.h), m_warp(rect.x, rect.y + rect.h)}, color);
		return;
	}
	if (m_warp) {
		const auto [x, y] = m_warp(rect.x + rect.w / 2, rect.y + rect.h / 2);
		rect.x = x - rect.w / 2;
		rect.y = y - rect.h / 2;
	}
	m_program.set("box", rect.x * m_scale, rect.y * m_scale, rect.w * m_scale, rect.h * m_scale);
	m_program.set("color", color.r, color.g, color.b, color.a);
	m_program.set("radius", radius * m_scale);
	m_program.set("shape", 0);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void Canvas::fillArrow(float x, float y, float size, float aimX, float aimY, const Rgba& color) {
	const float half = size * m_scale + 1; // sitio para que el borde salga suave
	m_program.set("box", x * m_scale - half, y * m_scale - half, 2 * half, 2 * half);
	m_program.set("color", color.r, color.g, color.b, color.a);
	m_program.set("aim", aimX, aimY);
	m_program.set("shape", 2);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void Canvas::fillQuad(std::array<std::array<float, 2>, 4> points, const Rgba& color) {
	float area = 0;
	for (std::size_t i = 0; i < points.size(); ++i) {
		const auto& next = points[(i + 1) % points.size()];
		area += points[i][0] * next[1] - next[0] * points[i][1];
	}
	if (area < 0) { // siempre en el mismo sentido: así se sabe qué lado de cada borde es el de dentro
		std::reverse(points.begin(), points.end());
	}
	std::array<float, 8> ends;
	float low[2] = {m_width, m_height};
	float high[2] = {0, 0};
	for (std::size_t i = 0; i < points.size(); ++i) {
		for (int axis = 0; axis < 2; ++axis) {
			const float place = points[i][axis] * m_scale;
			ends[2 * i + axis] = place;
			low[axis] = std::min(low[axis], place - 1); // sitio para que el borde salga suave
			high[axis] = std::max(high[axis], place + 1);
		}
	}
	m_program.set("box", low[0], low[1], high[0] - low[0], high[1] - low[1]);
	m_program.set("color", color.r, color.g, color.b, color.a);
	m_program.setList("ends", ends.data(), 2);
	m_program.set("shape", 4);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void Canvas::fillBar(const std::array<float, 2>& from, const std::array<float, 2>& to, float thickness, const Rgba& color, float extra) {
	const float wayX = to[0] - from[0];
	const float wayY = to[1] - from[1];
	const float span = std::hypot(wayX, wayY);
	if (span <= 0) {
		return;
	}
	const float alongX = wayX / span * extra;
	const float alongY = wayY / span * extra;
	const float acrossX = -wayY / span * thickness / 2;
	const float acrossY = wayX / span * thickness / 2;
	fillQuad({{{from[0] - alongX + acrossX, from[1] - alongY + acrossY}, {to[0] + alongX + acrossX, to[1] + alongY + acrossY}, {to[0] + alongX - acrossX, to[1] + alongY - acrossY}, {from[0] - alongX - acrossX, from[1] - alongY - acrossY}}}, color);
}

void Canvas::fillTriangle(float x, float y, float size, const Rgba& color) {
	const float half = size * m_scale + 1; // sitio para que el borde salga suave
	m_program.set("box", x * m_scale - half, y * m_scale - half, 2 * half, 2 * half);
	m_program.set("color", color.r, color.g, color.b, color.a);
	m_program.set("shape", 3);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void Canvas::drawMask(float share, double seconds) {
	if (share <= 0) {
		return;
	}
	m_maskProgram.use();
	m_maskProgram.set("viewport", m_width, m_height);
	m_maskProgram.set("box", 0.0f, 0.0f, m_width, m_height);
	m_maskProgram.set("share", share);
	m_maskProgram.set("time", static_cast<float>(seconds));
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	m_program.use();
}

void Canvas::drawText(const std::string& text, float size, float x, float y, const Rgba& color, Align align) {
	const TextImage& image = imageOf(text, size);
	if (image.texture == 0) {
		return;
	}
	const auto width = static_cast<float>(image.width);
	float left = x * m_scale;
	if (align == Align::Center) {
		left -= width / 2;
	} else if (align == Align::Right) {
		left -= width;
	}
	// En píxeles enteros: a medias entre dos, las letras salen borrosas.
	m_program.set("box", std::round(left), std::round(y * m_scale), width, static_cast<float>(image.height));
	m_program.set("color", color.r, color.g, color.b, color.a);
	m_program.set("shape", 1);
	glBindTexture(GL_TEXTURE_2D, image.texture);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void Canvas::drawTextIn(const Rect& rect, const std::string& text, float size, const Rgba& color) {
	const float height = static_cast<float>(imageOf(text, size).height) / m_scale;
	drawText(text, size, rect.x + rect.w / 2, rect.y + (rect.h - height) / 2, color, Align::Center);
}

float Canvas::textWidth(const std::string& text, float size) {
	return static_cast<float>(imageOf(text, size).width) / m_scale;
}

std::string Canvas::shorten(const std::string& text, float size, float width) {
	TTF_Font* font = fontOf(static_cast<int>(std::lround(size * m_scale)));
	const int limit = static_cast<int>(width * m_scale);
	int measured = 0;
	std::size_t fitting = 0; // letras que caben, en bytes
	if (!font || !TTF_MeasureString(font, text.c_str(), 0, limit, &measured, &fitting) || fitting >= text.size()) {
		return text;
	}
	const int room = std::max(0, limit - static_cast<int>(textWidth("…", size) * m_scale));
	TTF_MeasureString(font, text.c_str(), 0, room, &measured, &fitting);
	return text.substr(0, fitting) + "…";
}

TTF_Font* Canvas::fontOf(int pixelSize) {
	const auto found = m_fonts.find(pixelSize);
	if (found != m_fonts.end()) {
		return found->second;
	}
	TTF_Font* font = TTF_OpenFont(m_fontPath.c_str(), static_cast<float>(pixelSize));
	if (!font) {
		return nullptr;
	}
	if (TTF_Font* symbols = TTF_OpenFont(m_symbolPath.c_str(), static_cast<float>(pixelSize))) {
		TTF_AddFallbackFont(font, symbols);
		m_symbols[pixelSize] = symbols;
	}
	m_fonts[pixelSize] = font;
	return font;
}

// SDL_ttf escribe el texto en una imagen en blanco; el color se le da al dibujarla.
const Canvas::TextImage& Canvas::imageOf(const std::string& text, float size) {
	const int pixelSize = std::max(6, static_cast<int>(std::lround(size * m_scale)));
	const auto key = std::make_pair(pixelSize, text);
	const auto found = m_images.find(key);
	if (found != m_images.end()) {
		return found->second;
	}
	if (m_images.size() >= kMaxImages) {
		clearImages(); // el reloj crea textos nuevos cada segundo: no se guardan para siempre
	}
	TextImage image;
	TTF_Font* font = text.empty() ? nullptr : fontOf(pixelSize);
	SDL_Surface* written = font ? TTF_RenderText_Blended(font, text.c_str(), 0, {255, 255, 255, 255}) : nullptr;
	SDL_Surface* pixels = written ? SDL_ConvertSurface(written, SDL_PIXELFORMAT_RGBA32) : nullptr;
	if (pixels) {
		image.width = pixels->w;
		image.height = pixels->h;
		glGenTextures(1, &image.texture);
		glBindTexture(GL_TEXTURE_2D, image.texture);
		glPixelStorei(GL_UNPACK_ROW_LENGTH, pixels->pitch / 4);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, pixels->w, pixels->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels->pixels);
		glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}
	SDL_DestroySurface(pixels);
	SDL_DestroySurface(written);
	return m_images[key] = image;
}

void Canvas::clearImages() {
	for (const auto& [key, image] : m_images) {
		glDeleteTextures(1, &image.texture);
	}
	m_images.clear();
}

} // namespace meshmaze
