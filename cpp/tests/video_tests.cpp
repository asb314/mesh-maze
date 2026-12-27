#include "audio/synth.h"
#include "video/video_file.h"

#include "doctest/doctest.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace meshmaze;

namespace {

std::string readFile(const std::filesystem::path& path) {
	std::ifstream file(path, std::ios::binary);
	return {std::istreambuf_iterator<char>(file), {}};
}

} // namespace

TEST_CASE("Un vídeo se guarda en un MP4, con su imagen y su sonido") {
	if (!VideoFile::isSupported()) {
		return; // fuera de Windows
	}
	const std::string name = "mesh_maze_vídeo.mp4"; // con acento, como puede ser la carpeta de alguien
	const std::string folder = std::filesystem::temp_directory_path().string();
	std::unique_ptr<VideoFile> video = VideoFile::create(folder + name, kAudioRate);
	REQUIRE(video);
	const std::vector<unsigned char> picture(static_cast<std::size_t>(kVideoWidth) * kVideoRows, 128); // todo gris
	const std::vector<float> sound(2 * kAudioRate / kVideoRate, 2.0f);								   // más fuerte de lo que cabe
	for (int frame = 0; frame < 10; ++frame) {
		REQUIRE(video->add(picture.data(), sound.data()));
	}
	CHECK(video->finish());
	video.reset();
	const std::filesystem::path saved = std::filesystem::path(folder) / std::filesystem::path(reinterpret_cast<const char8_t*>(name.c_str()));
	const std::string content = readFile(saved);
	CHECK(content.substr(4, 4) == "ftyp");
	CHECK(content.find("avc1") != std::string::npos);
	CHECK(content.find("mp4a") != std::string::npos);
	std::error_code error;
	std::filesystem::remove(saved, error);
}

TEST_CASE("Un vídeo no empieza donde no se puede escribir") {
	CHECK(VideoFile::create("no/existe/esta/carpeta/video.mp4", kAudioRate) == nullptr);
}
