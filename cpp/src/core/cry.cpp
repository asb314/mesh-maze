#include "core/cry.h"

namespace meshmaze {

namespace {

// Se les oye algo más lejos que el zumbido. Un tiro se da de lejos: el dolor y la muerte llegan de más lejos aún.
constexpr double kGrowlRange = 10;
constexpr double kShoutRange = 16;
// Entre un gruñido y el siguiente, segundos: de ronda y persiguiendo al jugador.
constexpr double kLeastWait = 6;
constexpr double kWaitSpread = 9;
constexpr double kChasePace = 2.5; // persiguiéndolo gruñe estas veces más a menudo
constexpr double kZombiePace = 2;  // y un zombi, siempre: no zumba como los demás, y así se lo oye venir

} // namespace

Beast beastOf(const Session& session, std::size_t guard) {
	switch (session.guards()[guard].kind()) {
	case GuardKind::Spider:
		return Beast::Spider;
	case GuardKind::Shooter:
		return Beast::Trilobite;
	case GuardKind::Hunter:
		return Beast::Soldier;
	case GuardKind::Boss:
		return Beast::Colossus;
	case GuardKind::Wraith:
		return Beast::Wraith;
	case GuardKind::Flyer:
		return Beast::Flyer;
	case GuardKind::Pursuer:
		return Beast::Pursuer;
	case GuardKind::Zombie:
		return static_cast<Beast>(static_cast<int>(Beast::Guest) + guard % kZombieBeasts);
	case GuardKind::Plain:
		break;
	}
	return static_cast<Beast>(guard % kPlainBeasts);
}

const char* nameBeast(Beast beast) {
	static constexpr const char* kNames[] = {"serpent", "worm", "brute", "trilobite", "soldier", "spider", "spiderling", "colossus", "wraith", "flyer", "pursuer", "guest", "bellhop", "cook"};
	static_assert(std::size(kNames) == kBeastCount);
	return kNames[static_cast<int>(beast)];
}

std::string cryFile(Beast beast, Cry cry) {
	static constexpr const char* kCries[] = {"sight", "idle", "pain", "death"};
	return std::string(nameBeast(beast)) + '_' + kCries[static_cast<int>(cry)];
}

bool hasCry(Beast beast, Cry cry) {
	return beast == Beast::Spiderling ? cry == Cry::Death : beast != Beast::Pursuer || cry == Cry::Sight || cry == Cry::Idle;
}

CryListener::CryListener(const Session& session) : m_random("gritos:" + session.blueprint().seed) {
	// Los que ya están caídos no gritan ahora: en las oleadas empiezan así todos, y en una partida guardada puede haber alguno.
	for (const Guard& guard : session.guards()) {
		m_guards.push_back({.isAlive = guard.isAlive(), .wait = kLeastWait * m_random.next() + kWaitSpread * m_random.next()});
	}
	for (const Spiderling& spiderling : session.spiderlings()) {
		m_spiderlings.push_back(spiderling.isAlive());
	}
}

std::vector<HeardCry> CryListener::listen(const Session& session, double seconds) {
	std::vector<HeardCry> cries;
	const auto add = [&](Beast beast, Cry cry, const Vec3& position) {
		const double range = cry == Cry::Idle ? kGrowlRange : kShoutRange;
		const Hearing hearing = hearPoint(session, session.layout(), position, range);
		if (!isSilent(hearing)) {
			cries.push_back({beast, cry, hearing});
		}
	};
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		const Guard& guard = session.guards()[i];
		// Al que atonta el amigo le duele; una araña, un jefe, un espectro, un volador o un zombi que descansan después de dar, no. Ni un perseguidor.
		const bool isZombie = guard.kind() == GuardKind::Zombie;
		const bool isBiter = isZombie || guard.kind() == GuardKind::Spider || guard.kind() == GuardKind::Boss || guard.kind() == GuardKind::Wraith || guard.kind() == GuardKind::Flyer || isInvincible(guard.kind());
		const bool isStunned = guard.isResting() && !isBiter;
		Known& known = m_guards[i];
		const Known before = known;
		known.isAlive = guard.isAlive();
		known.isChasing = guard.isChasing();
		known.isHurting = guard.isInPain() || isStunned;
		if (!known.isAlive) {
			if (before.isAlive) {
				add(beastOf(session, i), Cry::Death, guard.position());
			}
			continue;
		}
		known.wait -= seconds * (known.isChasing ? kChasePace : 1) * (isZombie ? kZombiePace : 1);
		if (known.isHurting) {
			if (!before.isHurting) {
				add(beastOf(session, i), Cry::Pain, guard.position());
			}
		} else if (!before.isAlive || (known.isChasing && !before.isChasing)) { // también al levantarse
			add(beastOf(session, i), Cry::Sight, guard.position());
		} else if (known.wait <= 0) {
			add(beastOf(session, i), Cry::Idle, guard.position());
		} else {
			continue;
		}
		if (known.wait <= 0 || known.isChasing != before.isChasing) {
			known.wait = kLeastWait + kWaitSpread * m_random.next();
		}
	}
	for (std::size_t i = 0; i < m_spiderlings.size(); ++i) {
		const Spiderling& spiderling = session.spiderlings()[i];
		if (m_spiderlings[i] && !spiderling.isAlive()) {
			add(Beast::Spiderling, Cry::Death, spiderling.position());
		}
		m_spiderlings[i] = spiderling.isAlive();
	}
	return cries;
}

} // namespace meshmaze
