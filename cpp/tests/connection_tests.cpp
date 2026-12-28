// La conexión de verdad, entre varias partes de este mismo programa. Todo por 127.0.0.1, que no sale del ordenador.
#include "core/arena.h"
#include "core/blueprint_text.h"
#include "core/level.h"
#include "core/level_code.h"
#include "net/company.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <chrono>
#include <functional>
#include <string>
#include <thread>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 60;
constexpr Company::Ports kTestPorts = {.game = 0, .search = 0, .isLocal = true}; // los que estén libres: puede haber varias pruebas a la vez

// Las atiende a todas hasta que pasa eso, o cinco segundos.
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

// Una que crea la partida y otras que se unen, por este orden.
struct Group {
	std::vector<std::unique_ptr<Company>> members;
	std::vector<Session> sessions;

	explicit Group(const std::vector<std::string>& names) {
		members.push_back(Company::host(names[0], kTestPorts));
		for (std::size_t i = 1; i < names.size(); ++i) {
			REQUIRE(join(names[i]));
		}
	}
	std::vector<Company*> all() const {
		std::vector<Company*> everyone;
		for (const auto& member : members) {
			everyone.push_back(member.get());
		}
		return everyone;
	}
	// Devuelve si entra, y lo saben todas.
	bool join(const std::string& name) {
		members.push_back(Company::join(name, "127.0.0.1", members[0]->port()));
		return waitFor(all(), [&] { return std::all_of(members.begin(), members.end(), [&](const auto& member) { return member->people().size() == members.size(); }); });
	}
	// Empieza un laberinto, y espera a que le llegue a cada una.
	bool start(int level) {
		const auto maze = members[0]->start({level, createBlueprint(campaignLevels()[level])});
		std::size_t ready = 1;
		const bool isReady = maze && waitFor(all(), [&] {
			for (std::size_t i = 1; i < members.size(); ++i) {
				ready += members[i]->takeMaze().has_value();
			}
			return ready == members.size();
		});
		sessions.assign(members.size(), Session(createBlueprint(campaignLevels()[level]), static_cast<int>(members.size())));
		for (std::size_t i = 0; i < members.size() && isReady; ++i) {
			sessions[i].watch(members[i]->game()->me());
		}
		return isReady;
	}
	// Juegan todas las que están en él ese número de pasos más.
	bool play(int steps) {
		std::vector<int> goals;
		for (const auto& member : members) {
			goals.push_back(member->game() ? member->game()->steps() + steps : 0);
		}
		return waitFor(all(), [&] {
			bool isDone = true;
			for (std::size_t i = 0; i < members.size(); ++i) {
				if (Lockstep* game = members[i]->game()) {
					game->advance(sessions[i], stepOrder({game->steps() % 300 < 200 ? 1.0 : -1.0, 0, false, false}), kFrame);
					isDone = isDone && game->steps() >= goals[i];
				}
			}
			return isDone;
		});
	}
};

using Names = std::vector<std::string>;

} // namespace

TEST_CASE("Se encuentran, se dicen cómo se llaman y juegan la misma partida") {
	Pair pair;
	REQUIRE(pair.host->state() == Company::State::Waiting);
	REQUIRE(pair.meet());
	CHECK(pair.host->people() == Names{"Ana", "Leo"});
	CHECK(pair.guest->people() == Names{"Ana", "Leo"});
	CHECK(pair.host->place() == 0);
	CHECK(pair.guest->place() == 1);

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
		CHECK(pair.host->nameInGame(1) == "Leo");
		CHECK_FALSE(pair.host->game()->isBroken(1));
		CHECK_FALSE(pair.guest->game()->isBroken(0));
	}

	pair.host->stop();
	CHECK(waitFor({pair.host.get(), pair.guest.get()}, [&] { return pair.guest->takeStop(); }));
	CHECK(pair.guest->game() == nullptr);
	CHECK(pair.guest->state() == Company::State::Together);
}

TEST_CASE("Con el laberinto va cómo se juega, y repetirlo es otra ronda") {
	Pair pair;
	REQUIRE(pair.meet());
	const Blueprint arena = createArena(listArenas()[0]);
	int lastRound = 0;
	for (const PartyRules& rules : {PartyRules{.mode = PartyMode::Versus, .goal = 5, .minutes = 0}, PartyRules{.mode = PartyMode::Versus, .goal = 30, .minutes = 20}, PartyRules{.hasFriendlyFire = false}, PartyRules{.mode = PartyMode::Horde, .waves = 0}}) {
		const auto here = pair.host->start({-1, arena, rules, rules.hasFriendlyFire});
		REQUIRE(here);
		std::optional<Company::SharedMaze> there;
		REQUIRE(waitFor({pair.host.get(), pair.guest.get()}, [&] { return (there = pair.guest->takeMaze()).has_value(); }));
		CHECK(there->rules == here->rules);
		CHECK(there->isRandom == rules.hasFriendlyFire);
		CHECK(there->blueprint == here->blueprint);
		CHECK(there->rules.mode == rules.mode);
		CHECK(there->rules.hasFriendlyFire == rules.hasFriendlyFire);
		CHECK(there->rules.goal == rules.goal);
		CHECK(there->rules.minutes == rules.minutes);
		CHECK(there->rules.waves == rules.waves);
		CHECK(there->rules.round > lastRound);
		lastRound = there->rules.round;
	}
}

