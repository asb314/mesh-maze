#include "base/window_size.h"

#include <algorithm>

namespace meshmaze {

WindowSize roomFor(SDL_Window* window) {
	SDL_Rect screen;
	if (!SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(window), &screen)) {
		return {1280, 720};
	}
	int top = 0;
	int left = 0;
	int bottom = 0;
	int right = 0;
	SDL_GetWindowBordersSize(window, &top, &left, &bottom, &right); // si no se sabe, se quedan en 0
	return {screen.w - left - right, screen.h - top - bottom};
}

void resizeWindow(SDL_Window* window, const WindowSize& size) {
	if (SDL_GetWindowFlags(window) & SDL_WINDOW_MAXIMIZED) {
		SDL_RestoreWindow(window);
	}
	const WindowSize room = roomFor(window);
	SDL_SetWindowSize(window, std::min(size.width, room.width), std::min(size.height, room.height));
	const int middle = SDL_WINDOWPOS_CENTERED_DISPLAY(SDL_GetDisplayForWindow(window));
	SDL_SetWindowPosition(window, middle, middle);
	SDL_SyncWindow(window);
}

std::optional<WindowSize> readWindowSize(SDL_Window* window) {
	if (SDL_GetWindowFlags(window) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED)) {
		return std::nullopt;
	}
	WindowSize size = {};
	SDL_GetWindowSize(window, &size.width, &size.height);
	return size;
}

bool isFullscreen(SDL_Window* window) {
	return (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
}

} // namespace meshmaze
