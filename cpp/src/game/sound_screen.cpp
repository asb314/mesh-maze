// Opciones, Sonido, en App: el volumen de cada cosa, la música y lo que se escribe para quien no lo oye.
#include "game/app.h"

#include "core/language.h"
#include "view/palette.h"

#include <algorithm>
#include <iterator>

namespace meshmaze {

namespace {

const char* nameStyle(MusicStyle style) {
	const char* names[] = {tr("Heavy metal"), tr("Thrash metal"), tr("Doom metal"), tr("Calm")};
	static_assert(std::size(names) == kMusicStyleCount);
	return names[static_cast<int>(style)];
}

} // namespace

void App::applySound() {
	const Settings& settings = m_progress.settings;
	m_sounds.setVolume(settings.volume);
	m_sounds.setMusicVolume(settings.music);
	m_sounds.setEffectsVolume(settings.effects);
	m_sounds.setVoicesVolume(settings.voices);
	applyMusic();
}

void App::buildSoundMenu() {
	const Settings& settings = m_progress.settings;
	const auto yesOrNo = [](bool value) { return value ? tr("Yes") : tr("No"); };
	const auto nameVolume = [](int volume) { return volume == 0 ? std::string(tr("Off")) : std::to_string(volume); };
	const auto volumeOf = [this](int Settings::* volume) {
		return changeSetting([volume](Settings& s, int step) { s.*volume = std::clamp(s.*volume + step, 0, 10); });
	};
	m_menu.setItems({
		{tr("Volume"), {}, nameVolume(settings.volume), volumeOf(&Settings::volume)},
		{tr("Effects"), {}, nameVolume(settings.effects), volumeOf(&Settings::effects)}, // los del menú también lo son: se oye al cambiarlo
		{tr("Voices"), {}, nameVolume(settings.voices), [this, change = volumeOf(&Settings::voices)](int step) {
			 change(step);
			 if (m_progress.settings.voices > 0) {
				 m_sounds.playRecording(phraseFile(Phrase::FriendHere), {0.65, 0.65}, true); // para oír cómo queda
			 }
		 }},
		{tr("Music"), {}, nameVolume(settings.music), volumeOf(&Settings::music)},
		{tr("Music style"), {}, nameStyle(settings.musicStyle), changeSetting([](Settings& s, int step) {
			 s.musicStyle = static_cast<MusicStyle>((static_cast<int>(s.musicStyle) + step + kMusicStyleCount) % kMusicStyleCount);
		 })},
		{tr("Music chosen by each level"), {}, yesOrNo(settings.levelMusic), changeSetting([](Settings& s, int) { s.levelMusic = !s.levelMusic; })},
		{tr("Written sounds"), {}, yesOrNo(settings.soundCaptions), changeSetting([](Settings& s, int) { s.soundCaptions = !s.soundCaptions; })},
		{tr("Back"), [this] { goBack(); }},
	});
}

void App::drawSound() {
	m_canvas.drawText(tr("Sound"), 44, m_canvas.width() / 2, 44, palette::kText, Align::Center);
	placeSettings(142, 560);
	m_menu.drawRows(m_canvas);
}

} // namespace meshmaze