TEST_CASE("Caben cuatro, y una quinta no") {
	Group group({"Ana", "Leo", "Eva", "Ivo"});
	for (std::size_t i = 0; i < 4; ++i) {
		CHECK(group.members[i]->people() == Names{"Ana", "Leo", "Eva", "Ivo"});
		CHECK(group.members[i]->place() == static_cast<int>(i));
	}
	const auto fifth = Company::join("Mar", "127.0.0.1", group.members[0]->port());
	std::vector<Company*> everyone = group.all();
	everyone.push_back(fifth.get());
	REQUIRE(waitFor(everyone, [&] { return fifth->state() == Company::State::Over; }));
	CHECK(fifth->end() == Company::End::Full);
	CHECK(group.members[0]->people().size() == 4);

	REQUIRE(group.start(12));
	REQUIRE(group.play(240));
	for (std::size_t i = 0; i < 4; ++i) {
		CHECK(group.members[i]->game()->me() == static_cast<int>(i));
		CHECK(group.members[i]->game()->players() == 4);
		CHECK_FALSE(group.members[i]->game()->isBroken(i == 0 ? 3 : 0));
	}
}

TEST_CASE("Quien se une a medias espera al siguiente laberinto; si alguien se va, las demás siguen") {
	Group group({"Ana", "Leo", "Eva"});
	REQUIRE(group.start(3));
	REQUIRE(group.play(60));
	REQUIRE(group.join("Ivo"));
	CHECK(group.members[3]->game() == nullptr);
	CHECK(group.members[3]->isPlaying());
	REQUIRE(group.play(60)); // y a las que juegan no les afecta

	group.members[1].reset(); // Leo se va
	group.members.erase(group.members.begin() + 1);
	group.sessions.erase(group.sessions.begin() + 1);
	REQUIRE(group.play(240));
	for (const int who : {0, 1}) {
		CHECK(group.sessions[who].player(1).isGone);
		CHECK_FALSE(group.sessions[who].player(2).isGone);
		CHECK(group.members[who]->nameInGame(2) == "Eva"); // cada una sigue siendo la que era
	}
	CHECK(group.members[2]->people() == Names{"Ana", "Eva", "Ivo"});

	REQUIRE(group.start(4)); // y en el siguiente entra Ivo
	CHECK(group.members[1]->game()->me() == 1);
	CHECK(group.members[2]->game()->me() == 2);
	REQUIRE(group.play(120));
}

TEST_CASE("Si se van todas, quien ha creado la partida puede acabar el laberinto, y luego vuelve a esperar") {
	Group group({"Ana", "Leo"});
	REQUIRE(group.start(3));
	REQUIRE(group.play(60));
	group.members.pop_back();
	REQUIRE(group.play(240));
	CHECK(group.sessions[0].player(1).isGone);
	Company& host = *group.members[0];
	CHECK(host.state() == Company::State::Together);
	host.stop();
	CHECK(host.state() == Company::State::Waiting);
	REQUIRE(group.join("Eva"));
	REQUIRE(group.start(5));
	CHECK(group.play(60));
}

TEST_CASE("Si se va quien ha creado la partida, se acaba para todas") {
	Group group({"Ana", "Leo", "Eva"});
	REQUIRE(group.start(3));
	REQUIRE(group.play(30));
	group.members.erase(group.members.begin());
	REQUIRE(waitFor(group.all(), [&] { return std::all_of(group.members.begin(), group.members.end(), [](const auto& member) { return member->state() == Company::State::Over; }); }));
	CHECK(group.members[0]->end() == Company::End::Left);
	CHECK(group.members[1]->end() == Company::End::Left);
}

TEST_CASE("Si la partida de alguien deja de ser la misma, deja de jugar, y se le dice") {
	Group group({"Ana", "Leo", "Eva"});
	REQUIRE(group.start(0));
	group.sessions[1].turn(0.1, 0); // algo que solo ha pasado en su ordenador
	REQUIRE(group.play(240));
	const auto isOver = [&] { return group.members[1]->state() == Company::State::Over; };
	CHECK(waitFor(group.all(), isOver));
	CHECK(group.members[1]->end() == Company::End::OutOfSync);
	REQUIRE(group.play(240));
	CHECK(group.sessions[0].player(1).isGone);
	CHECK(group.members[2]->state() == Company::State::Together);
}

