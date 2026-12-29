#include "core/horde.h"

#include "core/random.h"
#include "core/session.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

namespace meshmaze {

namespace {

constexpr int kFirstWave = 4;		 // cuántos vienen en la primera, para una persona
constexpr int kMorePerWave = 2;		 // y cuántos más en cada una de las siguientes
constexpr double kMorePerPlayer = 0.6;
constexpr int kLongestWave = 60;
constexpr double kSeekSeconds = 1;	 // cada cuánto se fijan en dónde está la gente
constexpr double kTickSeconds = 3;	 // los últimos segundos antes de una oleada, que se oyen
constexpr double kLoseSeconds = 1;	 // lo que tarda en buscar a otro el que perseguía a quien acaba de caer

// Quiénes vienen: desde qué oleada y cuánto abundan, cuántos caben a la vez y los puntos que dan.
struct Breed {
	GuardKind kind;
	int firstWave;
	int share;
	int places;
	int points;
};
constexpr Breed kBreeds[] = {
	{GuardKind::Plain, 1, 6, 5, 10},
	{GuardKind::Shooter, 2, 3, 4, 15},
	{GuardKind::Hunter, 3, 3, 3, 15},
	{GuardKind::Flyer, 4, 3, 3, 20},
	{GuardKind::Spider, 5, 2, 2, 25},
	{GuardKind::Boss, kBossWaves, 0, 2, 100}, // va aparte
};

double crowdOf(Skill skill) {
	return skill == Skill::Calm ? 0.75 : skill == Skill::Nightmare ? 1.25 : 1;
}

} // namespace

const char* const kHordeTip = "Hold out! Things come back, and each fallen colossus frees a better weapon";

std::vector<GuardKind> listWave(int wave, int players, Skill skill, const std::string& seed) {
	const double count = (kFirstWave + kMorePerWave * (wave - 1)) * (1 + kMorePerPlayer * (players - 1)) * crowdOf(skill);
	Random random("oleada:" + std::to_string(wave) + ":" + seed);
	int shares = 0;
	for (const Breed& breed : kBreeds) {
		shares += breed.firstWave <= wave ? breed.share : 0;
	}
	std::vector<GuardKind> kinds;
	for (int left = std::min(kLongestWave, static_cast<int>(std::lround(count))); left > 0; --left) {
		int place = random.below(shares);
		const auto isChosen = [&](const Breed& breed) { return breed.firstWave <= wave && (place -= breed.share) < 0; };
		kinds.push_back(std::find_if(std::begin(kBreeds), std::end(kBreeds), isChosen)->kind);
	}
	for (const Breed& breed : kBreeds) {
		if (breed.firstWave == wave && breed.share > 0) {
			kinds.front() = breed.kind; // la clase que se estrena no falta
		}
	}
	if (wave % kBossWaves == 0) {
		const int bosses = wave > 3 * kBossWaves ? 2 : 1;
		kinds.insert(kinds.begin() + std::ssize(kinds) / 2, bosses, GuardKind::Boss);
	}
	return kinds;
}

int mostAtOnce(int wave, int players) {
	return std::min(12, 1 + 2 * players + wave / 2);
}

int pointsFor(GuardKind kind) {
	const auto breed = std::find_if(std::begin(kBreeds), std::end(kBreeds), [&](const Breed& other) { return other.kind == kind; });
	return breed == std::end(kBreeds) ? 0 : breed->points;
}

int biteOf(GuardKind kind) {
	return kind == GuardKind::Boss ? 2 : 1;
}

Blueprint planOfHorde(Blueprint arena) {
	arena.skill = traitsOf(arena.skill).hasGuards ? arena.skill : Skill::Calm; // de paseo no vendría nadie
	arena.guards.clear();
	for (const Breed& breed : kBreeds) {
		arena.guards.insert(arena.guards.end(), breed.places, {.cell = arena.layout.start, .patrol = Patrol::Still, .kind = breed.kind});
	}
	return arena;
}

// ---------------------------------------------------------------------------------------------
// Lo que hace la partida
// ---------------------------------------------------------------------------------------------

void Session::startHorde() {
	for (Maze* maze : {&m_walls, &m_roads, &m_tunnels, &m_skies}) {
		maze->start = -1; // aquí no hay ningún refugio
	}
	for (Guard& guard : m_guards) {
		guard.hide();
	}
	for (Spiderling& spiderling : m_spiderlings) {
		spiderling.hide();
	}
	m_haveDropped.assign(m_guards.size(), true);
	m_wounders.assign(m_guards.size(), -1);
	for (Item& item : m_items) {
		item.isSealed = std::find(std::begin(kGuardedWeapons), std::end(kGuardedWeapons), item.kind) != std::end(kGuardedWeapons);
	}
	m_breakLeft = kFirstBreak;
	forEach([&] { m_who == 0 ? appear(0) : appearBeside(0); });
}

void Session::stepHorde(double seconds) {
	for (Player& player : m_players) {
		player.streakLeft = std::max(0.0, player.streakLeft - seconds);
		player.mercy = std::max(0.0, player.mercy - seconds);
	}
	if (m_breakLeft > 0) {
		const double before = std::exchange(m_breakLeft, std::max(0.0, m_breakLeft - seconds));
		if (before <= kTickSeconds && std::ceil(m_breakLeft) < std::ceil(before)) {
			tellAll(GameEvent::EscapeTick);
		}
		if (m_breakLeft <= 0) {
			startWave();
		}
	} else if (enemiesLeft() == 0) {
		endWave();
	} else {
		sendEnemies(seconds);
		seekPeople(seconds);
	}
	if (!m_finished && findPlayer([] { return true; }) < 0) { // no queda nadie en pie
		m_finished = true;
		tellAll(GameEvent::MatchOver);
	}
}

void Session::startWave() {
	++m_wave;
	m_queue = listWave(m_wave, presentCount(), m_blueprint.skill, std::to_string(m_rules.round) + ":" + m_blueprint.seed);
	m_comeWait = 0;
	std::erase_if(m_items, [](const Item& item) { return item.isLoose; }); // lo que han soltado en la anterior y nadie ha querido
	for (Player& player : m_players) {
		player.leftItem = -1;
	}
	tellAll(GameEvent::WaveStarted);
}

// Todo vuelve a su sitio, y quien había caído, con las demás.
void Session::endWave() {
	forEach([&] { me().points += kWaveBonus * m_wave; });
	m_hasHeldOut = m_rules.waves > 0 && m_wave >= m_rules.waves;
	if (m_hasHeldOut) {
		m_finished = true;
		tellAll(GameEvent::MatchOver);
		return;
	}
	for (Item& item : m_items) {
		item.takenBy = item.isLoose ? item.takenBy : 0;
		item.returnLeft = 0;
	}
	const int partner = findPlayer([] { return true; });
	for (int number = 0; number < playerCount() && partner >= 0; ++number) {
		if (m_players[number].isDown) {
			m_players[number].isDown = false;
			const int watched = std::exchange(m_who, number);
			appearBeside(partner);
			m_who = watched;
		}
	}
	m_breakLeft = kWaveBreak;
	tellAll(GameEvent::WaveCleared);
}

int Session::enemiesLeft() const {
	return static_cast<int>(m_queue.size() + std::count_if(m_guards.begin(), m_guards.end(), [](const Guard& guard) { return guard.isAlive(); }));
}

// Van saliendo de uno en uno: el primero de la cola que tenga un sitio libre.
void Session::sendEnemies(double seconds) {
	m_comeWait -= seconds;
	const int standing = enemiesLeft() - static_cast<int>(m_queue.size());
	if (m_comeWait > 0 || standing >= mostAtOnce(m_wave, presentCount())) {
		return;
	}
	for (auto kind = m_queue.begin(); kind != m_queue.end(); ++kind) {
		const auto isFree = [&](const Guard& guard) { return guard.kind() == *kind && !guard.isAlive() && guard.secondsDead() > kHordeCorpseSeconds; };
		const auto place = std::find_if(m_guards.begin(), m_guards.end(), isFree);
		if (place != m_guards.end()) {
			bringIn(static_cast<std::size_t>(place - m_guards.begin()));
			m_queue.erase(kind);
			m_comeWait = kComeSeconds;
			return;
		}
	}
}

// Lejos de la gente y donde nadie lo vea aparecer.
void Session::bringIn(std::size_t number) {
	Guard& guard = m_guards[number];
	const int cell = chooseSpot(roadsOf(guard), playerCount(), 0.5);
	guard.comeAt(m_maze, cell);
	m_haveDropped[number] = false;
	m_wounders[number] = -1;
	m_preys[number] = nearestTo(guard.position());
	for (int daughter = 0; daughter < kBroodSize && isSpider(number); ++daughter) {
		m_spiderlings[firstDaughterOf(number) + daughter].comeAt(m_tunnels, cell);
	}
	m_seekWait = 0;
}

// Saben dónde está cada persona, y van hacia la más cercana. En cuanto la ven, la persiguen como siempre.
void Session::seekPeople(double seconds) {
	m_seekWait -= seconds;
	if (m_seekWait > 0) {
		return;
	}
	m_seekWait = kSeekSeconds;
	for (Guard& guard : m_guards) {
		const int cell = m_players[nearestTo(guard.position())].cell;
		guard.kind() == GuardKind::Hunter ? guard.intercept(roadsOf(guard), cell) : guard.seek(roadsOf(guard), cell);
	}
}

// Los puntos son para quien lo ha herido la última o, si ha sido cosa de la arena, para quien lo llevaba detrás.
void Session::rewardFall(std::size_t number) {
	const Guard& guard = m_guards[number];
	Player& player = m_players[m_wounders[number] >= 0 ? m_wounders[number] : m_preys[number]];
	player.streak = player.streakLeft > 0 ? std::min(kMostStreak, player.streak + 1) : 1;
	player.streakLeft = kStreakSeconds;
	player.points += pointsFor(guard.kind()) * player.streak;
	++m_kills;
	for (int daughter = 0; daughter < kBroodSize && isSpider(number); ++daughter) {
		m_spiderlings[firstDaughterOf(number) + daughter].die(); // caen con ella
	}
	if (guard.kind() == GuardKind::Boss) {
		releaseWeapon();
	}
}

// La primera de las que siguen guardadas, si es que en esta arena la hay.
void Session::releaseWeapon() {
	m_released.reset();
	for (const ItemKind kind : kGuardedWeapons) {
		for (Item& item : m_items) {
			if (item.isSealed && item.kind == kind) {
				item.isSealed = false;
				m_released = kind;
			}
		}
		if (m_released) {
			return;
		}
	}
}

// La persona a la que se mira ha caído: hasta la próxima oleada, ni hace nada ni nadie la busca.
void Session::dropOut(GameEvent reason) {
	++m_timesCaught;
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		if (m_preys[i] == m_who) {
			m_guards[i].rest(kLoseSeconds);
		}
	}
	releaseSpiderlings();
	Player player = newcomer();
	player.isDown = true;
	player.points = me().points;
	player.falls = me().falls + 1;
	player.downfall = me().downfall;
	player.events = std::move(me().events);
	player.position = player.previous = me().position;
	player.look = me().look;
	player.cell = me().cell;
	player.walked = me().walked;
	me() = std::move(player);
	tell(reason);
	tellOthers(GameEvent::PartnerCaught);
}

} // namespace meshmaze
