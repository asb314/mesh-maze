// Aguantar oleadas.
#include "bot.h"
#include "core/arena.h"
#include "core/cry.h"
#include "core/recording.h"
#include "core/score.h"
#include "core/trig.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

Session createHorde(const Blueprint& plan, int players = 1, PartyRules rules = {}) {
	rules.mode = PartyMode::Horde;
	return Session(plan, players, rules);
}

Blueprint ring() {
	return createArena(listArenas()[0]);
}

void wait(Session& session, double seconds) {
	for (int frame = 0; frame < seconds / kFrame && !session.isFinished(); ++frame) {
		session.step({}, kFrame);
	}
}

int count(const Session& session, int who, GameEvent event) {
	const std::vector<GameEvent>& events = session.player(who).events;
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

int standingCount(const Session& session) {
	return static_cast<int>(std::count_if(session.guards().begin(), session.guards().end(), [](const Guard& guard) { return guard.isAlive(); }));
}

// El vigilante más cercano que ve la persona a la que se mira o, si no ve a ninguno, el más cercano. Nada, si no hay.
const Guard* findEnemy(const Session& session, bool& isSeen) {
	const Guard* nearest = nullptr;
	isSeen = false;
	for (const Guard& guard : session.guards()) {
		if (!guard.isAlive()) {
			continue;
		}
		const bool isInView = canSee(session.walls(), session.hasGravity(), session.currentCell(), session.maze().indexAt(guard.position()), 12);
		const auto gapTo = [&](const Guard& other) { return length(other.position() - session.position()); };
		if (!nearest || (isInView && !isSeen) || (isInView == isSeen && gapTo(guard) < gapTo(*nearest))) {
			nearest = &guard;
			isSeen = isInView;
		}
	}
	return nearest;
}

void aimAt(Session& session, const Vec3& point) {
	const Vec3 way = point - session.position();
	session.turn(angleOf(way[0], -way[2]) - session.look().yaw, std::asin(way[1] / std::max(1e-6, length(way))) - session.look().pitch);
}

// Un momento de quien juega sin mucha maña: dispara al que ve y, si no ve a nadie, va hacia el más cercano.
void playMoment(Session& session) {
	bool isSeen = false;
	const Guard* enemy = findEnemy(session, isSeen);
	if (!enemy) {
		wait(session, 0.1);
		return;
	}
	if (isSeen) {
		aimAt(session, enemy->position());
		for (int frame = 0; frame < 12 && !session.isFinished(); ++frame) {
			session.step({.fire = true}, kFrame);
		}
		return;
	}
	const std::vector<int> path = findPath(session.maze(), session.currentCell(), session.maze().indexAt(enemy->position()));
	if (path.size() < 2 || !Bot(session).stepTo(path[1])) {
		wait(session, 0.1);
	}
}

Cheats invincible() {
	Cheats cheats;
	cheats.set(Cheat::God, true);
	cheats.set(Cheat::Ammo, true);
	return cheats;
}

// Juega hasta que acabe la oleada que empieza ahora. False, si tarda demasiado.
bool clearWave(Session& session) {
	const int wave = session.wave() + (session.breakLeft() > 0 ? 1 : 0);
	const double limit = session.seconds() + 400;
	while (!session.isFinished() && (session.wave() < wave || session.breakLeft() <= 0) && session.seconds() < limit) {
		playMoment(session);
	}
	return session.seconds() < limit;
}

} // namespace

TEST_CASE("Cada oleada trae a más vigilantes y de más clases, y cada tres, un coloso") {
	const auto has = [](const std::vector<GuardKind>& wave, GuardKind kind) { return std::count(wave.begin(), wave.end(), kind); };
	std::size_t before = 0;
	for (int wave = 1; wave <= 30; ++wave) {
		CAPTURE(wave);
		const std::vector<GuardKind> kinds = listWave(wave, 1, Skill::Normal, "a");
		CHECK(kinds == listWave(wave, 1, Skill::Normal, "a"));
		CHECK(has(kinds, GuardKind::Boss) == (wave % kBossWaves != 0 ? 0 : wave < 12 ? 1 : 2));
		CHECK(has(kinds, GuardKind::Wraith) == 0);
		const std::size_t others = kinds.size() - has(kinds, GuardKind::Boss);
		CHECK(others >= before);
		CHECK(others <= 60);
		before = others;
		CHECK(listWave(wave, 4, Skill::Normal, "a").size() >= kinds.size());
		CHECK(listWave(wave, 1, Skill::Calm, "a").size() <= kinds.size());
		CHECK(listWave(wave, 1, Skill::Nightmare, "a").size() >= kinds.size());
	}
	CHECK(has(listWave(1, 1, Skill::Normal, "a"), GuardKind::Plain) == 4);
	CHECK(has(listWave(2, 1, Skill::Normal, "a"), GuardKind::Shooter) > 0);
	CHECK(has(listWave(3, 1, Skill::Normal, "a"), GuardKind::Hunter) > 0);
	CHECK(has(listWave(4, 1, Skill::Normal, "a"), GuardKind::Flyer) > 0);
	CHECK(has(listWave(5, 1, Skill::Normal, "a"), GuardKind::Spider) > 0);
	CHECK(listWave(7, 1, Skill::Normal, "a") != listWave(7, 1, Skill::Normal, "b"));
}

