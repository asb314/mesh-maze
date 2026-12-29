#pragma once

#include "base/canvas.h"

namespace meshmaze {

// Lo que se ve por la mira telescópica del rifle: un círculo con su cruz, y negro alrededor.
class ScopeView {
public:
	ScopeView();
	// `share` es cuánto se ha acercado al ojo, de 0 a 1, y `kick`, el golpe del último disparo, que se va pasando.
	void draw(Canvas& canvas, float share, float kick, const Rgba& cross) const;

private:
	ShaderProgram m_program;
};

} // namespace meshmaze
