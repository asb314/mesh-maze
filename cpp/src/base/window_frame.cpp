#include "base/window_frame.h"

#include "base/canvas.h"

#include <algorithm>

namespace meshmaze {

float WindowFrame::scale() const {
	return isEmpty() ? 1 : static_cast<float>(height) / Canvas::kHeight;
}

SDL_FPoint WindowFrame::toCanvas(SDL_Window* window, float x, float y) const {
	const float density = SDL_GetWindowPixelDensity(window);
	return {x * density / scale(), (y * density - static_cast<float>(band)) / scale()};
}

WindowFrame frameOf(SDL_Window* window) {
	int width = 0;
	int height = 0;
	SDL_GetWindowSizeInPixels(window, &width, &height);
	const int shown = std::min(height, width * 3 / 4);
	return {width, shown, (height - shown) / 2};
}

} // namespace meshmaze
