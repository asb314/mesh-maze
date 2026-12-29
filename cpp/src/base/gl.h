#pragma once

#include <SDL3/SDL_opengl.h>

#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

// Lo mínimo para hablar con OpenGL 3.3, la biblioteca con la que se dibuja en la tarjeta gráfica.
//
// Windows solo trae las funciones de OpenGL 1.1 (glClear, glEnable...). Las más nuevas hay que pedirlas
// una a una al controlador de la tarjeta cuando el programa ya está en marcha: eso hace loadGl().
// Esta lista dice cuáles. Para usar otra función, basta con añadirla aquí.
#define MESH_MAZE_GL_FUNCTIONS(X)                          \
	X(PFNGLACTIVETEXTUREPROC, glActiveTexture)             \
	X(PFNGLATTACHSHADERPROC, glAttachShader)               \
	X(PFNGLBINDBUFFERPROC, glBindBuffer)                   \
	X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer)         \
	X(PFNGLBINDRENDERBUFFERPROC, glBindRenderbuffer)       \
	X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray)         \
	X(PFNGLBLITFRAMEBUFFERPROC, glBlitFramebuffer)         \
	X(PFNGLBUFFERDATAPROC, glBufferData)                   \
	X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus) \
	X(PFNGLCOMPILESHADERPROC, glCompileShader)             \
	X(PFNGLCREATEPROGRAMPROC, glCreateProgram)             \
	X(PFNGLCREATESHADERPROC, glCreateShader)               \
	X(PFNGLDELETEBUFFERSPROC, glDeleteBuffers)             \
	X(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers)   \
	X(PFNGLDELETEPROGRAMPROC, glDeleteProgram)             \
	X(PFNGLDELETERENDERBUFFERSPROC, glDeleteRenderbuffers) \
	X(PFNGLDELETESHADERPROC, glDeleteShader)               \
	X(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays)   \
	X(PFNGLDRAWARRAYSINSTANCEDPROC, glDrawArraysInstanced) \
	X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) \
	X(PFNGLFRAMEBUFFERRENDERBUFFERPROC, glFramebufferRenderbuffer) \
	X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) \
	X(PFNGLGENBUFFERSPROC, glGenBuffers)                   \
	X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers)         \
	X(PFNGLGENRENDERBUFFERSPROC, glGenRenderbuffers)       \
	X(PFNGLGENERATEMIPMAPPROC, glGenerateMipmap)           \
	X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays)         \
	X(PFNGLGETATTRIBLOCATIONPROC, glGetAttribLocation)     \
	X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog)     \
	X(PFNGLGETPROGRAMIVPROC, glGetProgramiv)               \
	X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog)       \
	X(PFNGLGETSHADERIVPROC, glGetShaderiv)                 \
	X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation)   \
	X(PFNGLLINKPROGRAMPROC, glLinkProgram)                 \
	X(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC, glRenderbufferStorageMultisample) \
	X(PFNGLSHADERSOURCEPROC, glShaderSource)               \
	X(PFNGLTEXIMAGE3DPROC, glTexImage3D)                   \
	X(PFNGLTEXSUBIMAGE3DPROC, glTexSubImage3D)             \
	X(PFNGLUNIFORM1FPROC, glUniform1f)                     \
	X(PFNGLUNIFORM1IPROC, glUniform1i)                     \
	X(PFNGLUNIFORM2FPROC, glUniform2f)                     \
	X(PFNGLUNIFORM3FPROC, glUniform3f)                     \
	X(PFNGLUNIFORM4FPROC, glUniform4f)                     \
	X(PFNGLUNIFORM4FVPROC, glUniform4fv)                   \
	X(PFNGLUNIFORM1IVPROC, glUniform1iv)                   \
	X(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv)       \
	X(PFNGLUSEPROGRAMPROC, glUseProgram)                   \
	X(PFNGLVERTEXATTRIBDIVISORPROC, glVertexAttribDivisor) \
	X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer)

namespace meshmaze {

#define MESH_MAZE_DECLARE(type, name) extern type name;
MESH_MAZE_GL_FUNCTIONS(MESH_MAZE_DECLARE)
#undef MESH_MAZE_DECLARE

// Hay que llamarla una vez, con el contexto de OpenGL ya creado. Devuelve false si falta alguna.
bool loadGl();

namespace shaders {

// La primera línea de todos los sombreadores: la versión de GLSL, su lenguaje.
inline constexpr const char* kVersion = "#version 330 core\n";

} // namespace shaders

// Un programa de la tarjeta gráfica, hecho de dos sombreadores (shaders):
// - el de vértices calcula en qué punto de la pantalla cae cada vértice;
// - el de fragmentos calcula de qué color es cada píxel.
class ShaderProgram {
public:
	ShaderProgram(const std::string& vertexSource, const std::string& fragmentSource);
	~ShaderProgram();
	ShaderProgram(const ShaderProgram&) = delete;
	ShaderProgram& operator=(const ShaderProgram&) = delete;

