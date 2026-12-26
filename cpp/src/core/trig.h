#pragma once

#include <cmath>
#include <numbers>

namespace meshmaze {

// Seno, coseno y arco tangente. No se usan los de la biblioteca porque los de Windows pueden dar un último decimal distinto en otro
// ordenador, y en red la partida tiene que salir igual en todos (ver net/link.h). Estos solo suman, multiplican, dividen y hacen
// raíces, que dan lo mismo en cualquiera. Lo que sí se usa de <cmath> es exacto: sqrt, floor, remainder, fmod...

// Con la serie de Taylor. Vale para ángulos de menos de un octavo de vuelta, donde converge enseguida.
inline double shortSine(double x) {
	const double square = x * x;
	double sum = 0;
	for (int n = 17; n >= 3; n -= 2) {
		sum = (1 + sum) * -square / (n * (n - 1));
	}
	return x * (1 + sum);
}

inline double shortCosine(double x) {
	const double square = x * x;
	double sum = 0;
	for (int n = 18; n >= 2; n -= 2) {
		sum = (1 + sum) * -square / (n * (n - 1));
	}
	return 1 + sum;
}

inline double sine(double angle) {
	constexpr double kQuarter = std::numbers::pi / 2;
	const double rest = std::remainder(angle, kQuarter); // lo que se pasa del cuarto de vuelta más cercano
	const auto quarter = static_cast<long long>(std::floor((angle - rest) / kQuarter + 0.5)) & 3;
	const double value = quarter % 2 == 0 ? shortSine(rest) : shortCosine(rest);
	return quarter < 2 ? value : -value;
}

inline double cosine(double angle) {
	constexpr double kQuarter = std::numbers::pi / 2;
	const double rest = std::remainder(angle, kQuarter);
	const auto quarter = static_cast<long long>(std::floor((angle - rest) / kQuarter + 0.5)) & 3;
	const double value = quarter % 2 == 0 ? shortCosine(rest) : shortSine(rest);
	return quarter == 0 || quarter == 3 ? value : -value;
}

// El ángulo de la flecha (x, y), como atan2: de -pi a pi.
inline double angleOf(double y, double x) {
	const double wide = std::abs(x);
	const double high = std::abs(y);
	if (wide == 0 && high == 0) {
		return 0;
	}
	double slope = wide > high ? high / wide : wide / high;
	for (int i = 0; i < 2; ++i) {
		slope = slope / (1 + std::sqrt(1 + slope * slope)); // la mitad del ángulo
	}
	const double square = slope * slope;
	double sum = 0;
	for (int n = 23; n >= 3; n -= 2) {
		sum = -square * (1.0 / n + sum);
	}
	double angle = 4 * slope * (1 + sum);
	angle = wide > high ? angle : std::numbers::pi / 2 - angle;
	angle = x < 0 ? std::numbers::pi - angle : angle;
	return y < 0 ? -angle : angle;
}

// Lo que mide la flecha (x, y).
inline double lengthOf(double x, double y) {
	return std::sqrt(x * x + y * y);
}

} // namespace meshmaze
