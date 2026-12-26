#include "render/bloom.h"

#include "render/shaders.h"

#include <cmath>

namespace meshmaze {

namespace {

// Lo que mide de alto la mayor. Siempre lo mismo, para que el resplandor sea igual de ancho con cualquier resolución.
constexpr int kTallest = 360;

} // namespace

Bloom::Bloom()
	: m_brightProgram(std::string(shaders::kVersion) + shaders::kScreenVertex, std::string(shaders::kVersion) + shaders::kBrightFragment),
	  m_shrinkProgram(std::string(shaders::kVersion) + shaders::kScreenVertex, std::string(shaders::kVersion) + shaders::kShrinkFragment),
	  m_spreadProgram(std::string(shaders::kVersion) + shaders::kScreenVertex, std::string(shaders::kVersion) + shaders::kSpreadFragment) {
	glGenVertexArrays(1, &m_empty);
	for (Image& image : m_images) {
		glGenFramebuffers(1, &image.frame);
		glGenTextures(1, &image.texture);
	}
}

Bloom::~Bloom() {
	for (const Image& image : m_images) {
		glDeleteTextures(1, &image.texture);
		glDeleteFramebuffers(1, &image.frame);
	}
	glDeleteVertexArrays(1, &m_empty);
}

void Bloom::resize(double aspect) {
	const int widest = static_cast<int>(std::lround(kTallest * aspect));
	if (m_images[0].width == widest) {
		return;
	}
	for (std::size_t i = 0; i < m_images.size(); ++i) {
		Image& image = m_images[i];
		image.width = std::max(1, widest >> i);
		image.height = kTallest >> i;
		glBindTexture(GL_TEXTURE_2D, image.texture);
		// Con más precisión que en la pantalla: al sumarlas, pasan de 1.
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, image.width, image.height, 0, GL_RGBA, GL_FLOAT, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); // que lo de un lado no asome por el otro
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glBindFramebuffer(GL_FRAMEBUFFER, image.frame);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, image.texture, 0);
		checkFrame();
	}
}

GLuint Bloom::blur(GLuint picture, double aspect) {
	glActiveTexture(GL_TEXTURE0);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glBindVertexArray(m_empty);
	resize(aspect);
	// Pinta `target` entera a partir de otra imagen.
	const auto paint = [](const ShaderProgram& program, GLuint source, const Image& target) {
		glBindFramebuffer(GL_FRAMEBUFFER, target.frame);
		glViewport(0, 0, target.width, target.height);
		program.use();
		program.set("picture", 0);
		program.set("pixel", 1.0f / static_cast<float>(target.width), 1.0f / static_cast<float>(target.height));
		glBindTexture(GL_TEXTURE_2D, source);
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	};
	paint(m_brightProgram, picture, m_images[0]);
	for (std::size_t i = 1; i < m_images.size(); ++i) {
		paint(m_shrinkProgram, m_images[i - 1].texture, m_images[i]);
	}
	glEnable(GL_BLEND);
	glBlendFunc(GL_ONE, GL_ONE); // cada una se suma a la siguiente
	for (std::size_t i = m_images.size() - 1; i > 0; --i) {
		paint(m_spreadProgram, m_images[i].texture, m_images[i - 1]);
	}
	glDisable(GL_BLEND);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	return m_images[0].texture;
}

} // namespace meshmaze
