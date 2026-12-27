#pragma once

#include "render/camera.h"
#include "render/gl.h"

#include <vector>

namespace meshmaze {

// La imagen donde se dibuja cada fotograma de un vídeo, en vez de en la ventana.
class VideoPicture {
public:
	VideoPicture();
	~VideoPicture();
	VideoPicture(const VideoPicture&) = delete;
	VideoPicture& operator=(const VideoPicture&) = delete;

	// Lo que se dibuje a partir de ahora va aquí.
	void start();
	// Vuelve a la ventana y devuelve lo dibujado como lo quiere VideoFile::add. Vale hasta la próxima vez.
	const unsigned char* finish();
	// Lo enseña en la ventana, en ese sitio.
	void show(const Viewport& place) const;

private:
	struct Image {
		GLuint frame = 0;
		GLuint texture = 0;
	};
	static Image createImage(GLint inside, GLenum format, int width, int height);

	Image m_picture;
	Image m_coded; // en un solo canal: el brillo y, debajo, el color
	ShaderProgram m_program;
	GLuint m_empty = 0; // para dibujar algo que no necesita vértices
	std::vector<unsigned char> m_bytes;
};

} // namespace meshmaze
