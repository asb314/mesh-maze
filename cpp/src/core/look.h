#pragma once

#include "core/trig.h"
#include "core/vec3.h"

#include <numbers>

namespace meshmaze {

// Hacia dónde se mira, en radianes. Con los dos a cero se mira hacia -z.
struct Look {
	double yaw = 0;	  // girar la cabeza a los lados
	double pitch = 0; // levantarla o bajarla
};

// Hasta dónde se puede mirar hacia arriba y hacia abajo.
inline constexpr double kPitchLimit = 1.55;

// Lo que abarca la vista de arriba abajo.
inline constexpr double kFieldOfView = 75 * std::numbers::pi / 180;

// Las tres flechas de quien mira: hacia delante, a su derecha y hacia arriba.
struct Basis {
	Vec3 forward;
	Vec3 right;
	Vec3 up;
};

inline Basis basisOf(const Look& look) {
	const double sinYaw = sine(look.yaw);
	const double cosYaw = cosine(look.yaw);
	const double sinPitch = sine(look.pitch);
	const double cosPitch = cosine(look.pitch);
	return {
		{sinYaw * cosPitch, sinPitch, -cosYaw * cosPitch},
		{cosYaw, 0, sinYaw},
		{-sinYaw * sinPitch, cosPitch, cosYaw * sinPitch},
	};
}

} // namespace meshmaze
