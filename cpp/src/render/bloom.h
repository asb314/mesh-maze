#pragma once

#include "render/gl.h"

#include <array>

namespace meshmaze {

// El resplandor de lo que más brilla: lámparas, fuego, plasma... De la vista ya dibujada se saca solo lo muy claro, y se encoge
// varias veces, cada una a la mitad. Al volver a estirarlas y sumarlas, sale una mancha suave alrededor de cada luz. Es muy
// barato, porque se hace con imágenes pequeñas.
class Bloom {
public:
	Bloom();
	~Bloom();
	Bloom(const Bloom&) = delete;
	Bloom& operator=(const Bloom&) = delete;

	// `picture` es la vista, y `aspect`, lo ancha que es respecto a lo alta. Devuelve la textura que hay que sumarle (kScreenFragment).
	// Deja puesta la ventana como sitio donde dibujar.
	GLuint blur(GLuint picture, double aspect);

private:
	void resize(double aspect);

	ShaderProgram m_brightProgram;
	ShaderProgram m_shrinkProgram;
	ShaderProgram m_spreadProgram;
	struct Image {
		GLuint frame = 0;
		GLuint texture = 0;
		int width = 0;
		int height = 0;
	};
	std::array<Image, 5> m_images; // de la mayor a la menor
	GLuint m_empty = 0;			   // para dibujar algo que no necesita vértices
};

} // namespace meshmaze
