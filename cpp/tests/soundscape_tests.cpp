#include "core/soundscape.h"

#include "audio/music.h"
#include "audio/noise_maker.h"
#include "audio/synth.h"
#include "core/blueprint_text.h"
#include "core/hearing.h"
#include "core/progress.h"
#include "core/session.h"
#include "editor/editor.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>

using namespace meshmaze;

namespace {

// Un pasillo recto de esas celdas, con el inicio al oeste y la salida al este.
Blueprint createCorridor(int length) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	setLink(plan.layout, length - 1, South, true);
	return plan;
}

double loudnessOf(const Hearing& hearing) {
	return hearing.left + hearing.right;
}

const Hearing& pick(const std::array<Hearing, kNoiseCount>& heard, Noise noise) {
	return heard[static_cast<std::size_t>(noise)];
}

} // namespace

TEST_CASE("Los sonidos, los ambientes y la música de un nivel se escriben y se leen igual") {
	Blueprint plan = createCorridor(6);
	const std::string before = writeBlueprint(plan);
	CHECK(before.find("music") == std::string::npos); // el fichero de un nivel sin nada de esto sigue como siempre
	CHECK(before.find("sounds") == std::string::npos);
	CHECK(before.find("ambience") == std::string::npos);

	plan.music = Tune::Doom;
	plan.song = 4;
	for (int i = 1; i < kTuneCount; ++i) {
		plan.tunes[i] = static_cast<Tune>(i);
	}
	for (int i = 1; i < kNoiseCount; ++i) {
		plan.ambiences[i] = static_cast<Noise>(i);
		plan.sounds.push_back({static_cast<Noise>(i), i, 2 * i, i % 2 == 0});
	}
	const std::string text = writeBlueprint(plan);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	CHECK(error == "");
	REQUIRE(read);
	CHECK(*read == plan);
	CHECK(levelIdOf(plan) == levelIdOf(createCorridor(6))); // cambiar lo que se oye no borra los récords
}

TEST_CASE("Lo mal escrito de los sonidos se explica") {
	Blueprint plan = createCorridor(4);
	plan.music = Tune::Calm;
	plan.sounds = {{Noise::Bell, 2, 8, false}};
	const std::string text = writeBlueprint(plan);
	const auto problemWith = [&](const std::string& from, const std::string& to) {
		std::string changed = text;
		const std::size_t place = changed.find(from);
		REQUIRE(place != std::string::npos);
		changed.replace(place, from.size(), to);
		std::string error;
		CHECK_FALSE(readBlueprint(changed, error));
		return error;
	};
	CHECK(problemWith("music: calm", "music: jazz").find("'silence', 'heavy'") != std::string::npos);
	CHECK(problemWith("music: calm", "music:").find("'silence', 'heavy'") != std::string::npos);
	CHECK(problemWith("music: calm", "music: heavy 12").find("from 1 to 9") != std::string::npos);
	CHECK(problemWith("bell 3,1,1 8", "gong 3,1,1 8").find("'gong'") != std::string::npos);
	CHECK(problemWith("bell 3,1,1 8", "bell 9,1,1 8").find("outside the maze") != std::string::npos);
	CHECK(problemWith("bell 3,1,1 8", "bell 3,1,1 90").find("from 1 to 40") != std::string::npos);
	CHECK(problemWith("bell 3,1,1 8", "bell 3,1,1").find("a number was expected") != std::string::npos);
	CHECK(problemWith("bell 3,1,1 8", "bell 3,1,1 8 often").find("'often'") != std::string::npos);
	CHECK(problemWith("bell 3,1,1 8", "bell 3,1,1 8\nwind 3,1,1 8").find("already a sound") != std::string::npos);
}

TEST_CASE("Un sonido viene por los pasillos, de su lado y más fuerte cuanto más cerca") {
	Blueprint plan = createCorridor(12);
	plan.sounds = {{Noise::Bell, 11, 8, false}, {Noise::Wind, 2, 4, false}};
	Session session(plan);
	session.placeAt(centerOf(plan.layout.cellOf(0)), {0, 0}, false); // mirando al norte: el este queda a la derecha
	CHECK(loudnessOf(pick(hearNoises(session, 0), Noise::Bell)) == 0); // demasiado lejos
	const Hearing wind = pick(hearNoises(session, 0), Noise::Wind);
	CHECK(wind.right > wind.left);
	double last = 0;
	for (int cell = 5; cell < 12; ++cell) {
		session.placeAt(centerOf(plan.layout.cellOf(cell)), {0, 0}, false);
		const double now = loudnessOf(pick(hearNoises(session, 0), Noise::Bell));
		CHECK(now > last);
		last = now;
	}
	CHECK(loudnessOf(pick(hearNoises(session, 0), Noise::Rain)) == 0);

	// La celda de detrás de la pared está al lado en línea recta, pero hay que dar la vuelta.
	session.placeAt(centerOf(plan.layout.cellOf(12 + 2)), {0, 0}, false);
	CHECK(loudnessOf(pick(hearNoises(session, 0), Noise::Wind)) == 0);
}

