// La conexión de verdad, entre dos partes de este mismo programa. Todo por 127.0.0.1, que no sale del ordenador.
#include "core/level.h"
#include "net/company.h"

#include <doctest/doctest.h>

#include <chrono>
#include <functional>
#include <string>
#include <thread>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 60;
constexpr Company::Ports kTestPorts = {.game = 0, .search = 0, .isLocal = true}; // los que estén libres: puede haber varias pruebas a la vez

// Las atiende a las dos hasta que pasa eso, o cinco segundos.
bool waitFor(const std::vector<Company*>& everyone, const std::function<bool()>& isDone, double limit = 5) {
	const auto start = std::chrono::steady_clock::now();
	while (std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() < limit) {
		for (Company* company : everyone) {
			company->update(kFrame);
			company->send();
		}
		if (isDone()) {
			return true;
		}
		std::this_thread::yield(); // dormir, en Windows, son quince milésimas
	}
	return false;
}

struct Pair {
	std::unique_ptr<Company> host = Company::host("Ana", kTestPorts);
	std::unique_ptr<Company> guest = Company::join("Leo", "127.0.0.1", host->port());

	bool meet() {
		return waitFor({host.get(), guest.get()}, [&] { return host->state() == Company::State::Together && guest->state() == Company::State::Together; });
	}
};

} // namespace

TEST_CASE("Se encuentran, se dicen cómo se llaman y juegan la misma partida") {
	Pair pair;
	REQUIRE(pair.host->state() == Company::State::Waiting);
	REQUIRE(pair.meet());
	CHECK(pair.host->partner() == "Leo");
	CHECK(pair.guest->partner() == "Ana");
	CHECK(pair.host->me() == 0);
	CHECK(pair.guest->me() == 1);

	for (const int level : {30, 2}) { // y al acabar uno, otro
		const auto here = pair.host->start({level, createBlueprint(campaignLevels()[level])});
		REQUIRE(here);
		std::optional<Company::SharedMaze> there;
		REQUIRE(waitFor({pair.host.get(), pair.guest.get()}, [&] { return (there = pair.guest->takeMaze()).has_value(); }));
		CHECK(there->level == level);
		CHECK(there->blueprint == here->blueprint);
		Session first(here->blueprint, 2);
		Session second(there->blueprint, 2);
		int frames = 0;
		REQUIRE(waitFor({pair.host.get(), pair.guest.get()}, [&] {
			++frames;
			pair.host->game()->advance(first, stepOrder({1, 0, frames % 200 < 50, false}), kFrame);
			pair.guest->game()->advance(second, stepOrder({frames % 300 < 200 ? 1.0 : -1.0, 0, false, false}), kFrame);
			return pair.host->game()->steps() > 240 && pair.guest->game()->steps() > 240;
		}));
		CHECK_FALSE(pair.host->game()->isBroken());
		CHECK_FALSE(pair.guest->game()->isBroken());
	}

	pair.host->stop();
	CHECK(waitFor({pair.host.get(), pair.guest.get()}, [&] { return pair.guest->takeStop(); }));
	CHECK(pair.guest->game() == nullptr);
	CHECK(pair.guest->state() == Company::State::Together);
}

TEST_CASE("Si una se va, la otra se entera; y una tercera no cabe") {
	Pair pair;
	REQUIRE(pair.meet());
	const auto third = Company::join("Eva", "127.0.0.1", pair.host->port());
	REQUIRE(waitFor({pair.host.get(), pair.guest.get(), third.get()}, [&] { return third->state() == Company::State::Over; }));
	CHECK(third->end() == Company::End::Full);
	CHECK(pair.host->state() == Company::State::Together);

	pair.guest.reset();
	REQUIRE(waitFor({pair.host.get()}, [&] { return pair.host->state() == Company::State::Over; }));
	CHECK(pair.host->end() == Company::End::Left);
}

TEST_CASE("Si las dos partidas dejan de ser la misma, se para y se dice") {
	Pair pair;
	REQUIRE(pair.meet());
	const auto here = pair.host->start({0, createBlueprint(campaignLevels()[0])});
	REQUIRE(here);
	REQUIRE(waitFor({pair.host.get(), pair.guest.get()}, [&] { return pair.guest->takeMaze().has_value(); }));
	Session first(here->blueprint, 2);
	Session second(here->blueprint, 2);
	second.turn(0.1, 0); // algo que solo ha pasado en uno de los dos ordenadores
	const auto isOver = [](const std::unique_ptr<Company>& company) { return company->state() == Company::State::Over; };
	CHECK(waitFor({pair.host.get(), pair.guest.get()}, [&] {
		for (const auto& [company, session] : {std::pair(pair.host.get(), &first), std::pair(pair.guest.get(), &second)}) {
			if (Lockstep* game = company->game()) {
				game->advance(*session, stepOrder({1, 0, false, false}), kFrame);
			}
		}
		return isOver(pair.host) && isOver(pair.guest);
	}));
	CHECK(pair.host->end() == Company::End::OutOfSync);
	CHECK(pair.guest->end() == Company::End::OutOfSync);
}

TEST_CASE("Quien no habla el mismo idioma no entra, y la partida sigue esperando a otra") {
	const auto host = Company::host("Ana", kTestPorts);
	const auto stranger = Connection::join("127.0.0.1", host->port());
	REQUIRE(stranger);
	std::optional<Farewell> farewell;
	REQUIRE(waitFor({host.get()}, [&] {
		for (const Connection::Event& event : stranger->poll()) {
			if (event.kind == Connection::Event::Kind::Joined) {
				stranger->send({1, 7, 0}, Connection::Channel::Sure); // un saludo de otra versión
			} else if (event.kind == Connection::Event::Kind::Left) {
				farewell = event.farewell;
			}
		}
		return farewell.has_value();
	}));
	CHECK(*farewell == Farewell::OtherVersion);
	CHECK(host->state() == Company::State::Waiting);
	const auto guest = Company::join("Leo", "127.0.0.1", host->port());
	CHECK(waitFor({host.get(), guest.get()}, [&] { return host->state() == Company::State::Together; }));
}

TEST_CASE("Una dirección donde no hay nadie, o que no lo es") {
	int port = 0;
	{
		const auto gone = Company::host("Ana", kTestPorts);
		port = gone->port();
	}
	const auto lonely = Company::join("Leo", "127.0.0.1", port);
	double seconds = 0;
	while (lonely->state() == Company::State::Joining && seconds < 20) { // el tiempo lo lleva quien llama: no hay que esperar de verdad
		lonely->update(0.5);
		seconds += 0.5;
	}
	CHECK(lonely->end() == Company::End::NobodyThere);
	CHECK(seconds < 10);
	CHECK(Company::join("Leo", "", port)->end() == Company::End::BadAddress);
}

TEST_CASE("Quien busca encuentra las partidas que esperan, y deja de verlas cuando ya no") {
	auto host = Company::host("Ana", kTestPorts);
	Finder finder(host->searchPort(), true);
	const auto look = [&](std::size_t count) { return waitFor({host.get()}, [&] {
		finder.update(0.05);
		return finder.games().size() == count;
	}); };
	REQUIRE(look(1));
	CHECK(finder.games()[0].name == "Ana");
	CHECK(finder.games()[0].address == "127.0.0.1");
	CHECK(finder.games()[0].port == host->port());

	const auto guest = Company::join("Leo", finder.games()[0].address, finder.games()[0].port);
	REQUIRE(waitFor({host.get(), guest.get()}, [&] { return host->state() == Company::State::Together; }));
	CHECK(look(0)); // ya son dos
}
