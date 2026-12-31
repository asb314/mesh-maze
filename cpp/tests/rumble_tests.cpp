#include "core/rumble.h"

#include <doctest/doctest.h>

using namespace meshmaze;

TEST_CASE("El mando vibra más con lo que más pega, y con lo demás no") {
	CHECK(rumbleOf({}).strength() == 0);
	CHECK(rumbleOf({GameEvent::Step, GameEvent::CrystalTaken, GameEvent::EnemyKilled}).strength() == 0);
	const double pistol = rumbleOf({GameEvent::PistolFired}).strength();
	const double shotgun = rumbleOf({GameEvent::ShotgunFired}).strength();
	const double caught = rumbleOf({GameEvent::Caught}).strength();
	CHECK(pistol > 0);
	CHECK(shotgun > pistol);
	CHECK(caught > shotgun);
	// A la vez, solo la más fuerte.
	CHECK(rumbleOf({GameEvent::Caught, GameEvent::PistolFired}).strength() == caught);
	CHECK(rumbleOf({GameEvent::PistolFired, GameEvent::Caught}).strength() == caught);
}

TEST_CASE("Una explosión se nota más cuanto más cerca") {
	CHECK(rumbleOfBlast(0).strength() == 0);
	CHECK(rumbleOfBlast(0.2).strength() < rumbleOfBlast(0.8).strength());
	CHECK(rumbleOfBlast(1.4).heavy == 1); // de los dos oídos juntos puede salir más de uno
}

TEST_CASE("Una herida y una caída no son lo mismo") {
	CHECK(isWound(GameEvent::Bitten));
	CHECK_FALSE(isWound(GameEvent::Caught));
	CHECK(isDowning(GameEvent::Caught));
	CHECK_FALSE(isDowning(GameEvent::Bitten));
	CHECK_FALSE(isDowning(GameEvent::TimeOut));
}
