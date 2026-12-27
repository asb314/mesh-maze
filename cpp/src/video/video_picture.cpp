#include "video/video_picture.h"

#include "render/shaders.h"
#include "video/video_file.h"

namespace meshmaze {

VideoPicture::Image VideoPicture::createImage(GLint inside, GLenum format, int width, int height) {
	Image image;
	glGenTextures(1, &image.texture);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, image.texture);
	glTexImage2D(GL_TEXTURE_2D, 0, inside, width, height, 0, format, GL_UNSIGNED_BYTE, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glGenFramebuffers(1, &image.frame);
	glBindFramebuffer(GL_FRAMEBUFFER, image.frame);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, image.texture, 0);
	checkFrame();
	bindScreen();
	return image;
}

VideoPicture::VideoPicture()
	: m_picture(createImage(GL_RGBA8, GL_RGBA, kVideoWidth, kVideoHeight)), m_coded(createImage(GL_R8, GL_RED, kVideoWidth, kVideoRows)),
	  m_program(std::string(shaders::kVersion) + shaders::kScreenVertex, std::string(shaders::kVersion) + shaders::kVideoFragment),
	  m_bytes(static_cast<std::size_t>(kVideoWidth) * kVideoRows) {
	glGenVertexArrays(1, &m_empty);
}

VideoPicture::~VideoPicture() {
	glDeleteVertexArrays(1, &m_empty);
	for (const Image& image : {m_picture, m_coded}) {
		glDeleteFramebuffers(1, &image.frame);
		glDeleteTextures(1, &image.texture);
	}
}

void VideoPicture::start() {
	setScreen(m_picture.frame);
}

const unsigned char* VideoPicture::finish() {
	glBindFramebuffer(GL_FRAMEBUFFER, m_coded.frame);
	glViewport(0, 0, kVideoWidth, kVideoRows);
	glDisable(GL_BLEND);
	glDisable(GL_DEPTH_TEST);
	m_program.use();
	m_program.set("picture", 0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, m_picture.texture);
	glBindVertexArray(m_empty);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glReadPixels(0, 0, kVideoWidth, kVideoRows, GL_RED, GL_UNSIGNED_BYTE, m_bytes.data());
	setScreen(0);
	return m_bytes.data();
}

void VideoPicture::show(const Viewport& place) const {
	glBindFramebuffer(GL_READ_FRAMEBUFFER, m_picture.frame);
	glBlitFramebuffer(0, 0, kVideoWidth, kVideoHeight, place.left, place.bottom, place.left + place.width, place.bottom + place.height, GL_COLOR_BUFFER_BIT, GL_LINEAR);
	bindScreen();
}

} // namespace meshmaze
