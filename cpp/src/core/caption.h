#pragma once

#include "core/cry.h"
#include "core/hearing.h"
#include "core/thing_sound.h"

#include <string>
#include <vector>

namespace meshmaze {

// Lo que suena, escrito, para poder jugar sin oírlo: qué es y por dónde viene. Hay que pedirlo en las opciones, y lo dibuja
// game/caption_view.h. Lo que dicen las personas sale escrito siempre (talk.h).
struct Caption {
	std::string text;
	Vec3 way = {};		 // por dónde viene, como en Hearing
	double strength = 0; // lo fuerte que suena, de 0 a 1
	double left = 0;	 // segundos que le quedan en la pantalla
};
inline constexpr int kMostCaptions = 5;
inline constexpr double kCaptionSeconds = 2.5;

// Lo que se escribe, en el idioma elegido.
std::string captionOf(Beast beast, Cry cry);
const char* captionOf(ThingSound sound);

// Las que hay ahora en la pantalla, de la más antigua a la más nueva.
class CaptionBoard {
public:
	// Suena una vez. Si ya estaba escrito, sigue en su línea. Si no caben más, se quita lo que menos se oiga.
	void hear(const std::string& text, const Hearing& hearing);
	// No para de sonar: hay que decirlo en cada fotograma. Lo que apenas se oye no se escribe.
	void hearSteady(const std::string& text, const Hearing& hearing);
	// Pasa el tiempo: se borran las que han acabado.
	void update(double seconds);
	void clear() { m_captions.clear(); }
	const std::vector<Caption>& captions() const { return m_captions; }

private:
	void put(const std::string& text, const Hearing& hearing, double seconds);

	std::vector<Caption> m_captions;
};

// Hacia dónde va la flecha de algo que viene de `way`, para quien mira así: `right` y `ahead` miden uno entre las dos.
struct Bearing {
	double right = 0;
	double ahead = 0;
	int level = 0; // casi encima, 1; casi debajo, -1: entonces no hay flecha. Tampoco, con todo a cero, si viene de todas partes

	bool hasArrow() const { return right != 0 || ahead != 0; }
};
Bearing bearingOf(const Vec3& way, const Basis& basis);

} // namespace meshmaze