TEST_CASE("Aguantar oleadas empieza con un respiro, y los vigilantes salen lejos y sin que nadie los vea") {
	for (const Arena& arena : listArenas()) {
		CAPTURE(std::string(arena.id));
		Session session = createHorde(createArena(arena));
		CHECK(session.wave() == 0);
		CHECK(session.hasWeapon(Weapon::Pistol));
		CHECK(session.hearts() == kArenaHearts);
		CHECK(session.hintPath().empty());
		CHECK(standingCount(session) == 0);
		CHECK_FALSE(session.isHidden());
		wait(session, kFirstBreak - 0.5);
		CHECK(session.wave() == 0);
		wait(session, 0.6);
		REQUIRE(session.wave() == 1);
		CHECK(count(session, 0, GameEvent::WaveStarted) == 1);
		const int total = static_cast<int>(listWave(1, 1, Skill::Normal, "").size());
		CHECK(session.enemiesLeft() == total);
		std::vector<bool> wasStanding(session.guards().size(), false);
		for (double left = 10; left > 0 && standingCount(session) < 3; left -= kFrame) {
			session.step({}, kFrame);
			for (std::size_t i = 0; i < wasStanding.size(); ++i) {
				const Guard& guard = session.guards()[i];
				if (guard.isAlive() && !wasStanding[i]) { // recién salido
					const int cell = session.maze().indexAt(guard.position());
					CHECK(stepsFrom(session.maze(), cell)[session.currentCell()] >= 4);
					CHECK_FALSE(canSee(session.walls(), session.hasGravity(), session.currentCell(), cell));
				}
				wasStanding[i] = guard.isAlive();
			}
		}
		CHECK(standingCount(session) == 3);
		CHECK(standingCount(session) <= mostAtOnce(1, 1));
		CHECK(session.enemiesLeft() == total);
	}
}

TEST_CASE("Van a por quien se queda quieto, y si cae a solas, se ha acabado") {
	for (const Arena& arena : listArenas()) {
		CAPTURE(std::string(arena.id));
		Session session = createHorde(createArena(arena));
		const int start = session.currentCell();
		double sinceHit = kMercySeconds;
		while (!session.isFinished() && session.seconds() < 110) {
			const int before = session.hearts();
			session.step({}, kFrame);
			sinceHit += kFrame;
			if (session.hearts() < before) {
				CHECK(sinceHit >= kMercySeconds - kFrame); // aunque lo rodeen
				sinceHit = 0;
			}
			if (!session.isFinished()) {
				for (const Guard& guard : session.guards()) {
					CHECK((!guard.isAlive() || length(guard.position() - session.position()) > 0.2)); // ni se le meten encima
				}
			}
		}
		CHECK(session.currentCell() == start);
		REQUIRE(session.isFinished());
		CHECK_FALSE(session.hasHeldOut());
		CHECK(session.wave() == 1);
		CHECK(count(session, 0, GameEvent::Struck) >= 1); // no lo tumban del primer golpe
		CHECK(count(session, 0, GameEvent::Caught) == 1);
		CHECK(count(session, 0, GameEvent::MatchOver) == 1);
		CHECK(session.player(0).falls == 1);
		CHECK(session.challenges() == 0);
	}
}

TEST_CASE("Al empezar no se oye morir a nadie, aunque los vigilantes aún no hayan salido") {
	Session session = createHorde(ring());
	CryListener listener(session);
	for (int frame = 0; frame < 120; ++frame) {
		session.step({}, kFrame);
		CHECK(listener.listen(session, kFrame).empty());
	}
}

