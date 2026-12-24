#include "audio/metal_tune.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <numbers>

namespace meshmaze {

// Cómo es cada estilo. Un riff son dos compases, con una letra por semicorchea: mayúscula, el acorde abierto; minúscula,
// apagado con la palma; guion, sigue lo que sonaba. La letra dice cuántos semitonos sube: A es la cuerda más grave al
// aire; B, uno; D, tres...
struct Style {
	double tempo; // negras por minuto
	int lowest;	  // la nota de esa cuerda
	int turns;	  // veces que se repite el riff en cada parte
	double drive; // cuánta distorsión
	std::vector<std::string> verses;
	std::vector<std::string> choruses;
	std::vector<std::string> bridges;
	// La batería, un compás por parte: bombo, caja y platos, en la estrofa, el estribillo y el puente. En los platos, h es
	// el charles, r el grande y c el que se estrella.
	struct Beat {
		std::string_view kick;
		std::string_view snare;
		std::string_view cymbal;
	};
	Beat verse;
	Beat chorus;
	Beat bridge;
};

namespace {

constexpr int kBarSteps = 16;
constexpr int kRiffSteps = 2 * kBarSteps;
// El orden de las partes: a y b son las estrofas; c, el estribillo; d, el puente.
constexpr std::string_view kForm = "aabcabcdac";
// Los redobles con los que acaba cada parte, en su último medio compás: s la caja; m y l, los timbales.
constexpr std::string_view kFills[] = {"s-ssmmll", "s-s-mmll", "ssmmssll", "s--sm-l-"};
constexpr int kScale[] = {0, 2, 3, 5, 7, 8, 10}; // menor
constexpr double kEchoSeconds = 0.31;
constexpr double kTurn = 2 * std::numbers::pi;

const Style& styleOf(MusicStyle style) {
	static const Style kHeavy = {
		138, 40, 4, 9,
		{"a-aaa-aaD-a-F-D-a-aaa-aaG-F-D-B-", "A-----a-aaa-aaD-F---D---a-aaB---", "aaa-aaa-A---K---aaa-aaa-I---K---", "a-a-A-a-a-D-a-F-a-a-A-a-H-G-F-D-"},
		{"I-------K-------A---------------", "A-------I-------F-------K---H---", "F-------I-------K-------A---K---"},
		{"A-------aaa-B---A-------D---B---", "D-------aaa-F---G-------F---D---"},
		{"x-xxx-xxx---x-x-", "----x-------x---", "h-h-h-h-h-h-h-h-"},
		{"x---x-x-x-x-x---", "----x-------x---", "r---r---r---r---"},
		{"x-------x-x-----", "--------x-------", "c-------r---r---"},
	};
	static const Style kThrash = {
		184, 40, 6, 12,
		{"aaaaaaaaB---aaaaaaaaaaaaG-F-D-B-", "a-aaaaB-aaaaD-B-a-aaaaG-aaaaF-D-", "aaaaA-aaaaB-aaaaD-aaaaF-aaaaG-F-", "A-aaaaaaD-aaaaaaF-aaaaaaG-F-D-B-"},
		{"A-------I-------F-------K---H---", "A---A---K---K---I---I---H-------"},
		{"A---a-a-B---a-a-D---a-a-G---F---", "A-------B-------A-------G---F---"},
		{"x---x---x---x---", "--x---x---x---x-", "h-h-h-h-h-h-h-h-"},
		{"xxxxxxxxxxxxxxxx", "----x-------x---", "r---r---r---r---"},
		{"x--x--x-x--x--x-", "--------x-------", "c---r---r---r---"},
	};
	static const Style kDoom = {
		72, 36, 2, 14,
		{"A-------G-------F-----G-D-----B-", "A-----------B---A-------D---G---", "A---a-a-D---B---A-------------a-", "A-----A-F-------G-----F-D---B---"},
		{"I---------------K-------A-------", "A---------------F-------H-------"},
		{"A---------------B-------A-------", "A-------------B-A---------------"},
		{"x-----x-x-------", "--------x-------", "r---r---r---r---"},
		{"x---x---x-x-x---", "--------x-------", "r---r---r---r---"},
		{"x---------------", "--------x-------", "c---------------"},
	};
	return style == MusicStyle::Thrash ? kThrash : style == MusicStyle::Doom ? kDoom : kHeavy;
}

// Los tambores se calculan una vez, al empezar. Cada uno: un tono que baja, más un ruido entre dos frecuencias.
std::vector<float> makeDrum(double from, double to, double toneSeconds, double tone, double low, double high, double noiseSeconds, double noise) {
	Random random("tambor");
	Filter cutLow = Filter::highPass(low);
	Filter cutHigh = Filter::lowPass(high);
	std::vector<float> samples(static_cast<std::size_t>(std::max(toneSeconds, noiseSeconds) * kAudioRate));
	double phase = 0;
	for (std::size_t i = 0; i < samples.size(); ++i) {
		const double time = static_cast<double>(i) / kAudioRate;
		phase += (to + (from - to) * std::exp(-time / 0.03)) / kAudioRate;
		const double rub = cutHigh.next(cutLow.next(2 * random.next() - 1));
		const double end = std::min(1.0, static_cast<double>(samples.size() - i) / 200);
		samples[i] = static_cast<float>(end * (tone * std::sin(kTurn * phase) * std::exp(-6.9 * time / toneSeconds) + noise * rub * std::exp(-6.9 * time / noiseSeconds)));
	}
	return samples;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// Guitarra
// ---------------------------------------------------------------------------------------------

MetalTune::Guitar::Guitar(int delay, double drive, const std::string& seed)
	// Antes de distorsionar, menos graves y más medios: así las notas bajas no se embarullan. Después, el altavoz: sin él, la
	// distorsión suena a abeja. Refuerza el golpe grave y la púa, y quita agudos.
	: m_tight({Filter::highPass(160), Filter::peak(850, 0.6, 9)}),
	  m_cabinet({Filter::highPass(75), Filter::peak(120, 1.0, 4), Filter::peak(420, 1.0, -3), Filter::peak(2700, 0.9, 5), Filter::lowPass(5200, 0.8)}), m_random("guitarra:" + seed), m_delay(delay), m_drive(drive) {}

void MetalTune::Guitar::strike(int root, bool isMuted) {
	m_root = root;
	m_isMuted = isMuted;
	m_isSinging = false;
	m_countdown = m_delay + 1;
}

void MetalTune::Guitar::sing(int note) {
	m_root = note;
	m_isMuted = false;
	m_isSinging = true;
	m_countdown = m_delay + 1;
}

void MetalTune::Guitar::silence() {
	m_countdown = 0;
	for (PluckedString& string : m_strings) {
		string.damp(0.06);
	}
}

void MetalTune::Guitar::pluck() {
	const double detune = m_delay > 0 ? 1.0012 : 1; // tampoco afinan igual
	const double loudness = 0.9 + 0.2 * m_random.next();
	m_age = 0;
	if (m_isSinging) {
		m_strings[0].pluck(frequencyOf(m_root) * detune, 7, 0.12, loudness, m_random);
		return;
	}
	const int notes[] = {m_root, m_root + 7, m_root + 12};
	for (std::size_t i = 0; i < m_strings.size(); ++i) {
		m_strings[i].pluck(frequencyOf(notes[i]) * detune, m_isMuted ? 0.22 : 5, m_isMuted ? 0.42 : 0.15, loudness * (i == 0 ? 1 : 0.75), m_random);
	}
}

double MetalTune::Guitar::next() {
	if (m_countdown > 0 && --m_countdown == 0) {
		pluck();
	}
	m_age += 1.0 / kAudioRate;
	double sum = 0;
	if (m_isSinging) {
		const double sway = 0.004 * std::clamp((m_age - 0.2) / 0.3, 0.0, 1.0) * std::sin(kTurn * 5.6 * m_age);
		sum = 0.8 * m_strings[0].next(1 + sway);
	} else {
		for (PluckedString& string : m_strings) {
			sum += string.next();
		}
	}
	// Recortar las puntas crea agudos. Se hace dos veces por valor, con el punto medio, para que los que no caben suenen menos.
	double value = 0.4 * m_drive * sum;
	for (Filter& filter : m_tight) {
		value = filter.next(value);
	}
	double loud = 0.5 * (std::tanh(value) + std::tanh((value + m_last) / 2));
	m_last = value;
	for (Filter& filter : m_cabinet) {
		loud = filter.next(loud);
	}
	return loud;
}

// ---------------------------------------------------------------------------------------------
// Canción
// ---------------------------------------------------------------------------------------------

MetalTune::MetalTune(MusicStyle style, const std::string& seed)
	: m_style(styleOf(style)), m_random("metal:" + seed), m_root(m_style.lowest - m_random.below(3)),
	  m_stepLength(kAudioRate * 60 / (m_style.tempo * (0.96 + 0.08 * m_random.next())) / 4),
	  m_guitars({Guitar(0, m_style.drive, "izquierda"), Guitar(420, m_style.drive, "derecha")}),
	  m_leads({Guitar(0, 7, "primera"), Guitar(250, 7, "segunda")}),
	  m_bassTone({Filter::highPass(38), Filter::lowPass(1500)}),
	  m_drums({
		  makeDrum(190, 48, 0.32, 1.0, 1500, 6000, 0.03, 0.9),
		  makeDrum(260, 185, 0.16, 0.6, 900, 9000, 0.24, 0.8),
		  makeDrum(0, 0, 0.01, 0, 7500, 16000, 0.07, 0.7),
		  makeDrum(3100, 3100, 0.25, 0.08, 5500, 14000, 0.5, 0.45),
		  makeDrum(0, 0, 0.01, 0, 3500, 15000, 2.0, 0.75),
		  makeDrum(230, 150, 0.35, 0.9, 700, 5000, 0.06, 0.4),
		  makeDrum(150, 88, 0.45, 1.0, 500, 4000, 0.06, 0.4),
	  }) {
	const auto choose = [&](const std::vector<std::string>& options) { return m_random.below(static_cast<int>(options.size())); };
	const int first = choose(m_style.verses);
	const int count = static_cast<int>(m_style.verses.size());
	m_riffs = {m_style.verses[first], m_style.verses[(first + 1 + m_random.below(count - 1)) % count], m_style.choruses[choose(m_style.choruses)], m_style.bridges[choose(m_style.bridges)]};
	writeMelody();
	for (std::vector<float>& ear : m_echo) {
		ear.assign(static_cast<std::size_t>(kEchoSeconds * kAudioRate), 0.0f);
	}
}

// La nota de la escala que está a esos pasos por encima.
int MetalTune::stepAbove(int note, int steps) const {
	while (steps > 0) {
		++note;
		steps -= std::find(std::begin(kScale), std::end(kScale), (note - m_root + 120) % 12) != std::end(kScale);
	}
	return note;
}

// La melodía del estribillo: en los tiempos fuertes, notas del acorde que suena; en los demás, pasos cortos de la escala.
void MetalTune::writeMelody() {
	const std::string& riff = m_riffs[2];
	int chord = 0;
	int note = m_root + 31;
	for (int eighth = 0; eighth < kRiffSteps; ++eighth) { // dos vueltas del riff
		const char letter = riff[eighth * 2 % kRiffSteps];
		chord = letter >= 'A' && letter <= 'Z' ? letter - 'A' : chord;
		const bool isStrong = eighth % 4 == 0;
		if (!isStrong && m_random.next() > 0.45) {
			m_melody.push_back(-1);
			continue;
		}
		if (isStrong) {
			// La más cercana de las del acorde, sin salirse de la octava y media en la que mejor canta.
			int best = m_root + chord + 24;
			for (const int interval : {24, 31, 36, 43}) {
				const int option = m_root + chord + interval;
				const bool isInside = option >= m_root + 24 && option <= m_root + 44 && option != note;
				best = isInside && std::abs(option - note) < std::abs(best - note) ? option : best;
			}
			note = best;
		} else {
			note = m_random.next() < 0.5 && note < m_root + 41 ? stepAbove(note, 1) : stepAbove(note - 4, 1);
		}
		m_melody.push_back(note);
	}
	m_melody.back() = -1;
}

void MetalTune::hit(Drum drum, double loudness) {
	m_hits.push_back({drum, 0, loudness * (0.92 + 0.16 * m_random.next())});
}

void MetalTune::playDrums(int step, bool isIntro) {
	const char part = kForm[m_section];
	const Style::Beat& beat = part == 'c' ? m_style.chorus : part == 'd' ? m_style.bridge : m_style.verse;
	const int place = step % kBarSteps;
	if (step == 0 || (isIntro && step == kRiffSteps)) {
		hit(Drum::Crash, 0.9);
	}
	const char cymbal = beat.cymbal[place];
	if (cymbal != '-') {
		hit(cymbal == 'h' ? Drum::Hat : cymbal == 'r' ? Drum::Ride : Drum::Crash, place % 4 == 0 ? 1 : 0.7);
	}
	if (isIntro && step < kRiffSteps) {
		return; // la canción empieza con las guitarras solas
	}
	const int left = m_style.turns * kRiffSteps - step;
	if (left <= kBarSteps / 2) {
		const std::string_view fill = kFills[(m_section + m_step / 8) % std::size(kFills)];
		const char tom = fill[kBarSteps / 2 - left];
		if (tom != '-') {
			hit(tom == 's' ? Drum::Snare : tom == 'm' ? Drum::HighTom : Drum::LowTom, 0.95);
		}
		return;
	}
	if (beat.kick[place] == 'x') {
		hit(Drum::Kick, 1);
	}
	if (beat.snare[place] == 'x') {
		hit(Drum::Snare, 1);
	}
}

// Lo que empieza a sonar en esta semicorchea.
void MetalTune::playStep() {
	const char part = kForm[m_section];
	const char letter = m_riffs[part - 'a'][m_step % kRiffSteps];
	if (letter != '-') {
		const bool isMuted = letter >= 'a';
		const int root = m_root + letter - (isMuted ? 'a' : 'A');
		for (Guitar& guitar : m_guitars) {
			guitar.strike(root, isMuted);
		}
		m_bass.pluck(frequencyOf(root - 12), isMuted ? 0.5 : 3, 0.3, 1, m_random);
	}
	if (part == 'c' && m_step % 2 == 0) {
		const int note = m_melody[m_step / 2 % m_melody.size()];
		if (note >= 0) {
			m_leads[0].sing(note);
			m_leads[1].sing(stepAbove(note, 2)); // la segunda voz, una tercera por encima
		}
	} else if (part != 'c' && m_step == 0) {
		m_leads[0].silence();
		m_leads[1].silence();
	}
	playDrums(m_step, m_isFirst);
	if (++m_step == m_style.turns * kRiffSteps) {
		m_step = 0;
		m_section = (m_section + 1) % kForm.size();
		m_isFirst = false;
	}
}

void MetalTune::next(double& left, double& right) {
	if (m_untilStep <= 0) {
		m_untilStep += m_stepLength;
		playStep();
	}
	--m_untilStep;

	double snare = 0;
	double drums = 0;
	double cymbals = 0;
	for (Hit& hit : m_hits) {
		const double value = hit.loudness * m_drums[static_cast<int>(hit.drum)][hit.at++];
		const bool isCymbal = hit.drum == Drum::Hat || hit.drum == Drum::Ride || hit.drum == Drum::Crash;
		(isCymbal ? cymbals : hit.drum == Drum::Snare ? snare : drums) += value;
	}
	std::erase_if(m_hits, [this](const Hit& hit) { return hit.at >= m_drums[static_cast<int>(hit.drum)].size(); });

	double bass = m_bass.next();
	for (Filter& filter : m_bassTone) {
		bass = filter.next(bass);
	}
	bass = std::tanh(1.6 * bass);
	const double one = m_guitars[0].next();
	const double other = m_guitars[1].next();
	const double high = m_leads[0].next();
	const double low = m_leads[1].next();
	const double center = 0.19 * bass + 0.46 * drums + 0.46 * snare;
	left = center + 0.30 * one + 0.05 * other + 0.12 * cymbals + 0.17 * high + 0.07 * low;
	right = center + 0.05 * one + 0.30 * other + 0.15 * cymbals + 0.07 * high + 0.17 * low;

	const double fromLeft = m_echo[0][m_echoAt];
	const double fromRight = m_echo[1][m_echoAt];
	const double sent = 0.10 * snare + 0.07 * (high + low);
	m_echo[0][m_echoAt] = static_cast<float>(sent + 0.35 * fromRight);
	m_echo[1][m_echoAt] = static_cast<float>(sent + 0.35 * fromLeft);
	m_echoAt = (m_echoAt + 1) % m_echo[0].size();
	// Todo junto se aplasta un poco: así pega más sin saturar.
	left = 0.32 * std::tanh(1.3 * (left + fromLeft));
	right = 0.32 * std::tanh(1.3 * (right + fromRight));
}

} // namespace meshmaze