TEST_CASE("Un ambiente se oye en toda su zona, por los dos lados, y fuera de ella no") {
	Blueprint plan = createCorridor(6);
	plan.ambiences[3] = plan.ambiences[4] = Noise::Rain;
	Session session(plan);
	for (int cell = 0; cell < 6; ++cell) {
		CAPTURE(cell);
		session.placeAt(centerOf(plan.layout.cellOf(cell)), {1, 0}, false);
		const Hearing rain = pick(hearNoises(session, 0), Noise::Rain);
		CHECK((rain.left > 0.2) == (cell == 3 || cell == 4));
		CHECK(rain.left == rain.right);
	}
}

TEST_CASE("Lo que suena de vez en cuando está unos segundos y se calla un rato, cada uno a su ritmo") {
	const SoundPlan one = {Noise::Thunder, 4, 8, true};
	const SoundPlan other = {Noise::Thunder, 9, 8, true};
	int heard = 0;
	int together = 0;
	for (int second = 0; second < 600; ++second) {
		const double power = noisePowerAt(one, second);
		CHECK((power >= 0 && power <= 1));
		heard += power > 0;
		together += power > 0 && noisePowerAt(other, second) > 0;
		CHECK(noisePowerAt({Noise::Wind, 4, 8, false}, second) == 1);
	}
	CHECK((heard > 100 && heard < 300));
	CHECK(together < heard / 2);
}

TEST_CASE("Cada sonido se puede repetir sin que se note la unión, y no satura") {
	for (int i = 1; i < kNoiseCount; ++i) {
		CAPTURE(i);
		const std::vector<float> loop = makeNoise(static_cast<Noise>(i));
		REQUIRE(loop.size() > static_cast<std::size_t>(3 * kAudioRate));
		float peak = 0;
		float jump = 0;
		for (std::size_t at = 0; at < loop.size(); ++at) {
			REQUIRE(std::isfinite(loop[at]));
			peak = std::max(peak, std::abs(loop[at]));
			jump = std::max(jump, std::abs(loop[(at + 1) % loop.size()] - loop[at]));
		}
		CHECK((peak > 0.2f && peak < 0.65f));
		CHECK(std::abs(loop.front() - loop.back()) <= jump * 0.8f); // de una vuelta a la siguiente, menos que por en medio
		CHECK(loop == makeNoise(static_cast<Noise>(i))); // siempre el mismo
	}
	CHECK(makeNoise(Noise::None).empty());
}

TEST_CASE("En silencio la música espera, y al volver sigue por donde iba") {
	Music music;
	Music other;
	const auto listen = [](Music& one, double seconds) {
		std::vector<float> samples(2 * static_cast<std::size_t>(seconds * kAudioRate));
		one.render(samples.data(), static_cast<int>(samples.size() / 2));
		return samples;
	};
	const auto peakOf = [](const std::vector<float>& samples, std::size_t from) {
		return *std::max_element(samples.begin() + static_cast<std::ptrdiff_t>(from), samples.end());
	};
	for (Music* one : {&music, &other}) {
		one->setVolume(1);
		one->choose(MusicStyle::Heavy, "abc");
		listen(*one, 3);
	}
	music.setSilent(true);
	const std::vector<float> hush = listen(music, 10);
	CHECK(peakOf(hush, 0) > 0.02f); // se va poco a poco
	CHECK(peakOf(hush, hush.size() * 9 / 10) == 0);
	music.setSilent(false);
	CHECK(peakOf(listen(music, 3), 0) > 0.05f);
	music.setSilent(true); // y si mientras tanto cambia de canción, al volver suena la nueva
	listen(music, 10);
	music.choose(MusicStyle::Doom, "abc");
	listen(music, 1);
	music.setSilent(false);
	Music fresh;
	fresh.setVolume(1);
	fresh.choose(MusicStyle::Doom, "abc");
	CHECK(peakOf(listen(music, 3), 0) > 0.05f);
}

TEST_CASE("Cada celda tiene la música de su zona o, si no, la del nivel") {
	Blueprint plan = createCorridor(4);
	CHECK(plan.tuneAt(0) == Tune::Usual);
	plan.music = Tune::Thrash;
	plan.tunes[2] = Tune::Silence;
	CHECK(plan.tuneAt(0) == Tune::Thrash);
	CHECK(plan.tuneAt(2) == Tune::Silence);
	CHECK(styleOf(plan.tuneAt(0)) == MusicStyle::Thrash);
	CHECK(styleOf(Tune::Heavy) == MusicStyle::Heavy);
	CHECK(styleOf(Tune::Calm) == MusicStyle::Calm);
}

