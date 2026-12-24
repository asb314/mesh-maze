#include "app/hud.h"

#include "app/palette.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace meshmaze {

namespace {

// A qué dirección del laberinto se parece más una flecha cualquiera.
int nearestDirection(const Vec3& arrow) {
	int axis = 0;
	for (int i = 1; i < 3; ++i) {
		if (std::abs(arrow[i]) > std::abs(arrow[axis])) {
			axis = i;
		}
	}
	return axis * 2 + (arrow[axis] < 0 ? 1 : 0);
}

// Una llave tumbada, de 30 unidades de largo. `x` es su izquierda e `y`, su centro.
void drawKeyIcon(Canvas& canvas, float x, float y, const Rgba& color) {
	canvas.fillRect({x, y - 7, 14, 14}, color, 7);
	canvas.fillRect({x + 4, y - 3, 6, 6}, palette::kDark, 3);
	canvas.fillRect({x + 13, y - 2, 17, 4}, color);
	canvas.fillRect({x + 21, y + 2, 3, 5}, color);
	canvas.fillRect({x + 27, y + 2, 3, 6}, color);
}

// Etiqueta sobre un punto del laberinto, con lo lejos que está. Fuera de la pantalla se pega al borde.
void drawMarker(Canvas& canvas, const Camera& camera, const Vec3& point, const char* name, const Rgba& color) {
	const Matrix matrix = Renderer::viewProjection(camera, canvas.width() / Canvas::kHeight);
	const auto project = [&](int row) {
		return matrix[row] * point[0] + matrix[row + 4] * point[1] + matrix[row + 8] * point[2] + matrix[row + 12];
	};
	// Posición en la pantalla, de -1 a 1. Con w negativa está detrás de la cámara.
	const double w = project(3);
	double x = project(0) / std::max(std::abs(w), 1e-6);
	double y = project(1) / std::max(std::abs(w), 1e-6);
	// Margen: a los lados, media etiqueta; en vertical más, para que no la tapen el marcador ni las teclas.
	const double sideLimit = 1 - 130 / canvas.width();
	const double reach = std::max(std::abs(x) / sideLimit, std::abs(y) / 0.74);
	if (reach > 1 || w < 0) {
		x /= std::max(reach, 1e-6);
		y /= std::max(reach, 1e-6);
	}
	char text[48];
	std::snprintf(text, sizeof(text), "%s · %.1f", name, length(point - camera.eye));
	const float centerX = static_cast<float>((x + 1) / 2) * canvas.width();
	const float centerY = static_cast<float>((1 - y) / 2) * Canvas::kHeight;
	const Rect box = {centerX - 52, centerY - 12, 104, 24};
	canvas.fillRect(box, color, 12);
	canvas.drawTextIn(box, text, 15, palette::kDark);
}

} // namespace

std::string formatTime(double seconds, bool withTenths) {
	const int tenths = static_cast<int>(seconds * 10);
	char text[32];
	if (withTenths) {
		std::snprintf(text, sizeof(text), "%d:%02d.%d", tenths / 600, tenths / 10 % 60, tenths % 10);
	} else {
		std::snprintf(text, sizeof(text), "%d:%02d", tenths / 600, tenths / 10 % 60);
	}
	return text;
}

void drawStars(Canvas& canvas, unsigned stars, float size, float x, float y) {
	const float step = size * 1.15f;
	float left = x - step;
	for (const unsigned star : {StarExit, StarCrystals, StarTime}) {
		const bool isWon = (stars & star) != 0;
		canvas.drawText(isWon ? "★" : "☆", size, left, y, isWon ? palette::kGold : palette::kTextOff, Align::Center);
		left += step;
	}
}

void drawStatus(Canvas& canvas, const Session& session, const std::string& fullTitle) {
	const float right = canvas.width() - 20;
	const float middle = canvas.width() / 2;
	const std::string title = canvas.shorten(fullTitle, 20, middle - 130); // sin llegar al reloj

	std::string rules = session.hasGravity() ? "Con gravedad" : "Volando";
	if (const std::size_t guards = session.guards().size(); guards > 0) {
		rules += guards == 1 ? " · 1 vigilante" : " · " + std::to_string(guards) + " vigilantes";
	}
	const float textWidth = std::max(canvas.textWidth(title, 20), canvas.textWidth(rules, 15));
	canvas.fillRect({14, 12, std::max(150.0f, textWidth + 28), 58}, palette::kPanel, 10);
	canvas.drawText(title, 20, 28, 15, palette::kText);
	canvas.drawText(rules, 15, 28, 43, palette::kTextDim);

	// El reloj deja de estar en blanco cuando se pierde la estrella del tiempo.
	const bool isLate = session.seconds() > session.targetSeconds();
	canvas.fillRect({middle - 75, 12, 150, 58}, palette::kPanel, 10);
	const Rgba& timeColor = isLate ? palette::kTextDim : palette::kText;
	canvas.drawText(formatTime(session.seconds()), 26, middle, 9, timeColor, Align::Center);
	const std::string target = (isLate ? "☆ " : "★ ") + formatTime(session.targetSeconds());
	canvas.drawText(target, 15, middle, 43, isLate ? palette::kTextOff : palette::kGold, Align::Center);

	const int total = static_cast<int>(session.crystals().size());
	const std::string crystals = std::to_string(session.takenCount()) + " / " + std::to_string(total);
	canvas.fillRect({right - 134, 12, 140, 58}, palette::kPanel, 10);
	canvas.drawText("◆", 26, right - 112, 20, palette::kCyan, Align::Center);
	const Rgba& crystalColor = session.takenCount() == total ? palette::kGold : palette::kText;
	canvas.drawText(crystals, 24, right - 18, 22, crystalColor, Align::Right);

	// Al lado, una llave por puerta: apagada mientras no se tenga.
	const int count = static_cast<int>(session.locks().size());
	if (count > 0) {
		const float width = static_cast<float>(count) * 38 + 14;
		const float left = right - 142 - width;
		canvas.fillRect({left, 12, width, 58}, palette::kPanel, 10);
		for (int i = 0; i < count; ++i) {
			Rgba color = palette::lockRgba(session.locks()[i].color);
			color.a = session.locks()[i].hasKey ? 1 : 0.3f;
			drawKeyIcon(canvas, left + 11 + static_cast<float>(i) * 38, 41, color);
		}
	}
}

