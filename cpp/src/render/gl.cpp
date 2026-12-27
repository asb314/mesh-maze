#include "render/gl.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <stdexcept>

namespace meshmaze {

#define MESH_MAZE_DEFINE(type, name) type name = nullptr;
MESH_MAZE_GL_FUNCTIONS(MESH_MAZE_DEFINE)
#undef MESH_MAZE_DEFINE

bool loadGl() {
	bool isComplete = true;
#define MESH_MAZE_LOAD(type, name)                                   \
	name = reinterpret_cast<type>(SDL_GL_GetProcAddress(#name));     \
	if (!name) {                                                     \
		SDL_Log("The graphics driver lacks the function " #name); \
		isComplete = false;                                          \
	}
	MESH_MAZE_GL_FUNCTIONS(MESH_MAZE_LOAD)
#undef MESH_MAZE_LOAD
	return isComplete;
}

namespace {

GLuint compileShader(GLenum type, const std::string& source) {
	const GLuint shader = glCreateShader(type);
	const char* text = source.c_str();
	glShaderSource(shader, 1, &text, nullptr);
	glCompileShader(shader);
	GLint isOk = 0;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &isOk);
	if (!isOk) {
		char log[2048] = "";
		glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
		throw std::runtime_error(std::string("Error in a shader:\n") + log);
	}
	return shader;
}

} // namespace

ShaderProgram::ShaderProgram(const std::string& vertexSource, const std::string& fragmentSource) {
	const GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexSource);
	const GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
	m_id = glCreateProgram();
	glAttachShader(m_id, vertex);
	glAttachShader(m_id, fragment);
	glLinkProgram(m_id);
	// Ya están dentro del programa: las piezas sueltas sobran.
	glDeleteShader(vertex);
	glDeleteShader(fragment);
	GLint isOk = 0;
	glGetProgramiv(m_id, GL_LINK_STATUS, &isOk);
	if (!isOk) {
		char log[2048] = "";
		glGetProgramInfoLog(m_id, sizeof(log), nullptr, log);
		throw std::runtime_error(std::string("Error linking the shaders:\n") + log);
	}
}

ShaderProgram::~ShaderProgram() {
	glDeleteProgram(m_id);
}

GLint ShaderProgram::find(std::string_view name) const {
	for (const Place& place : m_places) { // son pocas: mirarlas una a una es lo más rápido
		if (place.name == name) {
			return place.number;
		}
	}
	const std::string text(name);
	m_places.push_back({text, glGetUniformLocation(m_id, text.c_str())});
	return m_places.back().number;
}

VertexList::VertexList(const ShaderProgram& program, std::initializer_list<VertexField> fields, bool isInstanced) {
	glGenVertexArrays(1, &m_array);
	glGenBuffers(1, &m_buffer);
	glBindVertexArray(m_array);
	glBindBuffer(GL_ARRAY_BUFFER, m_buffer);
	for (const VertexField& field : fields) {
		m_stride += field.count;
	}
	// Se le explica a la tarjeta en qué posición de cada vértice está cada dato.
	std::size_t offset = 0;
	for (const VertexField& field : fields) {
		const auto location = static_cast<GLuint>(glGetAttribLocation(program.id(), field.name));
		glEnableVertexAttribArray(location);
		glVertexAttribPointer(
			location,
			field.count,
			GL_FLOAT,
			GL_FALSE,
			static_cast<GLsizei>(m_stride * sizeof(float)),
			reinterpret_cast<const void*>(offset * sizeof(float))
		);
		glVertexAttribDivisor(location, isInstanced ? 1 : 0);
		offset += static_cast<std::size_t>(field.count);
	}
}

VertexList::~VertexList() {
	glDeleteBuffers(1, &m_buffer);
	glDeleteVertexArrays(1, &m_array);
}

void VertexList::setData(const float* values, std::size_t valueCount) {
	glBindBuffer(GL_ARRAY_BUFFER, m_buffer);
	glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(valueCount * sizeof(float)), values, GL_DYNAMIC_DRAW);
	m_count = static_cast<int>(valueCount) / m_stride;
}

void checkFrame() {
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		throw std::runtime_error("The graphics card cannot draw outside the window");
	}
}

static GLuint screen = 0;

void setScreen(GLuint frame) {
	screen = frame;
	bindScreen();
}

void bindScreen() {
	glBindFramebuffer(GL_FRAMEBUFFER, screen);
}

OffscreenCanvas::OffscreenCanvas(int imageCount) : m_images(imageCount) {
	glGetIntegerv(GL_MAX_SAMPLES, &m_mostSamples);
	glGenFramebuffers(1, &m_frame);
	glGenRenderbuffers(1, &m_color);
	glGenRenderbuffers(1, &m_depth);
	for (Image& image : m_images) {
		glGenFramebuffers(1, &image.frame);
		glGenTextures(1, &image.texture);
	}
}

OffscreenCanvas::~OffscreenCanvas() {
	for (const Image& image : m_images) {
		glDeleteTextures(1, &image.texture);
		glDeleteFramebuffers(1, &image.frame);
	}
	glDeleteRenderbuffers(1, &m_depth);
	glDeleteRenderbuffers(1, &m_color);
	glDeleteFramebuffers(1, &m_frame);
}

void OffscreenCanvas::start(int width, int height, int samples) {
	samples = std::min(samples, m_mostSamples);
	glBindFramebuffer(GL_FRAMEBUFFER, m_frame);
	if (width == m_width && height == m_height && samples == m_samples) {
		return;
	}
	m_samples = samples;
	m_width = width;
	m_height = height;
	glBindRenderbuffer(GL_RENDERBUFFER, m_color);
	glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGBA8, width, height);
	glBindRenderbuffer(GL_RENDERBUFFER, m_depth);
	glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH_COMPONENT24, width, height);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, m_color);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_depth);
	checkFrame();
}

void OffscreenCanvas::finish(int image, int left, int bottom, int width, int height) {
	Image& target = m_images[image];
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, target.frame);
	if (target.width != m_width || target.height != m_height) {
		target.width = m_width;
		target.height = m_height;
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, target.texture);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, m_width, m_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target.texture, 0);
	}
	const int right = left + width;
	const int top = bottom + height;
	glBlitFramebuffer(left, bottom, right, top, left, bottom, right, top, GL_COLOR_BUFFER_BIT, GL_NEAREST);
	bindScreen();
}

} // namespace meshmaze
