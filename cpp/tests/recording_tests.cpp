#include "audio/sound_files.h"
#include "core/cry.h"
#include "core/language.h"
#include "core/talk.h"
#include "core/thing_sound.h"
#include "render/figure.h"

#include "doctest/doctest.h"

#include <cstdint>
#include <set>
#include <string>

using namespace meshmaze;

namespace {

// Un número de la cabecera de un WAV, que los guarda empezando por el byte más bajo.
std::uint32_t readNumber(std::span<const unsigned char> file, std::size_t at, int bytes) {
	std::uint32_t number = 0;
	for (int i = bytes - 1; i >= 0; --i) {
		number = number << 8 | file[at + i];
	}
	return number;
}

std::set<std::string> listRecordings() {
	std::set<std::string> names = {"player_hurt", "player_caught", "pistol", "shotgun", "lever", "flame"};
	for (int sound = 0; sound < kThingSoundCount; ++sound) {
		names.insert(thingFile(static_cast<ThingSound>(sound)));
	}
	for (int beast = 0; beast < kBeastCount; ++beast) {
		for (int cry = 0; cry < kCryCount; ++cry) {
			if (hasCry(static_cast<Beast>(beast), static_cast<Cry>(cry))) {
				names.insert(cryFile(static_cast<Beast>(beast), static_cast<Cry>(cry)));
			}
		}
	}
	for (int language = 0; language < kLanguageCount; ++language) {
		setLanguage(static_cast<Language>(language));
		for (int phrase = 0; phrase < kPhraseCount; ++phrase) {
			names.insert(phraseFile(static_cast<Phrase>(phrase)));
		}
	}
	setLanguage(Language::English);
	return names;
}

} // namespace

TEST_CASE("Las grabaciones están todas, y ninguna es demasiado larga") {
	for (const std::string& name : listRecordings()) {
		CAPTURE(name);
		const std::span<const unsigned char> file = findSoundFile(name);
		REQUIRE(file.size() > 1000);
		CHECK(std::string(file.begin(), file.begin() + 4) == "RIFF");
		CHECK(readNumber(file, 20, 2) == 0x11); // IMA ADPCM
		CHECK(readNumber(file, 22, 2) == 1);	// un solo canal
		// Más largas, se saldrían del anillo del eco (SoundPlayer::addEcho).
		const double seconds = static_cast<double>(file.size()) / readNumber(file, 28, 4);
		CHECK(seconds > 0.15); // los más cortos, los de un lanzaclavos
		CHECK(seconds < 2.7);
	}
	CHECK(findSoundFile("no está").empty());
}

TEST_CASE("Los gritos de un vigilante son los del monstruo que se dibuja") {
	const auto drawnAs = [](FigureKind kind, int variant) { return std::string(planOf(sheetOf({.kind = kind, .variant = variant})).file); };
	const auto fileOf = [](Beast beast) { return std::string("monster_") + nameBeast(beast); };
	for (int variant = 0; variant < kFigureVariants; ++variant) {
		CHECK(drawnAs(FigureKind::Guard, variant) == fileOf(static_cast<Beast>(variant)));
	}
	CHECK(kPlainBeasts == kFigureVariants);
	CHECK(drawnAs(FigureKind::Shooter, 0) == fileOf(Beast::Trilobite));
	CHECK(drawnAs(FigureKind::Hunter, 0) == fileOf(Beast::Soldier));
	CHECK(drawnAs(FigureKind::Spider, 0) == fileOf(Beast::Spider));
}
