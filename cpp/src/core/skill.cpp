#include "core/skill.h"

#include <iterator>

namespace meshmaze {

const SkillTraits& traitsOf(Skill skill) {
	// El jugador anda a 1,7 celdas por segundo y un vigilante lo persigue a 1,4: con más de 1,2 por velocidad, no habría quien
	// se le escapase.
	static constexpr SkillTraits kTraits[] = {
		{.speed = 0.85, .sight = 0.8, .pause = 1.5, .memory = 1, .hearing = 1, .doLead = false, .hearts = 4, .areClever = false, .riseSeconds = 0},
		{.speed = 1, .sight = 1, .pause = 1, .memory = 1, .hearing = 1, .doLead = false, .hearts = 3, .areClever = false, .riseSeconds = 0},
		{.speed = 1.15, .sight = 1.4, .pause = 0.5, .memory = 1.6, .hearing = 1.5, .doLead = true, .hearts = 3, .areClever = true, .riseSeconds = 20},
		{.speed = 1, .sight = 1, .pause = 1, .memory = 1, .hearing = 1, .doLead = false, .hearts = 4, .areClever = false, .riseSeconds = 0, .hasGuards = false},
	};
	static_assert(std::size(kTraits) == kSkillCount);
	return kTraits[static_cast<int>(skill)];
}

bool isPresent(Presence presence, Skill skill) {
	return traitsOf(skill).hasGuards && (presence == Presence::Always || skill == Skill::Nightmare || (presence == Presence::FromNormal && skill == Skill::Normal));
}

const char* fileNameOf(Skill skill) {
	static constexpr const char* kNames[] = {"calm", "normal", "nightmare", "stroll"};
	static_assert(std::size(kNames) == kSkillCount);
	return kNames[static_cast<int>(skill)];
}

} // namespace meshmaze