TEST_CASE("Disparar sin parar no deja clavados a los que lo oyen") {
	Session session = createHorde(ring());
	session.setCheats(invincible());
	const auto gap = [&] {
		double least = 100;
		for (const Guard& guard : session.guards()) {
			least = guard.isAlive() ? std::min(least, length(guard.position() - session.position())) : least;
		}
		return least;
	};
	session.turn(0, -1.5); // al suelo
	while (gap() > 0.5 && session.seconds() < 40) {
		session.step({.fire = true}, kFrame);
	}
	CHECK(session.seconds() < 40);
}

TEST_CASE("Derribar vigilantes da puntos, y más si es seguido") {
	Session session = createHorde(ring());
	session.setCheats(invincible());
	int kills = 0;
	int streak = 0;
	int points = 0;
	double last = -100;
	while (count(session, 0, GameEvent::WaveCleared) == 0) {
		playMoment(session);
		REQUIRE(session.seconds() < 300);
		CHECK(session.killCount() <= kills + 1); // en la primera son todos iguales, y con la pistola caen de uno en uno
		if (session.killCount() > kills) {
			kills = session.killCount();
			// Se mira cada décima, así que el límite no se puede apurar.
			const double gap = session.seconds() - last;
			REQUIRE((gap < kStreakSeconds - 0.3 || gap > kStreakSeconds + 0.6 || session.player(0).streak > 0));
			streak = gap < kStreakSeconds - 0.3 ? std::min(kMostStreak, streak + 1) : gap > kStreakSeconds + 0.6 ? 1 : session.player(0).streak;
			points += 10 * streak;
			last = session.seconds();
			CHECK(session.player(0).streak == streak);
			CHECK((session.player(0).points == points || session.player(0).points == points + kWaveBonus));
		}
	}
	CHECK(kills == 4);
	CHECK(session.player(0).points == points + kWaveBonus);
	CHECK(pointsOf(session, 0) == session.player(0).points);
}

TEST_CASE("Con todas las armas y sin que le hagan daño, alguien aguanta las nueve en cualquier arena") {
	for (const Arena& arena : listArenas()) {
		CAPTURE(std::string(arena.id));
		Session session = createHorde(createArena(arena));
		session.setCheats(invincible());
		const auto isInArena = [&](ItemKind kind) { return std::any_of(session.items().begin(), session.items().end(), [&](const Item& item) { return item.kind == kind; }); };
		const auto isSealed = [&](ItemKind kind) { return std::any_of(session.items().begin(), session.items().end(), [&](const Item& item) { return item.kind == kind && item.isSealed; }); };
		int total = 0;
		for (int wave = 1; wave <= 9; ++wave) {
			CAPTURE(wave);
			CHECK(isSealed(ItemKind::Launcher) == (isInArena(ItemKind::Launcher) && wave <= (isInArena(ItemKind::Plasma) ? 6 : 3)));
			REQUIRE(clearWave(session));
			total += static_cast<int>(listWave(wave, 1, Skill::Normal, "0:" + session.blueprint().seed).size());
			CHECK(session.killCount() == total);
			CHECK(session.enemiesLeft() == 0);
		}
		CHECK(session.isFinished());
		CHECK(session.hasHeldOut());
		CHECK(count(session, 0, GameEvent::BossFallen) == 3);
	}
}

TEST_CASE("En una arena, la munición que se lleva tiene un límite") {
	Session session = createHorde(ring());
	Cheats cheats;
	cheats.set(Cheat::God, true);
	session.setCheats(cheats);
	std::array<int, kWeaponCount> most = {};
	while (session.wave() < 4 && !session.isFinished() && session.seconds() < 300) {
		playMoment(session);
		for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
			most[weapon] = std::max(most[weapon], session.player(0).ammo[weapon]);
		}
		if (session.breakLeft() > 0) { // entre oleadas, a por lo que haya
			for (const Item& item : session.items()) {
				if (!session.hasTaken(item) && item.kind == ItemKind::Ammo) {
					Bot(session).goTo(item.cell);
					break;
				}
			}
		}
	}
	for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
		CAPTURE(weapon);
		CHECK(most[weapon] <= kMostLoads * traitsOf(static_cast<Weapon>(weapon)).loaded);
	}
	CHECK(most[static_cast<int>(Weapon::Shotgun)] == kMostLoads * traitsOf(Weapon::Shotgun).loaded); // y se llega a él
	CHECK(session.stars() == 0);
}

