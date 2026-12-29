#include "bot.h"
#include "core/blueprint.h"
#include "core/character.h"
#include "core/guard.h"
#include "core/lock.h"
#include "core/session.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr CharacterKind kKinds[] = {CharacterKind::Explorer, CharacterKind::Robot, CharacterKind::Critter};

// Un pasillo recto de siete celdas, con el inicio en una punta y la salida en la otra, y un personaje en medio.
Blueprint createCorridor(CharacterKind kind, bool gravity) {
	Blueprint plan = createEmptyBlueprint({7, 1, 2});
	for (int x = 0; x + 1 < 7; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.start = 0;
	plan.layout.exit = 6;
	plan.gravity = gravity;
	plan.props = std::vector<Prop>{};
	plan.characters = {{kind, 3}};
	return plan;
}

void wait(Session& session, double seconds) {
	for (double left = seconds; left > 0; left -= kFrame) {
		session.step({}, kFrame);
	}
}

// Anda hacia el este hasta esa x.
void walkTo(Session& session, double x) {
	for (int i = 0; i < 2000 && session.position()[0] < x; ++i) {
		session.step({1, 0, false, false}, kFrame);
	}
}

} // namespace

TEST_CASE("Los personajes se reparten solos, siempre igual y donde caben") {
	std::set<CharacterKind> kinds;
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.id);
		const Blueprint plan = createBlueprint(level);
		const std::vector<CharacterPlan> characters = charactersOf(plan);
		CHECK(charactersOf(plan) == characters);
		CHECK(!characters.empty());
		CHECK(static_cast<int>(characters.size()) <= kMaxCharacters);
		std::set<int> cells;
		for (const CharacterPlan& character : characters) {
			kinds.insert(character.kind);
			CHECK(cells.insert(character.cell).second);
			CHECK(fitsCharacter(plan, character.cell));
			CHECK(stepsFrom(plan.layout, plan.layout.start)[character.cell] >= 2);
		}
	}
	CHECK(static_cast<int>(kinds.size()) == kCharacterKindCount);
	CHECK(charactersOf(createEmptyBlueprint({4, 2, 4})).empty()); // sin pasillos no hay por dónde andar
}

TEST_CASE("Pasean por los pasos, sin cruzar puertas ni cosas y, si pesan, sin cambiar de planta") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.id);
		Session session(level);
		const Blueprint& plan = session.blueprint();
		const Maze& maze = session.maze();
		std::vector<std::set<int>> visited(session.characters().size());
		std::vector<int> cells;
		for (const Character& character : session.characters()) {
			cells.push_back(character.cell());
		}
		bool isRight = true;
		for (int i = 0; i < 60 * 120; ++i) {
			session.step({}, kFrame);
			for (std::size_t j = 0; j < cells.size(); ++j) {
				const Character& character = session.characters()[j];
				const int cell = character.cell();
				if (cell != cells[j]) {
					bool isLinked = false;
					for (int direction = 0; direction < kDirectionCount; ++direction) {
						isLinked = isLinked || (maze.neighborOf(cells[j], direction) == cell && maze.hasLink(cells[j], direction));
					}
					isRight = isRight && isLinked && fitsCharacter(plan, cell);
					cells[j] = cell;
				}
				visited[j].insert(cell);
				isRight = isRight && (!plan.gravity || std::abs(character.position()[1] - maze.cellOf(cell)[1] - 0.5 - maze.raiseUnder(character.position())) < 1e-9);
			}
		}
		CHECK(isRight);
		for (const std::set<int>& places : visited) {
			CHECK(places.size() > 1); // ninguno se queda en su sitio
		}
	}
}

TEST_CASE("Se apartan para dejar pasar, y luego siguen con lo suyo") {
	for (const CharacterKind kind : kKinds) {
		for (const bool gravity : {true, false}) {
			CAPTURE(static_cast<int>(kind));
			CAPTURE(gravity);
			Session session(createCorridor(kind, gravity));
			const Character& character = session.characters()[0];
			bool hasMet = false;
			double nearest = 9;
			while (!session.isFinished() && session.seconds() < 20) {
				session.step({1, 0, false, false}, kFrame);
				hasMet = hasMet || character.isMeeting();
				const Vec3 way = character.position() - session.position();
				nearest = std::min(nearest, std::hypot(way[0], way[2]));
			}
			CHECK(session.isFinished()); // no lo ha frenado
			CHECK(session.seconds() < 5);
			CHECK(hasMet);
			CHECK(nearest > 0.28); // ni lo ha tocado
		}
	}
}