	void use() const { glUseProgram(m_id); }
	GLuint id() const { return m_id; }

	// Los «uniform» son las variables del sombreador que se fijan desde C++ antes de dibujar.
	void set(std::string_view name, int value) const { glUniform1i(find(name), value); }
	void set(std::string_view name, float value) const { glUniform1f(find(name), value); }
	void set(std::string_view name, float x, float y) const { glUniform2f(find(name), x, y); }
	void set(std::string_view name, float x, float y, float z) const { glUniform3f(find(name), x, y, z); }
	void set(std::string_view name, float x, float y, float z, float w) const { glUniform4f(find(name), x, y, z, w); }
	// Una matriz de 4 × 4, o una lista de ellas.
	void setMatrix(std::string_view name, const float* values, int count = 1) const { glUniformMatrix4fv(find(name), count, GL_FALSE, values); }
	// Una lista de vec4: `values` lleva cuatro números por cada uno.
	void setList(std::string_view name, const float* values, int count) const { glUniform4fv(find(name), count, values); }
	void setList(std::string_view name, const int* values, int count) const { glUniform1iv(find(name), count, values); } // y de enteros

private:
	GLint find(std::string_view name) const;

	GLuint m_id = 0;
	// Dónde está cada variable, apuntado la primera vez que se usa. Preguntárselo al controlador en cada rectángulo
	// era casi todo el trabajo del procesador al dibujar los menús.
	struct Place {
		std::string name;
		GLint number;
	};
	mutable std::vector<Place> m_places;
};

// Un dato de cada vértice: cómo se llama en el sombreador y cuántos números ocupa.
struct VertexField {
	const char* name;
	int count;
};

// Una lista de vértices guardada en la tarjeta gráfica. Los datos van seguidos: todos los del primer
// vértice, luego todos los del segundo...
class VertexList {
public:
	// Con `isInstanced`, cada elemento no es un vértice suelto, sino una copia entera de una figura.
	VertexList(const ShaderProgram& program, std::initializer_list<VertexField> fields, bool isInstanced = false);
	~VertexList();
	VertexList(const VertexList&) = delete;
	VertexList& operator=(const VertexList&) = delete;

	void setData(const float* values, std::size_t valueCount);
	void bind() const { glBindVertexArray(m_array); }
	int count() const { return m_count; }

private:
	GLuint m_array = 0;
	GLuint m_buffer = 0;
	int m_stride = 0; // números por vértice
	int m_count = 0;
};

// Falla si no se puede dibujar en el sitio que está puesto ahora.
void checkFrame();

// Dónde acaba lo que se dibuja: en la ventana, que es la 0, o en la imagen de un vídeo (VideoPicture).
void setScreen(GLuint frame);
// Vuelve ahí, después de dibujar en otro sitio.
void bindScreen();

// Un sitio donde dibujar que no es la ventana. Lo dibujado se guarda en una de sus imágenes, para usarla luego como textura.
class OffscreenCanvas {
public:
	explicit OffscreenCanvas(int imageCount);
	~OffscreenCanvas();
	OffscreenCanvas(const OffscreenCanvas&) = delete;
	OffscreenCanvas& operator=(const OffscreenCanvas&) = delete;

	// Lo que se dibuje a partir de ahora va aquí, y no a la ventana. Le da esas medidas, en píxeles, y con varias muestras en cada uno: al
	// guardarlo se hace la media, y así los bordes salen suaves. Con 0, sin eso. Si la tarjeta no da para tantas, las que pueda.
	void start(int width, int height, int samples);
	// Guarda ese trozo en una de las imágenes, y vuelve a la ventana.
	void finish(int image, int left, int bottom, int width, int height);

	GLuint texture(int image) const { return m_images[image].texture; }
	int width() const { return m_width; }
	int height() const { return m_height; }

private:
	GLuint m_frame = 0;
	GLuint m_color = 0;
	GLuint m_depth = 0;
	struct Image {
		GLuint frame = 0;
		GLuint texture = 0;
		int width = 0; // las que tenía la última vez
		int height = 0;
	};
	std::vector<Image> m_images;
	int m_width = 0;
	int m_height = 0;
	int m_samples = 0;
	int m_mostSamples = 0;
};

} // namespace meshmaze