TEST_CASE("Quien no habla el mismo idioma no entra, y la partida sigue esperando a otra") {
	const auto host = Company::host("Ana", kTestPorts);
	const auto stranger = Connection::join("127.0.0.1", host->port());
	REQUIRE(stranger);
	std::optional<Farewell> farewell;
	REQUIRE(waitFor({host.get()}, [&] {
		for (const Connection::Event& event : stranger->poll()) {
			if (event.kind == Connection::Event::Kind::Joined) {
				stranger->send(0, {1, 7, 0}, Connection::Channel::Sure); // un saludo de otra versión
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

TEST_CASE("Cada persona ofrece niveles, y las demás los tienen aunque entren después") {
	Group group({"Ana", "Leo", "Eva"});
	Company& ana = *group.members[0];
	Company& leo = *group.members[1];
	Company& eva = *group.members[2];
	const auto wait = [&](const std::function<bool()>& isDone) { return waitFor(group.all(), isDone); };
	CHECK(ana.offers().empty());

	Blueprint level = createBlueprint(campaignLevels()[3]);
	level.author = "Leo";
	leo.offer({{"Uno", "Leo", writeLevelCode(level)}, {"Dos", "", "cualquier cosa"}});
	REQUIRE(wait([&] { return ana.offers().size() == 1 && eva.offers().size() == 1; }));
	CHECK(leo.offers().empty()); // las suyas no
	CHECK(ana.takeOfferNews());
	CHECK_FALSE(ana.takeOfferNews());
	for (const Company* company : {&ana, &eva}) {
		const Company::Offer& offer = company->offers()[0];
		CHECK(offer.person == "Leo");
		REQUIRE(offer.levels.size() == 2);
		CHECK(offer.levels[0].name == "Uno");
		std::string error;
		const auto read = readLevelCode(offer.levels[0].code, error);
		REQUIRE(read);
		CHECK(read->author == "Leo");
		CHECK(levelIdOf(*read) == levelIdOf(level));
		CHECK_FALSE(readLevelCode(offer.levels[1].code, error)); // se comprueba al abrirlo
	}

	ana.offer({{"Tres", "Ana", "x"}});
	REQUIRE(wait([&] { return leo.offers().size() == 1 && eva.offers().size() == 2; }));
	CHECK(leo.offers()[0].from == 0);

	// Quien entra después ve lo que ya había.
	REQUIRE(group.join("Ivo"));
	Company& ivo = *group.members[3];
	REQUIRE(wait([&] { return ivo.offers().size() == 2; }));

	// Siguen mientras se juega. Si alguien cambia los suyos, sustituyen a los de antes; y si se va, se van con él.
	REQUIRE(group.start(0));
	leo.offer({{"Cuatro", "Leo", "x"}});
	REQUIRE(wait([&] { return eva.offers().size() == 2 && eva.offers()[1].levels.size() == 1; }));
	CHECK(eva.offers()[1].levels[0].name == "Cuatro");
	group.members.erase(group.members.begin() + 1);
	REQUIRE(wait([&] { return ana.offers().empty() && eva.offers().size() == 1 && ivo.offers().size() == 1; }));
	CHECK(eva.offers()[0].person == "Ana");
	CHECK(ana.state() == Company::State::Together);
}

TEST_CASE("Los niveles que se ofrecen tienen un límite") {
	Pair pair;
	REQUIRE(pair.meet());
	std::vector<Company::OfferedLevel> many(30, {"Nivel", "Leo", std::string(90'000, 'x')});
	many[0].code += "x"; // este no cabe
	pair.guest->offer(many);
	REQUIRE(waitFor({pair.host.get(), pair.guest.get()}, [&] { return pair.host->offers().size() == 1; }));
	CHECK(pair.host->offers()[0].levels.size() == Company::kMostOffered);
	CHECK(pair.guest->state() == Company::State::Together);
	pair.guest->offer({});
	REQUIRE(waitFor({pair.host.get(), pair.guest.get()}, [&] { return pair.host->offers().empty(); }));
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

	CHECK(finder.games()[0].people == 1);

	std::vector<std::unique_ptr<Company>> guests;
	std::vector<Company*> everyone = {host.get()};
	for (const std::string name : {"Leo", "Eva", "Ivo"}) {
		guests.push_back(Company::join(name, finder.games()[0].address, finder.games()[0].port));
		everyone.push_back(guests.back().get());
		REQUIRE(waitFor(everyone, [&] { return host->people().size() == everyone.size(); }));
	}
	CHECK(look(0)); // ya son cuatro
	guests.pop_back();
	CHECK(look(1)); // y vuelve a caber alguien
	CHECK(finder.games()[0].people == 3);
}
