#include "view/icons.h"

#include "view/palette.h"

namespace meshmaze {

void drawLockShape(Canvas& canvas, float x, float y, float radius, int lock, const Rgba& color) {
	if (lock == 1) {
		canvas.fillTriangle(x, y + 0.2f * radius, 1.4f * radius, color);
		return;
	}
	const float half = lock == 2 ? 0.88f * radius : radius;
	canvas.fillRect({x - half, y - half, 2 * half, 2 * half}, color, lock == 2 ? 0 : radius);
}

namespace {

void drawKeyIcon(Canvas& canvas, float x, float y, int lock, const Rgba& color, float size) {
	const auto fill = [&](float left, float top, float width, float height) {
		canvas.fillRect({x + left * size, y + top * size, width * size, height * size}, color);
	};
	drawLockShape(canvas, x + 7 * size, y, 8 * size, lock, color);
	drawLockShape(canvas, x + 7 * size, y, 3.2f * size, lock, palette::kDark);
	fill(13, -2, 17, 4);
	fill(21, 2, 3, 5);
	fill(27, 2, 3, 6);
}

void drawLeverIcon(Canvas& canvas, float x, float y, int lock, const Rgba& color, float size) {
	const auto fill = [&](float left, float top, float width, float height, float radius) {
		canvas.fillRect({x + left * size, y + top * size, width * size, height * size}, color, radius * size);
	};
	fill(3, 6, 24, 6, 1.5f); // la caja
	for (int part = 0; part < 6; ++part) { // el brazo, inclinado
		fill(7 + 1.7f * static_cast<float>(part), -6 + 2.2f * static_cast<float>(part), 4, 4, 1);
	}
	drawLockShape(canvas, x + 7.5f * size, y - 6.5f * size, 5.5f * size, lock, color); // la bola
}

void drawTargetIcon(Canvas& canvas, float x, float y, int lock, const Rgba& color, float size) {
	drawLockShape(canvas, x + 15 * size, y, 12 * size, lock, color);
	drawLockShape(canvas, x + 15 * size, y, 8.5f * size, lock, palette::kDark);
	drawLockShape(canvas, x + 15 * size, y, 5 * size, lock, color);
}

} // namespace

void drawLockIcon(Canvas& canvas, float x, float y, int lock, const Rgba& color, bool isLever, bool isTimed, bool isTarget, float size) {
	(isTarget ? drawTargetIcon : isLever ? drawLeverIcon : drawKeyIcon)(canvas, x, y, lock, color, size);
	if (isTimed) {
		canvas.fillRect({x + 17 * size, y - 13 * size, 14 * size, 14 * size}, color, 7 * size);
		canvas.fillRect({x + 23 * size, y - 11 * size, 2 * size, 6 * size}, palette::kDark);
		canvas.fillRect({x + 23 * size, y - 7 * size, 5 * size, 2 * size}, palette::kDark);
	}
}

void drawItemIcon(Canvas& canvas, float x, float y, ItemKind kind, const Rgba& color, float size) {
	const auto fill = [&](float left, float top, float width, float height, float radius) {
		canvas.fillRect({x + left * size, y + top * size, width * size, height * size}, color, radius * size);
	};
	switch (kind) {
	case ItemKind::Pistol:
		fill(3, -8, 23, 7, 1.5f); // el cañón, la empuñadura y el gatillo
		fill(4, -3, 7, 12, 1.5f);
		fill(12, -2, 2, 4, 0);
		fill(10, 1, 5, 1.5f, 0);
		break;
	case ItemKind::Shotgun:
		fill(8, -6, 22, 3.5f, 1); // el cañón, la corredera, el cajón y la culata
		fill(15, -1.5f, 11, 4, 1.5f);
		fill(6, -5, 8, 6.5f, 1);
		fill(0, -2.5f, 7, 8, 2);
		break;
	case ItemKind::Ammo:
		for (const float left : {4.0f, 12.0f, 20.0f}) { // tres balas
			fill(left, -9, 6, 8, 3);
			fill(left, -3, 6, 11, 0.5f);
		}
		break;
	case ItemKind::Barrel: // con sus dos aros
		fill(7, -13, 16, 4, 1.5f);
		fill(5, -8, 20, 9, 1.5f);
		fill(5, 2, 20, 9, 1.5f);
		fill(7, 12, 16, 3, 1.5f);
		break;
	case ItemKind::Idol: // la cabeza con su corona, los brazos, el cuerpo y la peana
		fill(10, -13, 10, 9, 2);
		fill(7, -15, 16, 3, 1);
		fill(6, -3, 18, 4, 1.5f);
		fill(11, -4, 8, 11, 1);
		fill(5, 8, 20, 5, 1);
		break;
	case ItemKind::Invisibility: // un aro con un punto
		canvas.fillRect({x + 4 * size, y - 11 * size, 22 * size, 22 * size}, color, 11 * size);
		canvas.fillRect({x + 7 * size, y - 8 * size, 16 * size, 16 * size}, palette::kDark, 8 * size);
		fill(11, -4, 8, 8, 4);
		break;
	case ItemKind::NightVision: // unas gafas
		for (const float left : {2.0f, 16.0f}) {
			fill(left, -6, 12, 12, 6);
			canvas.fillRect({x + (left + 3) * size, y - 3 * size, 6 * size, 6 * size}, palette::kDark, 3 * size);
		}
		fill(12, -2, 6, 3, 0);
		break;
	case ItemKind::Friend: // la gorra, la cara y los hombros
		fill(8, -13, 14, 5, 2.5f);
		fill(10, -9, 10, 9, 4);
		fill(5, 1, 20, 11, 4);
		break;
	case ItemKind::Survivor: // con los brazos en alto
		fill(10, -11, 10, 9, 4);
		fill(9, 0, 12, 12, 3);
		fill(3, -12, 4, 15, 2);
		fill(23, -12, 4, 15, 2);
		fill(3, 0, 24, 4, 2);
		break;
	case ItemKind::Bystander: // agachada, abrazándose las rodillas
		fill(7, -9, 9, 9, 4.5f);
		fill(4, 0, 9, 12, 4);
		fill(11, 3, 12, 4, 2);
		fill(18, 3, 5, 9, 2);
		fill(9, 9, 16, 3, 1);
		break;
	case ItemKind::Camera: // el soporte, el cuerpo y el objetivo
		fill(11, -13, 5, 7, 0);
		fill(2, -7, 20, 13, 3);
		fill(21, -4, 7, 7, 1);
		canvas.fillRect({x + 5 * size, y - 3 * size, 5 * size, 5 * size}, palette::kDark, 2.5f * size);
		break;
	case ItemKind::Cable: // el cable, torcido, y el rayo que le salta
		fill(4, -13, 4, 9, 1);
		fill(6, -6, 9, 4, 1);
		fill(12, -5, 4, 7, 1);
		fill(17, 0, 7, 4, 0);
		fill(14, 4, 7, 4, 0);
		fill(11, 8, 6, 5, 0);
		break;
	case ItemKind::Mask: // las correas, la cara, los dos cristales y el filtro
		fill(0, -9, 30, 4, 2);
		fill(5, -13, 20, 19, 8);
		for (const float left : {7.0f, 16.0f}) {
			canvas.fillRect({x + left * size, y - 8 * size, 7 * size, 7 * size}, palette::kDark, 3.5f * size);
		}
		fill(9, 2, 12, 11, 3);
		canvas.fillRect({x + 11 * size, y + 6 * size, 8 * size, 2 * size}, palette::kDark);
		break;
	case ItemKind::Medikit: // un maletín con su asa y su cruz
		fill(10, -12, 10, 5, 2);
		fill(3, -8, 24, 18, 3);
		canvas.fillRect({x + 13 * size, y - 5 * size, 4 * size, 12 * size}, palette::kDark);
		canvas.fillRect({x + 9 * size, y - 1 * size, 12 * size, 4 * size}, palette::kDark);
		break;
	case ItemKind::Heart:
		canvas.drawTextIn({x, y - 15 * size, 30 * size, 30 * size}, "♥", 30 * size, color);
		break;
	case ItemKind::Armor: // las hombreras y el peto, con su cuello
		fill(2, -10, 26, 8, 3);
		fill(7, -9, 16, 19, 3);
		canvas.fillRect({x + 11 * size, y - 10 * size, 8 * size, 5 * size}, palette::kDark, 2 * size);
		break;
	case ItemKind::Suit: // el casco con su visera, los brazos, el cuerpo y las piernas
		fill(10, -14, 10, 9, 4);
		canvas.fillRect({x + 12 * size, y - 11 * size, 6 * size, 3 * size}, palette::kDark, size);
		fill(6, -4, 18, 8, 3);
		fill(9, -4, 12, 11, 2);
		fill(9, 6, 5, 7, 1);
		fill(16, 6, 5, 7, 1);
		break;
	case ItemKind::Strength: // una esfera con lo que multiplica
		fill(3, -12, 24, 24, 12);
		canvas.drawTextIn({x + 3 * size, y - 12 * size, 24 * size, 24 * size}, "×" + std::to_string(kStrength), 16 * size, palette::kDark);
		break;
	case ItemKind::Axe: // el mango, inclinado, y la hoja
		for (int part = 0; part < 9; ++part) {
			fill(10 + 1.7f * static_cast<float>(part), -11 + 2.7f * static_cast<float>(part), 4, 4, 1);
		}
		fill(9, -13, 9, 8, 1);
		fill(3, -14, 8, 13, 3);
		break;
	case ItemKind::Plasma: // el cañón con sus bobinas, la caja y la empuñadura
		fill(1, -6, 28, 8, 2);
		for (const float left : {13.0f, 18.0f, 23.0f}) {
			canvas.fillRect({x + left * size, y - 4 * size, 2.5f * size, 4 * size}, palette::kDark);
		}
		fill(5, 1, 5, 8, 1.5f);
		fill(13, 1, 9, 4, 1);
		break;
	case ItemKind::Launcher: // el tubo, con la boca más ancha, y la empuñadura
		fill(0, -7, 26, 8, 2);
		fill(24, -10, 6, 14, 2);
		canvas.fillRect({x + 26.5f * size, y - 7 * size, 2 * size, 8 * size}, palette::kDark, size);
		fill(8, 0, 5, 9, 1.5f);
		fill(16, 0, 4, 6, 1.5f);
		break;
	case ItemKind::Pistols: // dos, una encima de la otra y mirando cada una a un lado
		fill(9, -12, 20, 5, 1.5f);
		fill(9, -8, 6, 8, 1.5f);
		fill(1, 1, 20, 5, 1.5f);
		fill(15, 4, 6, 8, 1.5f);
		break;
	case ItemKind::Knife: // la hoja, que acaba en punta, la guarda y el mango
		fill(1, -1, 5, 2, 1);
		fill(3, -3, 6, 4, 1);
		fill(6, -4, 13, 6, 1);
		fill(18, -7, 3, 12, 1);
		fill(20, -3, 10, 5, 2);
		break;
	case ItemKind::DoubleShotgun: // los dos cañones, el cajón y la culata
		fill(9, -8, 21, 3.5f, 1);
		fill(9, -3.5f, 21, 3.5f, 1);
		fill(6, -7, 8, 9, 1);
		fill(0, -2.5f, 8, 9, 2);
		break;
	case ItemKind::Rifle: // el cañón, muy largo, la mira encima, el cajón y la culata
		fill(8, -4, 23, 3, 1);
		fill(9, -11, 13, 4, 1.5f);
		fill(11, -8, 2, 5, 0);
		fill(18, -8, 2, 5, 0);
		fill(5, -4, 11, 6, 1);
		fill(0, -2, 7, 8, 2);
		break;
	case ItemKind::Bottles: // dos: el corcho, el cuello, el cuerpo y la etiqueta
		for (const float left : {3.0f, 17.0f}) {
			fill(left + 3, -14, 4, 9, 1);
			fill(left, -5, 10, 18, 2.5f);
			canvas.fillRect({x + (left + 2) * size, y + 2 * size, 6 * size, 5 * size}, palette::kDark, size);
		}
		break;
	case ItemKind::Grenades: // la bola, el cuello, la palanca y la anilla
		fill(7, -5, 16, 17, 7);
		fill(11, -10, 8, 7, 1);
		fill(18, -11, 6, 3, 1);
		fill(22, -10, 3, 10, 1);
		fill(3, -14, 8, 8, 4);
		canvas.fillRect({x + 5 * size, y - 12 * size, 4 * size, 4 * size}, palette::kDark, 2 * size);
		canvas.fillRect({x + 7 * size, y + 3 * size, 16 * size, 1.5f * size}, palette::kDark);
		break;
	case ItemKind::SmokeBombs: // el bote, con su franja, la palanca y la anilla
		fill(8, -7, 14, 20, 2);
		fill(11, -11, 8, 5, 1);
		fill(18, -11, 6, 3, 1);
		fill(22, -10, 3, 10, 1);
		fill(3, -14, 8, 8, 4);
		canvas.fillRect({x + 5 * size, y - 12 * size, 4 * size, 4 * size}, palette::kDark, 2 * size);
		canvas.fillRect({x + 8 * size, y - 1 * size, 14 * size, 5 * size}, palette::kDark);
		break;
	case ItemKind::Fountain: // los dos chorros, el pilón y el pie
		for (const float left : {8.0f, 19.0f}) {
			fill(left, -9, 3, 11, 1.5f);
		}
		fill(11, -13, 8, 5, 2.5f);
		fill(2, 2, 26, 5, 2);
		fill(12, 6, 6, 5, 0);
		fill(7, 10, 16, 3, 1);
		break;
	case ItemKind::Plan: // una hoja con un camino
		fill(3, -10, 24, 20, 2);
		canvas.fillRect({x + 7 * size, y - 5 * size, 3 * size, 11 * size}, palette::kDark);
		canvas.fillRect({x + 7 * size, y - 5 * size, 12 * size, 3 * size}, palette::kDark);
		canvas.fillRect({x + 17 * size, y - 5 * size, 3 * size, 8 * size}, palette::kDark);
		canvas.fillRect({x + 17 * size, y + 1 * size, 6 * size, 3 * size}, palette::kDark);
		break;
	}
}

} // namespace meshmaze