TEST_CASE("En el editor los sonidos se ponen, se mueven tal como son y se quitan") {
	Editor editor(createCorridor(8));
	editor.tool = Tool::Sound;
	editor.noise = Noise::Clock;
	editor.reach = 4;
	editor.isRare = true;
	editor.press({3, -1}, false);
	editor.release();
	const SoundPlan clock = {Noise::Clock, 3, 4, true};
	CHECK(editor.blueprint().sounds == std::vector<SoundPlan>{clock});

	editor.noise = Noise::Bell; // arrastrar el que ya estaba no lo cambia
	editor.press({3, -1}, false);
	editor.drag({4, -1});
	editor.drag({6, -1});
	editor.release();
	CHECK(editor.blueprint().sounds == std::vector<SoundPlan>{{Noise::Clock, 6, 4, true}});
	CHECK(editor.undo() == 3);
	CHECK(editor.redo() == 6);

	editor.press({6, -1}, false); // un clic, sí
	editor.release();
	CHECK(editor.blueprint().sounds[0].noise == Noise::Bell);
	editor.press({6, -1}, true);
	editor.release();
	CHECK(editor.blueprint().sounds.empty());

	for (int cell = 0; cell < 16; ++cell) {
		editor.press({cell, -1}, false);
		editor.release();
	}
	CHECK(editor.blueprint().sounds.size() == 16);
	editor.chooseNextOption();
	CHECK(editor.noise == Noise::Birds);
	editor.chooseNextOption(2);
	CHECK(editor.noise == Noise::Wind); // «ninguno» no se ofrece
	editor.chooseNextOption(-1);
	CHECK(editor.noise == Noise::Crickets);
}

TEST_CASE("En el editor los ambientes y la música se pintan arrastrando") {
	Editor editor(createCorridor(8));
	editor.tool = Tool::Sound;
	editor.sound = SoundOption::Ambience;
	editor.noise = Noise::Waves;
	editor.press({1, -1}, false);
	editor.drag({4, -1});
	editor.release();
	editor.sound = SoundOption::Music;
	editor.tune = Tune::Calm;
	editor.press({4, -1}, false);
	editor.drag({6, -1});
	editor.release();
	editor.press({5, -1}, true);
	editor.release();
	editor.setMusic(Tune::Heavy, 2);
	const Blueprint& plan = editor.blueprint();
	for (int cell = 0; cell < 8; ++cell) {
		CAPTURE(cell);
		CHECK((plan.ambiences[cell] == Noise::Waves) == (cell >= 1 && cell <= 4));
		CHECK((plan.tunes[cell] == Tune::Calm) == (cell == 4 || cell == 6));
	}
	CHECK(plan.sounds.empty());
	CHECK((plan.music == Tune::Heavy && plan.song == 2));
	editor.chooseNextOption(1);
	CHECK(editor.tune == Tune::Silence);

	// Al crecer, las celdas nuevas siguen con lo de la de al lado; al encoger, lo de fuera se pierde.
	editor.setMusic(Tune::Heavy, 2);
	editor.sound = SoundOption::Source;
	editor.press({7, -1}, false);
	editor.release();
	editor.resize({7, 1, 2});
	CHECK(editor.blueprint().sounds.empty());
	CHECK(editor.blueprint().tunes[6] == Tune::Calm);
	editor.resize({9, 1, 2});
	CHECK(editor.blueprint().tunes[8] == Tune::Calm);
	editor.clear();
	CHECK_FALSE(editor.blueprint().hasTunes());
	CHECK(editor.blueprint().music == Tune::Heavy);
}

TEST_CASE("Lo que se oye se copia y se gira con su trozo") {
	Blueprint plan = createCorridor(5);
	plan.ambiences[1] = Noise::Rain;
	plan.tunes[2] = Tune::Doom;
	plan.sounds = {{Noise::Machine, 1, 16, true}};
	const Blueprint turned = turnBlock(copyBlock(plan, {{1, 0, 0}, 2, 1}));
	pasteBlock(plan, turned, {4, 0, 0});
	const int there = plan.layout.indexOf({4, 0, 0});
	const int below = plan.layout.indexOf({4, 0, 1});
	CHECK(plan.ambiences[there] == Noise::Rain);
	CHECK(plan.tunes[below] == Tune::Doom);
	CHECK(plan.sounds == std::vector<SoundPlan>{{Noise::Machine, 1, 16, true}, {Noise::Machine, there, 16, true}});
	wipeBlock(plan, {{4, 0, 0}, 1, 2});
	CHECK(plan.sounds.size() == 1);
	CHECK(plan.tunes[below] == Tune::Usual);
}

TEST_CASE("Se puede pedir que los niveles no cambien la música") {
	Progress progress;
	CHECK(progress.settings.levelMusic);
	progress.settings.levelMusic = false;
	CHECK_FALSE(Progress::fromText(progress.toText()).settings.levelMusic);
}
