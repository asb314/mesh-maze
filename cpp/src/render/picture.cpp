#include "render/picture.h"

#include <png.h>

#include <cstdlib>
#include <stdexcept>
#include <string>

namespace meshmaze {

namespace {

// Dos colores que se distinguen menos que esto cuentan como el mismo.
constexpr int kSameColor = 60;

bool isAlike(const std::uint8_t* a, const std::uint8_t* b) {
	int difference = 0;
	for (int i = 0; i < 4; ++i) {
		difference += std::abs(a[i] - b[i]);
	}
	return difference < kSameColor;
}

} // namespace

Picture readPng(std::span<const unsigned char> bytes) {
	png_image image = {};
	image.version = PNG_IMAGE_VERSION;
	if (png_image_begin_read_from_memory(&image, bytes.data(), bytes.size()) == 0) {
		throw std::runtime_error(std::string("PNG: ") + image.message);
	}
	image.format = PNG_FORMAT_RGBA;
	Picture picture{static_cast<int>(image.width), static_cast<int>(image.height), {}};
	picture.pixels.resize(PNG_IMAGE_SIZE(image));
	if (png_image_finish_read(&image, nullptr, picture.pixels.data(), 0, nullptr) == 0) {
		throw std::runtime_error(std::string("PNG: ") + image.message);
	}
	for (std::size_t i = 0; i < picture.pixels.size(); i += 4) {
		for (std::size_t channel = i; channel < i + 3; ++channel) {
			picture.pixels[channel] = static_cast<std::uint8_t>(picture.pixels[channel] * picture.pixels[i + 3] / 255);
		}
	}
	return picture;
}

std::vector<std::uint8_t> writePng(const Picture& picture) {
	std::vector<std::uint8_t> colors; // sin la opacidad: en lo dibujado por la tarjeta gráfica no siempre es uno
	colors.reserve(picture.pixels.size() / 4 * 3);
	for (std::size_t i = 0; i + 3 < picture.pixels.size(); i += 4) {
		colors.insert(colors.end(), {picture.pixels[i], picture.pixels[i + 1], picture.pixels[i + 2]});
	}
	png_image image = {};
	image.version = PNG_IMAGE_VERSION;
	image.width = static_cast<png_uint_32>(picture.width);
	image.height = static_cast<png_uint_32>(picture.height);
	image.format = PNG_FORMAT_RGB;
	png_alloc_size_t size = PNG_IMAGE_PNG_SIZE_MAX(image); // lo más que puede ocupar
	std::vector<std::uint8_t> bytes(size);
	if (png_image_write_to_memory(&image, bytes.data(), &size, 0, colors.data(), 0, nullptr) == 0) {
		return {};
	}
	bytes.resize(size);
	return bytes;
}

// El método se llama EPX: cada píxel se parte en cuatro y, si los dos vecinos de una esquina se parecen entre sí pero
// no a los otros dos, por ahí pasa una diagonal y el trozo toma su color.
Picture enlarge(const Picture& picture) {
	Picture result{2 * picture.width, 2 * picture.height, {}};
	result.pixels.resize(4 * picture.pixels.size());
	constexpr std::uint8_t kEmpty[4] = {};
	const auto pixelAt = [&](int x, int y) {
		return x < 0 || y < 0 || x >= picture.width || y >= picture.height ? kEmpty : picture.at(x, y);
	};
	for (int y = 0; y < picture.height; ++y) {
		for (int x = 0; x < picture.width; ++x) {
			for (int corner = 0; corner < 4; ++corner) {
				const int right = corner % 2;
				const int low = corner / 2;
				const std::uint8_t* beside = pixelAt(x + 2 * right - 1, y);
				const std::uint8_t* above = pixelAt(x, y + 2 * low - 1);
				const std::uint8_t* otherSide = pixelAt(x + 1 - 2 * right, y);
				const std::uint8_t* below = pixelAt(x, y + 1 - 2 * low);
				const bool isDiagonal = isAlike(beside, above) && !isAlike(beside, below) && !isAlike(above, otherSide);
				std::uint8_t* target = result.at(2 * x + right, 2 * y + low);
				for (int channel = 0; channel < 4; ++channel) {
					target[channel] = isDiagonal ? static_cast<std::uint8_t>((beside[channel] + above[channel]) / 2) : picture.at(x, y)[channel];
				}
			}
		}
	}
	return result;
}

Picture soften(const Picture& picture) {
	Picture result = picture;
	for (int y = 1; y + 1 < picture.height; ++y) {
		for (int x = 1; x + 1 < picture.width; ++x) {
			for (int channel = 0; channel < 4; ++channel) {
				int sum = 0;
				for (int dy = -1; dy <= 1; ++dy) {
					for (int dx = -1; dx <= 1; ++dx) {
						sum += picture.at(x + dx, y + dy)[channel] * (2 - std::abs(dx)) * (2 - std::abs(dy));
					}
				}
				result.at(x, y)[channel] = static_cast<std::uint8_t>(sum / 16);
			}
		}
	}
	return result;
}

} // namespace meshmaze
