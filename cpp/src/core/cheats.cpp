#include "core/cheats.h"

#include "core/language.h"

#include <iterator>

namespace meshmaze {

namespace {

// Los de DOOM, para lo más parecido que hay aquí. «idmypos» allí decía dónde se está; aquí, por dónde seguir. Los dos últimos
// no estaban.
constexpr const char* kCodes[] = {"iddqd", "idclip", "idkfa", "idmypos", "iddt", "idclev", "idfa", "idfly", "idgps"};
static_assert(std::size(kCodes) == kCheatCount);
constexpr const char* kOldWallsCode = "idspispopd"; // en el primer DOOM, «idclip» era este
constexpr std::size_t kLongestCode = 10;

} // namespace

bool Cheats::changeGame() const {
	for (int i = 0; i < kCheatCount; ++i) {
		if (active[i] && static_cast<Cheat>(i) != Cheat::Levels) {
			return true;
		}
	}
	return speed != 100;
}

const char* nameCheat(Cheat cheat) {
	const char* names[] = {
		tr("God mode"), tr("Walk through walls"), tr("All the keys"), tr("Endless hint"), tr("Whole map"), tr("All levels open"), tr("Endless ammo"), tr("Guided flight"), tr("Guiding arrow"),
	};
	static_assert(std::size(names) == kCheatCount);
	return names[static_cast<int>(cheat)];
}

const char* describeCheat(Cheat cheat) {
	const char* texts[] = {
		tr("Guards and spiders follow you, but can't hurt you"),
		tr("You fly through walls and closed doors"),
		tr("Every door opens when you get close"),
		tr("The way is always shown, and costs no time"),
		tr("The map shows the whole maze, guards and secrets included"),
		tr("Play any level, in any order"),
		tr("All the weapons, and they never run out"),
		tr("You fly to the exit by yourself, unseen, by way of the keys you need"),
		tr("An arrow points the way: to each key, its door and the exit"),
	};
	static_assert(std::size(texts) == kCheatCount);
	return texts[static_cast<int>(cheat)];
}

const char* codeOf(Cheat cheat) {
	return kCodes[static_cast<int>(cheat)];
}

std::optional<Cheat> CheatCodeReader::type(char letter) {
	m_typed += letter;
	if (m_typed.size() > kLongestCode) {
		m_typed.erase(0, 1);
	}
	for (int i = 0; i < kCheatCount; ++i) {
		const auto cheat = static_cast<Cheat>(i);
		if (m_typed.ends_with(kCodes[i]) || (cheat == Cheat::Walls && m_typed.ends_with(kOldWallsCode))) {
			m_typed.clear();
			return cheat;
		}
	}
	return std::nullopt;
}

} // namespace meshmaze
