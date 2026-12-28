#include "render/sign_maker.h"

#include "core/letters.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <vector>

namespace meshmaze {

namespace {

struct Style {
	double halfWidth;
	double halfHeight;
	Color back;
	Color ink;
};

Style styleOf(SignKind kind) {
	switch (kind) {
	case SignKind::Note:
		return {0.1, 0.13, {0.9, 0.86, 0.72}, {0.2, 0.2, 0.3}};
	case SignKind::Plaque:
		return {0.2, 0.11, {0.2, 0.22, 0.26}, {0.95, 0.76, 0.32}};
	case SignKind::Board:
		break;
	}
	return {0.22, 0.13, {0.5, 0.33, 0.17}, {0.14, 0.08, 0.04}};
}

int countLetters(const std::string& text) {
	return static_cast<int>(std::count_if(text.begin(), text.end(), startsLetter));
}

// Las palabras, repartidas en líneas que caben en esas letras.
std::vector<std::vector<int>> breakLines(const std::string& text, int longest) {
	std::vector<std::vector<int>> lines(1);
	int used = 0;
	std::istringstream words(text);
	for (std::string word; words >> word;) {
		const int letters = std::min(countLetters(word), longest);
		if (used > 0 && used + 1 + letters > longest) {
			lines.emplace_back();
			used = 0;
		}
		lines.back().push_back(letters);
		used += letters + 1;
	}
	return lines;
}

} // namespace

void addSign(Shape& shape, const SignPlan& sign, bool isOnPost) {
	const Style style = styleOf(sign.kind);
	const double away = isOnPost ? 0.075 : 0.0; // lo que se separa de la pared
	if (isOnPost) {
		shape.box({0, (kSignHeight + style.halfHeight) / 2, away - 0.02}, {0.018, (kSignHeight + style.halfHeight) / 2 + 0.02, 0.018}, 0, {0.36, 0.24, 0.13});
	}
	double front = away + 0.012; // hasta dónde llega la tabla: las letras van justo encima
	if (sign.kind == SignKind::Board) {
		for (const int plank : {-1, 0, 1}) { // tres tablas, con su junta
			const double third = style.halfHeight / 3;
			shape.box({0.004 * plank, kSignHeight + 2 * third * plank, away + 0.011}, {style.halfWidth - 0.006 * std::abs(plank), third - 0.002, 0.011}, 0, shade(style.back, 1 - 0.08 * plank));
		}
		for (const int side : {-1, 1}) { // los dos listones que las sujetan
			shape.box({side * (style.halfWidth - 0.02), kSignHeight, away + 0.024}, {0.009, style.halfHeight + 0.012, 0.004}, 0, shade(style.back, 0.7));
		}
		front = away + 0.0225;
	} else if (sign.kind == SignKind::Note) {
		shape.box({0, kSignHeight, away + 0.003}, {style.halfWidth, style.halfHeight, 0.002}, 0, style.back);
		shape.ball({0, kSignHeight + style.halfHeight - 0.014, away + 0.009}, {0.009, 0.009, 0.008}, {0.85, 0.15, 0.12});
		front = away + 0.0055;
	} else {
		shape.box({0, kSignHeight, away + 0.006}, {style.halfWidth, style.halfHeight, 0.006}, 0, shade(style.ink, 0.7));
		shape.box({0, kSignHeight, away + 0.008}, {style.halfWidth - 0.01, style.halfHeight - 0.01, 0.006}, 0, style.back);
		for (const int side : {-1, 1}) {
			for (const int end : {-1, 1}) {
				shape.ball({side * (style.halfWidth - 0.022), kSignHeight + end * (style.halfHeight - 0.022), away + 0.014}, {0.006, 0.006, 0.004}, style.ink);
			}
		}
		front = away + 0.0145;
	}

	// Con poco escrito, las letras son grandes; con mucho, hacen falta más líneas.
	const double room = 2 * (style.halfWidth - 0.04);
	const double height = 2 * (style.halfHeight - 0.03);
	int longest = 8;
	std::vector<std::vector<int>> lines = breakLines(sign.text, longest);
	while (static_cast<double>(lines.size()) * 1.6 > height / (room / longest) / 1.9 && longest < 40) {
		lines = breakLines(sign.text, ++longest);
	}
	const double letter = room / longest;
	const double row = std::min(height / static_cast<double>(lines.size()), 4.5 * letter);
	double top = kSignHeight + row * (static_cast<double>(lines.size()) - 1) / 2;
	for (const std::vector<int>& line : lines) {
		double width = -1;
		for (const int word : line) {
			width += word + 1;
		}
		double left = sign.kind == SignKind::Note ? -room / 2 : -width * letter / 2; // el papel, como una carta; lo demás, centrado
		for (const int word : line) {
			const double half = word * letter / 2;
			shape.quad({left, top - row * 0.24, front}, {left + 2 * half, top - row * 0.24, front}, {left + 2 * half, top + row * 0.24, front}, {left, top + row * 0.24, front}, style.ink);
			left += 2 * half + letter;
		}
		top -= row;
	}
}

} // namespace meshmaze
