#pragma once

#include "base/canvas.h"

namespace meshmaze {

// La careta antigás, vista desde dentro.
class MaskView {
public:
	MaskView();
	// `share` es cuánto la lleva puesta, de 0 a 1.
	void draw(Canvas& canvas, float share, double seconds) const;

private:
	ShaderProgram m_program;
};

} // namespace meshmaze