TEST_CASE("Un personaje no se queda donde ya hay un objeto, y se cambia si se meten en su sitio") {
	const Maze ground = groundOf(createCorridor(CharacterKind::Robot, true), {CharacterKind::Robot, 3});
	CornerList corners(ground.links.size(), 0);
	corners[3] = static_cast<std::uint8_t>(cornerBit(true, true) | cornerBit(true, false) | cornerBit(false, true));
	Character character({CharacterKind::Robot, 3}, ground, corners, true, "rincón");
	Vec3 player = centerOf(ground.cellOf(3)) + Vec3{0.9, 0, 0.1};
	for (int i = 0; i < 120; ++i) {
		character.step(ground, player, kFrame);
		CHECK(character.isMeeting());
	}
	// La única libre es la del noroeste.
	CHECK(character.position()[0] < 3.2);
	CHECK(character.position()[2] < 0.2);
	player = character.position() + Vec3{0.05, 0, 0.1};
	for (int i = 0; i < 120; ++i) {
		character.step(ground, player, kFrame);
	}
	CHECK(length(character.position() - player) > 0.5);
}

TEST_CASE("El explorador señala lo próximo que hace falta") {
	Session session(createCorridor(CharacterKind::Explorer, true));
	const Character& explorer = session.characters()[0];
	CHECK_FALSE(session.isGuided());
	for (int i = 0; i < 3000 && !explorer.isMeeting(); ++i) {
		session.step({1, 0, false, false}, kFrame);
	}
	REQUIRE(session.isGuided());
	CHECK(*explorer.pointing() == Vec3{1, 0, 0}); // hacia la salida
	wait(session, 1);
	CHECK(session.isGuided()); // mientras siga delante
	for (int i = 0; i < 240; ++i) {
		session.step({-1, 0, false, false}, kFrame);
	}
	CHECK_FALSE(session.isGuided());

	// Con una puerta en medio, hacia su llave.
	Blueprint plan = createCorridor(CharacterKind::Explorer, true);
	plan.layout.start = 2;
	plan.layout.links[0] = 0;
	plan.layout.links[1] = 0;
	setLink(plan.layout, 0, East, true);
	setLink(plan.layout, 1, East, true);
	plan.characters = {{CharacterKind::Explorer, 3}};
	plan.locks[0] = {5, East, 0};
	Session locked(plan);
	locked.step({}, kFrame);
	REQUIRE(locked.isGuided());
	CHECK(*locked.characters()[0].pointing() == Vec3{-1, 0, 0});

	// Si la llave está a su lado, en cuanto se coge señala la puerta.
	plan.layout.start = 4;
	plan.locks[0].keyCell = 2;
	Session close(plan);
	const std::optional<Vec3>& pointing = close.characters()[0].pointing();
	close.step({}, kFrame);
	REQUIRE(pointing);
	CHECK(*pointing == Vec3{-1, 0, 0});
	for (int i = 0; i < 240 && !close.locks()[0].hasKey; ++i) {
		close.step({-1, 0, false, false}, kFrame);
	}
	REQUIRE(close.locks()[0].hasKey);
	wait(close, 0.3); // vuelve a mirar el camino cada poco
	REQUIRE(pointing); // sigue a su lado
	CHECK(*pointing == Vec3{1, 0, 0});
}

TEST_CASE("El bicho huye de quien se acerca, y más deprisa") {
	Session session(createCorridor(CharacterKind::Critter, true));
	const Character& critter = session.characters()[0];
	const double before = critter.position()[0];
	walkTo(session, 2.4);
	REQUIRE(critter.isMeeting());
	wait(session, 0.5);
	CHECK(critter.position()[0] > before + 0.7);
	// Contra la pared no puede huir: se aparta, como los demás.
	walkTo(session, 5.2);
	wait(session, 1);
	CHECK(critter.cell() == 5);
	CHECK(std::abs(critter.position()[2] - 0.5) > 0.3);
}

TEST_CASE("Los personajes no cambian la partida: mismos pasos, mismo tiempo") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.id);
		Blueprint plan = createBlueprint(level);
		Session with(plan);
		plan.characters = std::vector<CharacterPlan>{};
		Session without(plan);
		for (int i = 0; i < 20 * 120; ++i) {
			const PlayerInput input = {i % 500 < 300 ? 1.0 : 0.0, 0, i % 900 > 700, false};
			with.step(input, kFrame);
			without.step(input, kFrame);
			with.turn(0.01, 0);
			without.turn(0.01, 0);
		}
		CHECK(with.position() == without.position());
		CHECK(with.seconds() == without.seconds());
		for (std::size_t i = 0; i < with.guards().size(); ++i) {
			CHECK(with.guards()[i].position() == without.guards()[i].position());
		}
	}
}
