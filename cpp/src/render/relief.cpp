#include "render/relief.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace meshmaze {

namespace {

constexpr double kFlatness = 0.8; // un cuerpo tiene algo menos de fondo que de ancho
constexpr double kFolds = 0.014;  // lo que levantan los pliegues, en altos de dibujo: lo más claro es lo que más sobresale

// Un número por píxel de un dibujo. Fuera de él, 0.
struct Field {
	int width;
	int height;
	std::vector<double> values;

	Field(int width, int height) : width(width), height(height), values(static_cast<std::size_t>(width) * height) {}
	double& at(int x, int y) { return values[static_cast<std::size_t>(y) * width + x]; }
	double get(int x, int y) const { return x < 0 || y < 0 || x >= width || y >= height ? 0 : values[static_cast<std::size_t>(y) * width + x]; }
};

// Lo que hay de cada píxel pintado al borde: se va sumando de vecino en vecino, una vez hacia abajo y otra hacia arriba.
Field measureEdge(const Picture& sheet, int left, int top, int width, int height) {
	Field gap(width, height);
	const double slant = std::sqrt(2.0);
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			const bool isPainted = sheet.at(left + x, top + y)[3] > 127;
			gap.at(x, y) = !isPainted ? 0 : 1 + std::min({gap.get(x - 1, y), gap.get(x, y - 1), gap.get(x - 1, y - 1) + slant - 1, gap.get(x + 1, y - 1) + slant - 1});
		}
	}
	for (int y = height - 1; y >= 0; --y) {
		for (int x = width - 1; x >= 0; --x) {
			gap.at(x, y) = std::min(gap.at(x, y), 1 + std::min({gap.get(x + 1, y), gap.get(x, y + 1), gap.get(x + 1, y + 1) + slant - 1, gap.get(x - 1, y + 1) + slant - 1}));
		}
	}
	return gap;
}

// El radio de la parte a la que pertenece cada píxel: el del mayor círculo que lo tapa sin salirse del dibujo.
Field measureParts(const Field& gap) {
	Field radius(gap.width, gap.height);
	for (int y = 0; y < gap.height; ++y) {
		for (int x = 0; x < gap.width; ++x) {
			const double reach = gap.get(x, y);
			const bool isMiddle = reach > 0 && reach >= std::max({gap.get(x - 1, y), gap.get(x + 1, y), gap.get(x, y - 1), gap.get(x, y + 1)});
			const int steps = isMiddle ? static_cast<int>(reach) : -1;
			for (int dy = -steps; dy <= steps; ++dy) {
				for (int dx = -steps; dx <= steps; ++dx) {
					if (dx * dx + dy * dy <= reach * reach && gap.get(x + dx, y + dy) > 0) {
						radius.at(x + dx, y + dy) = std::max(radius.at(x + dx, y + dy), reach);
					}
				}
			}
		}
	}
	return radius;
}

// Suaviza, sin que lo de fuera del dibujo cuente.
Field blur(const Field& field, const Field& gap) {
	Field result(field.width, field.height);
	for (int y = 0; y < field.height; ++y) {
		for (int x = 0; x < field.width; ++x) {
			double sum = 0;
			double count = 0;
			for (int dy = -1; dy <= 1 && gap.get(x, y) > 0; ++dy) {
				for (int dx = -1; dx <= 1; ++dx) {
					const bool isPainted = gap.get(x + dx, y + dy) > 0;
					sum += isPainted ? field.get(x + dx, y + dy) : 0;
					count += isPainted;
				}
			}
			result.at(x, y) = count > 0 ? sum / count : 0;
		}
	}
	return result;
}

std::uint8_t toByte(double value) {
	return static_cast<std::uint8_t>(std::lround(255 * std::clamp(value, 0.0, 1.0)));
}

} // namespace

Picture makeRelief(const Picture& sheet, int columns, int rows) {
	Picture relief{sheet.width, sheet.height, std::vector<std::uint8_t>(sheet.pixels.size())};
	const int width = sheet.width / columns;
	const int height = sheet.height / rows;
	for (int cell = 0; cell < columns * rows; ++cell) {
		const int left = cell % columns * width;
		const int top = cell / columns * height;
		const Field gap = measureEdge(sheet, left, top, width, height);
		const Field radius = blur(blur(measureParts(gap), gap), gap);
		// Cada parte, redonda: medio grosor es la altura del círculo de su radio.
		Field depth(width, height);
		for (int y = 0; y < height; ++y) {
			for (int x = 0; x < width; ++x) {
				const double reach = std::min(gap.get(x, y), radius.get(x, y));
				depth.at(x, y) = kFlatness * std::sqrt(reach * (2 * radius.get(x, y) - reach));
			}
		}
		depth = blur(depth, gap);
		// Encima, los pliegues de la ropa y los rasgos de la cara. Solo cambian hacia dónde mira cada punto, no el grosor.
		Field folds(width, height);
		for (int y = 0; y < height; ++y) {
			for (int x = 0; x < width; ++x) {
				const std::uint8_t* color = sheet.at(left + x, top + y);
				const double shade = (0.3 * color[0] + 0.59 * color[1] + 0.11 * color[2]) / 255;
				folds.at(x, y) = kFolds * height * std::sqrt(shade) * std::min(gap.get(x, y) / 4, 1.0); // en el borde manda el bulto
			}
		}
		folds = blur(blur(folds, gap), gap);
		const auto heightAt = [&](int x, int y) { return depth.get(x, y) + folds.get(x, y); };
		for (int y = 0; y < height; ++y) {
			for (int x = 0; x < width; ++x) {
				const double slopeX = (heightAt(x - 1, y) - heightAt(x + 1, y)) / 2;
				const double slopeY = (heightAt(x, y + 1) - heightAt(x, y - 1)) / 2; // hacia arriba
				const double size = std::sqrt(slopeX * slopeX + slopeY * slopeY + 1);
				std::uint8_t* target = relief.at(left + x, top + y);
				target[0] = toByte(slopeX / size / 2 + 0.5);
				target[1] = toByte(slopeY / size / 2 + 0.5);
				target[2] = toByte(1 / size / 2 + 0.5);
				target[3] = toByte(depth.get(x, y) / height / kReliefDepth);
			}
		}
	}
	return relief;
}

} // namespace meshmaze
