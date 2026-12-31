#include "core/caption.h"

#include "core/language.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

constexpr double kSteadySeconds = 0.7; // lo que tarda en irse lo que no para de sonar: así no parpadea
constexpr double kFaintest = 0.05;	   // más flojo que esto, no se escribe
constexpr double kSteepest = 0.8;	   // desde aquí, está encima o debajo más que a un lado
constexpr double kNearest = 0.5;	   // tan cerca que no viene de ningún lado

// Los tres vigilantes corrientes son lo mismo con distinto aspecto.
const char* nameSource(Beast beast) {
	switch (beast) {
	case Beast::Serpent:
	case Beast::Worm:
	case Beast::Brute:
		return tr("Guard");
	case Beast::Trilobite:
		return tr("Shooter");
	case Beast::Soldier:
		return tr("Hunter");
	case Beast::Spider:
		return tr("Spider");
	case Beast::Spiderling:
		return tr("Small spider");
	case Beast::Colossus:
		return tr("The colossus");
	case Beast::Wraith:
		return tr("Wraith");
	case Beast::Flyer:
		return tr("Flyer");
	case Beast::Pursuer:
		return tr("Pursuer");
	case Beast::Guest:
	case Beast::Bellhop:
	case Beast::Cook:
		return tr("Zombie");
	}
	return "";
}

} // namespace

std::string captionOf(Beast beast, Cry cry) {
	const char* source = nameSource(beast);
	switch (cry) {
	case Cry::Sight:
		return tr("{}: battle cry", source);
	case Cry::Idle:
		return tr("{}: growl", source);
	case Cry::Pain:
		return tr("{}: groan", source);
	case Cry::Death:
		return tr("{}: last breath", source);
	}
	return "";
}

const char* captionOf(ThingSound sound) {
	switch (sound) {
	case ThingSound::DoorOpen:
		return tr("A door opens");
	case ThingSound::DoorClose:
		return tr("A door closes");
	case ThingSound::GateOpen:
		return tr("A colored door opens");
	case ThingSound::GateClose:
		return tr("A colored door closes");
	case ThingSound::LiftStart:
		return tr("A motor starts");
	case ThingSound::LiftStop:
		return tr("A motor stops");
	case ThingSound::WallSlide:
		return tr("A wall slides");
	case ThingSound::WallFall:
		return tr("A wall collapses");
	case ThingSound::WoodBreak:
		return tr("Wood breaks");
	case ThingSound::VaseBreak:
		return tr("A vase breaks");
	case ThingSound::GlassBreak:
		return tr("Glass breaks");
	case ThingSound::Explosion:
		return tr("Explosion");
	case ThingSound::FireballThrow:
		return tr("A ball of fire flies out");
	case ThingSound::FireballBurst:
		return tr("A ball of fire bursts");
	case ThingSound::TrapClick:
		return tr("A trap clicks");
	case ThingSound::NailsFly:
		return tr("Nails fly");
	case ThingSound::NailsHit:
		return tr("Metal hits a wall");
	case ThingSound::Blow:
		return tr("A blow");
	case ThingSound::CrusherShake:
		return tr("A crusher shakes");
	case ThingSound::CrusherFall:
		return tr("Something heavy falls");
	case ThingSound::GrenadeBounce:
		return tr("Something bounces");
	case ThingSound::SmokeHiss:
		return tr("Smoke hisses");
	case ThingSound::HeavyStep:
		return tr("Heavy steps");
	}
	return "";
}

void CaptionBoard::hear(const std::string& text, const Hearing& hearing) {
	put(text, hearing, kCaptionSeconds);
}

void CaptionBoard::hearSteady(const std::string& text, const Hearing& hearing) {
	if (strengthOf(hearing) >= kFaintest) {
		put(text, hearing, kSteadySeconds);
	}
}

void CaptionBoard::put(const std::string& text, const Hearing& hearing, double seconds) {
	const Caption caption = {text, hearing.way, std::min(strengthOf(hearing), 1.0), seconds};
	const auto same = std::find_if(m_captions.begin(), m_captions.end(), [&](const Caption& other) { return other.text == text; });
	if (same != m_captions.end()) {
		*same = caption;
		return;
	}
	if (m_captions.size() >= static_cast<std::size_t>(kMostCaptions)) {
		const auto faintest = std::min_element(m_captions.begin(), m_captions.end(), [](const Caption& one, const Caption& other) { return one.strength < other.strength; });
		if (faintest->strength >= caption.strength) {
			return;
		}
		m_captions.erase(faintest);
	}
	m_captions.push_back(caption);
}

void CaptionBoard::update(double seconds) {
	for (Caption& caption : m_captions) {
		caption.left -= seconds;
	}
	std::erase_if(m_captions, [](const Caption& caption) { return caption.left <= 0; });
}

Bearing bearingOf(const Vec3& way, const Basis& basis) {
	if (length(way) < kNearest) {
		return {};
	}
	const double up = dot(way, basis.up) / length(way);
	if (std::abs(up) > kSteepest) {
		return {.level = up > 0 ? 1 : -1};
	}
	const double right = dot(way, basis.right);
	const double ahead = dot(way, basis.forward);
	const double size = std::hypot(right, ahead);
	return {right / size, ahead / size};
}

} // namespace meshmaze