void drawExitMarker(Canvas& canvas, const Session& session, const Camera& camera) {
	const Vec3 exit = centerOf(session.maze().cellOf(session.maze().exit));
	drawMarker(canvas, camera, exit, "salida", palette::kGold);
}

void drawGuardMarkers(Canvas& canvas, const Session& session, const Camera& camera) {
	for (const Guard& guard : session.guards()) {
		if (guard.isChasing()) {
			drawMarker(canvas, camera, guard.position() + Vec3{0, 0.36, 0}, "te sigue", palette::kRed); // encima
		}
	}
}

std::array<std::string, 6> moveLabels(const Gamepad& gamepad, bool useGamepad) {
	if (!useGamepad) {
		return {"W", "A", "S", "D", "Espacio ↑", "Mayús ↓"};
	}
	return {
		"↑",
		"←",
		"↓",
		"→",
		gamepad.nameOf(SDL_GAMEPAD_BUTTON_SOUTH) + " subir",
		gamepad.nameOf(SDL_GAMEPAD_BUTTON_EAST) + " bajar",
	};
}

void drawKeyLights(Canvas& canvas, const Session& session, const std::array<std::string, 6>& labels) {
	// Al andar solo cuenta hacia dónde se mira en horizontal.
	const double pitch = session.hasGravity() ? 0 : session.look().pitch;
	const Basis basis = basisOf({session.look().yaw, pitch});
	const int forward = nearestDirection(basis.forward);
	const int right = nearestDirection(basis.right);
	// Hacia dónde sigue el camino bueno, si hay una pista en marcha.
	int hinted = -1;
	if (session.isHintVisible()) {
		const std::vector<int> path = session.hintPath();
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			// path[0] es la celda actual. Si ya se está en la meta, no hay más.
			if (path.size() > 1 && session.maze().neighborOf(session.currentCell(), direction) == path[1]) {
				hinted = direction;
			}
		}
	}
	struct Key {
		const std::string& label;
		int direction;
		float width;
	};
	const std::array<Key, 6> keys = {{
		{labels[0], forward, 40},
		{labels[1], oppositeOf(right), 40},
		{labels[2], oppositeOf(forward), 40},
		{labels[3], right, 40},
		{labels[4], Up, 104},
		{labels[5], Down, 92},
	}};
	float total = 0;
	for (const Key& key : keys) {
		total += key.width + 8;
	}
	float x = (canvas.width() - total + 8) / 2;
	const float y = Canvas::kHeight - 54;
	canvas.fillRect({x - 12, y - 8, total + 16, 52}, palette::kPanel, 12);
	for (const Key& key : keys) {
		const bool isOpen = session.maze().hasLink(session.currentCell(), key.direction);
		const bool isCrossed = session.hasCrossed(session.currentCell(), key.direction);
		Rgba background = isCrossed ? palette::kGreen : isOpen ? palette::kText : palette::kButton;
		int door = -1; // la puerta cerrada que hay en esa dirección
		for (int i = 0; i < static_cast<int>(session.locks().size()); ++i) {
			const Lock& lock = session.locks()[i];
			const int beyond = session.maze().neighborOf(lock.cell, lock.direction);
			const bool isHere = session.currentCell() == lock.cell && key.direction == lock.direction;
			const bool isBehind = session.currentCell() == beyond && key.direction == oppositeOf(lock.direction);
			if (!lock.isOpen && (isHere || isBehind)) {
				door = i;
				background = palette::lockRgba(lock.color);
			}
		}
		if (key.direction == hinted) {
			background = palette::kGold;
		}
		const Rect box = {x, y, key.width, 36};
		canvas.fillRect(box, background, 7);
		if (door >= 0) {
			// Hueca, para no confundirla con un paso abierto.
			canvas.fillRect({box.x + 3, box.y + 3, box.w - 6, box.h - 6}, palette::kDark, 5);
			canvas.drawTextIn(box, key.label, 18, background);
		} else {
			canvas.drawTextIn(box, key.label, 18, isOpen ? palette::kDark : palette::kTextOff);
		}
		x += key.width + 8;
	}
}

void drawNotice(Canvas& canvas, const std::string& text, float y, float opacity) {
	const float width = canvas.textWidth(text, 20) + 44;
	Rgba background = palette::kPanel;
	Rgba color = palette::kText;
	background.a *= opacity;
	color.a *= opacity;
	const Rect box = {(canvas.width() - width) / 2, y, width, 42};
	canvas.fillRect(box, background, 12);
	canvas.drawTextIn(box, text, 20, color);
}

} // namespace meshmaze