TEST_CASE("En compañía, quien cae espera a la próxima oleada y vuelve junto a quien sigue en pie") {
	Session session = createHorde(ring(), 2);
	CHECK(stepsFrom(session.maze(), session.player(0).cell)[session.player(1).cell] <= 2);
	wait(session, kFirstBreak + 0.1);
	CHECK(session.enemiesLeft() == static_cast<int>(listWave(1, 2, Skill::Normal, "0:" + session.blueprint().seed).size()));
	// La segunda se queda quieta hasta que la tumban. A la primera, mientras, no le hacen nada: vuela por encima de todo.
	double waited = 0;
	while (!session.player(1).isDown && !session.player(0).isDown && waited < 120) {
		wait(session, 0.1);
		waited += 0.1;
	}
	const int fallen = session.player(1).isDown ? 1 : 0;
	const int other = 1 - fallen;
	REQUIRE(session.player(fallen).isDown);
	REQUIRE_FALSE(session.player(other).isDown);
	CHECK(session.player(fallen).downfall.age < 0.2);
	CHECK_FALSE(session.isFinished());
	CHECK(count(session, other, GameEvent::PartnerCaught) == 1);
	// No puede hacer nada, y no le hacen nada.
	session.watch(fallen);
	CHECK(giveOrder(session, {Order::Kind::Weapon, 1}));
	const Vec3 place = session.position();
	session.watch(other);
	session.setCheats(invincible());
	REQUIRE(clearWave(session));
	CHECK(session.player(fallen).position != place);
	CHECK_FALSE(session.player(fallen).isDown);
	CHECK(session.player(fallen).hearts == kArenaHearts);
	CHECK(session.player(fallen).falls == 1);
	CHECK(session.player(other).points >= kWaveBonus);
	CHECK(session.player(fallen).points < session.player(other).points);
	CHECK(stepsFrom(session.maze(), session.player(0).cell)[session.player(1).cell] <= 3);
}

TEST_CASE("Si se va quien quedaba en pie, se acaba") {
	// La primera, que es quien ha creado la partida, no se puede ir: se prueba en las arenas en las que cae antes ella.
	int tried = 0;
	for (const Arena& arena : listArenas()) {
		Session session = createHorde(createArena(arena), 2);
		while (!session.player(0).isDown && !session.player(1).isDown) {
			wait(session, 0.1);
			REQUIRE(session.seconds() < 120);
		}
		CHECK_FALSE(session.isFinished());
		const bool isFirstDown = session.player(0).isDown;
		session.watch(1);
		session.leave();
		session.step({}, kFrame);
		CHECK(session.isFinished() == isFirstDown); // y si sigue en pie, juega sola
		tried += isFirstDown ? 1 : 0;
	}
	CHECK(tried > 0);
}

TEST_CASE("De paseo no vendría nadie: se juega en tranquila") {
	Blueprint plan = ring();
	plan.skill = Skill::Stroll;
	const Session session = createHorde(plan);
	CHECK(session.blueprint().skill == Skill::Calm);
	CHECK_FALSE(session.guards().empty());
}

TEST_CASE("Una partida de oleadas grabada sale igual al repetirla, también desde su fichero") {
	Recording recording;
	recording.title = "Oleadas";
	recording.date = "2026-12-28";
	recording.blueprint = createArena(listArenas()[3]);
	recording.rules = {.mode = PartyMode::Horde, .waves = 3, .round = 77};
	Session session(recording.blueprint, 1, recording.rules);
	const auto give = [&](const Order& order) {
		recording.add(order);
		giveOrder(session, order);
		recording.check(session);
	};
	for (int step = 0; step < 120 * 60 && !session.isFinished(); ++step) {
		bool isSeen = false;
		const Guard* enemy = findEnemy(session, isSeen);
		if (enemy && isSeen && step % 24 == 0) {
			const Vec3 way = enemy->position() - session.position();
			Look turn = {angleOf(way[0], -way[2]) - session.look().yaw, 0};
			give(turnOrder(turn));
		}
		give(stepOrder({.forward = isSeen ? 0.0 : 1.0, .fire = isSeen}));
	}
	recording.seconds = session.seconds();
	CHECK(session.wave() >= 1);
	const std::optional<Recording> loaded = Recording::fromText(recording.toText());
	REQUIRE(loaded);
	CHECK(loaded->rules == recording.rules);
	Session again(loaded->blueprint, 1, loaded->rules);
	Playback playback(*loaded);
	bool isSame = true;
	while (const Order* order = playback.next()) {
		isSame = giveOrder(again, *order) && isSame;
	}
	CHECK(isSame);
	CHECK(again.wave() == session.wave());
	CHECK(again.killCount() == session.killCount());
	CHECK(again.player(0).points == session.player(0).points);
	CHECK(again.position() == session.position());
}
