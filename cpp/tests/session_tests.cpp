#include "bot.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <set>
#include <sstream>
#include <string>

using namespace meshmaze;

namespace {

int findItem(const Session& session, ItemKind kind) {
	const auto isIt = [&](const Item& item) { return item.kind == kind && !session.hasTaken(item); };
	return std::find_if(session.items().begin(), session.items().end(), isIt)->cell;
}

// Una botella por la ventana, y el primer vigilante deja libre el paso. Otra al fondo del pasillo a oscuras, y el segundo pasa de
// largo por delante del rincón del cristal.
constexpr const char* kCellarPlan = "2,0,0 0,0,0 3,0,0 throw 3,0,4 5,0,0 wait wait wait 6,0,2 8,0,2 8,0,3 8,0,0 8,1,0 8,1,4 6,1,4 throw 8,1,4 "
									"6,1,2 wait wait wait wait wait wait wait wait wait wait wait wait wait wait 1,1,4";

// En algunos niveles el camino de siempre no vale: aquí hay uno que sí (ver Bot::play). En las otras dos dificultades, porque los
// vigilantes están en otro sitio a cada momento. Los de Normal acaban en la celda de antes de la salida, y los demás, en ella.
struct Walkthrough {
	std::string level;
	Skill skill;
	std::string steps;
};
const Walkthrough* findWalkthrough(const Level& level, Skill skill);

// Lo mismo, cuando basta con abrir las puertas e ir hacia allí.
bool walkToDoorstep(Session& session) {
	Bot bot(session);
	if (!bot.openDoors()) {
		return false;
	}
	const int from = findPath(session.maze(), session.maze().start, session.maze().exit).empty() ? session.currentCell() : session.maze().start; // en la fortaleza, la puerta ha caído detrás
	const std::vector<int> path = findPath(session.maze(), from, session.maze().exit);
	do { // si lo atrapan con el ídolo, vuelve a por él; y si se asusta alguien, a por esa persona
		while (session.needsRescue() || session.needsIdol()) {
			if (!bot.sneakTo(session.goal())) {
				return false;
			}
		}
		if (!bot.sneakTo(path[path.size() - 2])) {
			return false;
		}
	} while (session.needsRescue() || session.needsIdol());
	return true;
}

// Juega hasta la celda de antes de la salida.
bool reachDoorstep(Session& session, const Level& level) {
	Bot bot(session);
	if (const Walkthrough* plan = findWalkthrough(level, Skill::Normal); plan && session.blueprint().skill == Skill::Normal) {
		return bot.play(plan->steps);
	}
	if (level.id == "h05") {
		return bot.follow(kSentriesPlan) && bot.openDoors();
	}
	if (level.id == "h26" || level.id == "h27") {
		return bot.follow(level.id == "h26" ? kAlarmPlan : kCompanyPlan);
	}
	if (level.id == "h37") {
		return bot.play(kCellarPlan);
	}
	if (level.id == "h28") {
		return bot.goTo(findItem(session, ItemKind::Suit)) && bot.follow({{8, 0, 1}});
	}
	if (level.id == "h29") {
		return bot.openSecrets() && bot.follow({{9, 0, 3}}); // sin disparar, por la puerta secreta
	}
	if (level.id == "h30" && !bot.follow(kGalleryPlan)) {
		return false;
	}
	if (level.id == "h31") {
		return bot.provoke(kNeighborsPlace, kNeighborsCover) && bot.follow({{8, 0, 1}});
	}
	if (level.id == "h33") {
		return bot.chop(kWoodcutterPlan) && bot.follow({{8, 0, 5}});
	}
	if (level.id == "h34") {
		return bot.follow(kDemolitionPlan) && bot.follow({{10, 0, 2}});
	}
	if (level.id == "h54") {
		return bot.joust() && bot.openDoors() && bot.goTo(session.maze().neighborOf(session.maze().exit, West));
	}
	if (level.id == "h68") {
		bot.hunt(); // a quien pueda de los de arriba; el coloso, abajo, detrás de la puerta
		bot.settle();
		return bot.openDoors() && bot.hunt() && (bot.settle(), bot.sneakTo(session.maze().neighborOf(session.maze().exit, North)));
	}
	if (level.id == "h32") {
		return bot.hunt() && bot.goTo(session.maze().neighborOf(session.maze().exit, South));
	}
	if (level.id == "h21" && !bot.goTo(findItem(session, ItemKind::Invisibility))) {
		return false; // sin ella no se pasa por delante de los centinelas
	}
	return walkToDoorstep(session);
}

// Y sale. Desde al lado, sin mirar a quién lleva detrás.
bool leave(Session& session) {
	const int exit = session.maze().exit;
	const bool isBeside = findPath(session.maze(), session.currentCell(), exit).size() == 2;
	return isBeside ? Bot(session).goTo(exit) : Bot(session).sneakTo(exit);
}

// En el museo, los cuatro cristales antes del ídolo: con la cuenta atrás no hay tiempo de volver a por ellos.
const std::string kMuseumPlan = "6,1,10 7,2,8 9,2,7 11,2,9 8,2,8 wait 6,1,5 8,1,1 11,1,2 10,0,2 4,0,2 2,0,6 4,1,9 9,1,8 8,1,8 9,1,8 6,2,6 9,2,3 11,2,1 9,3,4 5,3,6 5,3,2 5,3,1 5,3,2 6,3,1 4,3,1 3,3,1 5,3,1 wait 4,3,1 7,3,1 7,3,2 4,3,5 11,3,6 11,3,4 9,3,2 9,2,2 8,2,6 wait 4,2,3 11,2,2 9,3,5 9,2,3 6,2,6 wait 4,2,4 11,2,2 8,3,6 7,3,6 5,3,9 6,2,6 12,1,9 13,1,4 13,1,9 13,1,8 7,1,7 wait 7,1,8 6,1,8 4,1,7 wait wait 2,1,7 wait wait wait 3,1,9 wait wait 4,1,9 3,1,7 wait 2,1,6 4,1,5 6,1,8 7,1,8 wait 5,1,8 6,1,8 7,1,8 wait 6,1,9 6,1,11 7,1,11 wait 7,1,12 6,1,12 8,1,12 7,1,11 6,1,11 7,1,11 wait 7,1,12 6,1,11 wait 6,1,9 6,1,8 4,1,9 3,1,9 2,1,7 2,1,6 4,1,5 4,2,4 open 7,2,4 8,2,3 8,3,6 4,3,5 2,2,1 5,1,1 pull 6,1,12 5,1,12";

const Walkthrough kWalkthroughs[] = {
	{"h05", Skill::Calm, "2,0,1 4,0,0 7,0,0 4,0,0 2,0,1 2,0,4 5,0,4 7,0,3 9,0,2 7,1,2 6,1,4 3,1,4 2,1,3 4,1,4 7,1,4 7,1,1 5,1,0 2,1,0 2,1,3 4,1,4 open 4,1,6"},
	{"h05", Skill::Nightmare, "2,0,3 4,0,4 7,0,4 4,0,4 2,0,3 2,0,0 5,0,0 7,0,1 9,0,2 7,1,2 wait wait wait wait 5,1,0 2,1,3 4,1,4 open 4,1,6"},
	{"h13", Skill::Nightmare, "2,0,2 5,0,2 8,0,2 8,0,5 8,1,5 8,1,2 5,1,2 2,1,2 0,1,3 0,1,5"},
	{"h16", Skill::Nightmare, "0,0,2 1,0,3 wait wait wait wait 0,0,1 wait wait wait wait 2,0,0 5,0,0 7,0,1 9,0,2 7,0,3"},
	{"h20", Skill::Calm, "3,1,2 4,1,0 7,1,0 8,0,1 6,0,0 3,0,0 wait 2,0,2 0,0,2 3,0,2 6,0,2 8,0,1 7,1,0 4,1,0 3,1,2 1,1,3 0,1,3"},
	{"h20", Skill::Nightmare, "3,1,2 4,1,0 7,1,0 8,0,1 7,0,1 8,1,1 6,0,1 4,0,2 1,0,2 0,0,2 3,0,2 3,0,4 6,0,1 6,1,0 2,1,2 0,1,2 wait wait wait wait 0,1,3"},
	{"h23", Skill::Nightmare, "3,0,2 6,0,2 5,0,0 0,0,0"},
	{"h24", Skill::Calm, "0,0,0 0,0,3 wait 2,0,4 5,0,4 8,0,4 8,0,1 6,0,0 3,0,0 2,0,0 open 1,0,1"},
	{"h24", Skill::Nightmare, "0,0,0 0,0,3 2,0,4 5,0,4 8,0,4 7,0,2 4,0,2 3,0,0 2,0,0 open 1,0,1"},
	{"h26", Skill::Nightmare, "0,0,1 wait wait wait wait 1,0,0 3,0,1 wait wait wait wait 8,0,0 9,0,3 6,0,3"},
	{"h27", Skill::Calm, "2,0,1 4,0,0 7,0,0 10,0,0 9,0,2 6,0,2 3,0,2 0,0,2 1,0,4 4,0,4 7,0,4 10,0,4 10,0,6 wait 10,0,4 9,0,5 wait wait wait wait 9,0,6 6,0,6 3,0,6 0,0,6"},
	{"h27", Skill::Nightmare, "2,0,1 4,0,0 7,0,0 10,0,0 9,0,2 6,0,2 3,0,2 0,0,2 wait wait wait wait 1,0,4 wait wait 4,0,4 wait wait wait 10,0,4 9,0,6 wait 3,0,6 0,0,6"},
	{"h31", Skill::Calm, "2,0,2 3,0,1 1,0,2 2,0,0 wait wait wait wait 4,0,1 7,0,1 8,0,2"},
	{"h35", Skill::Nightmare, "2,0,4 4,0,5 6,0,6 3,0,6 0,0,6 0,0,4"},
	{"h36", Skill::Nightmare, "3,2,0 0,2,0 3,2,0 2,1,1 0,1,2 1,0,3 2,1,2 4,2,2 4,1,2 wait wait wait wait 5,1,1 wait 3,1,2 2,1,3 6,2,3 open 7,2,2"},
	{"h37", Skill::Calm, "2,0,0 0,0,0 3,0,0 throw 3,0,4 5,0,0 wait wait wait 6,0,2 8,0,2 8,0,3 8,0,0 8,1,0 8,1,4 6,1,4 throw 8,1,4 6,1,2 wait wait wait wait wait wait wait wait wait wait wait wait wait 6,1,4 1,1,4 1,1,3"},
	{"h37", Skill::Nightmare, "2,0,0 0,0,0 3,0,0 throw 3,0,4 5,0,0 wait wait wait 6,0,2 8,0,2 8,0,0 8,1,4 throw 8,1,4 6,1,2 wait wait wait wait wait wait wait wait wait 1,1,3"},
	{"h39", Skill::Normal, "0,1,2 0,1,0 0,1,3 1,1,5 3,1,4 2,1,3 3,1,3 wait wait 4,1,5 7,1,5 8,1,3 6,1,2 4,1,2 6,0,2 7,0,0 7,0,1 5,0,0 2,0,0 1,0,2 4,0,2 4,1,0 7,1,0 8,1,2 8,1,5 6,1,4 6,0,4 8,0,5 6,0,4 4,1,5 8,1,3 wait 7,1,2 8,1,2 7,1,3 4,1,3 3,1,5 0,1,5 0,1,4 8,1,1"},
	{"h39", Skill::Nightmare, "0,1,2 wait wait wait wait wait wait wait wait 0,1,0 3,1,0 wait 5,1,0 wait wait wait wait 7,1,1 5,1,0 wait 4,1,2 4,1,3 3,1,5 0,1,5 0,1,2 2,1,2 0,1,1 2,1,0 wait 0,1,0 4,0,2 6,0,0 3,0,0 3,0,2 8,1,2 8,1,0"},
	{"h40", Skill::Nightmare, "3,0,6 6,0,6 8,0,6 wait wait wait wait wait wait wait wait 7,0,5 5,0,6 2,0,6 6,0,0 0,0,0 pull 8,0,2 10,1,4 5,1,5 2,1,5 6,1,0 0,1,2"},
	{"h41", Skill::Calm, "3,1,6 4,0,5 6,1,5 5,1,6 6,0,5 8,0,4 8,0,1 6,1,1 5,1,0 6,0,1 wait wait wait wait 8,1,3 9,1,5 10,1,5 9,1,5 9,1,2 10,1,0 10,1,1"},
	{"h41", Skill::Nightmare, "3,1,6 4,0,5 6,1,5 5,1,6 6,0,5 8,0,4 8,0,1 6,1,1 5,1,0 6,0,1 8,0,2 9,1,3 11,1,3 10,1,5 11,1,2 10,1,1"},
	{"h42", Skill::Nightmare, "3,0,3 wait wait wait wait 3,0,2 wait 2,0,3 1,0,2 wait wait wait wait wait wait 6,0,3 5,0,3 3,0,6 2,1,6 5,1,3 4,1,6 2,1,3 0,1,3 6,1,3 9,1,0 11,0,1 10,0,3 open 11,0,6"},
	{"h43", Skill::Calm, "wait wait wait wait wait wait wait wait wait 0,0,5 2,0,6 5,0,6 4,0,4 6,0,3 6,0,4 8,0,3 10,0,2 11,0,0 11,1,2 11,1,3 11,1,0 8,1,0 7,1,2 wait wait wait wait 4,1,2 1,1,2 2,1,3 2,1,2 1,1,5 7,1,5 9,0,6 open 11,0,6"},
	{"h43", Skill::Nightmare, "0,0,5 2,0,6 4,0,5 4,0,2 6,0,3 6,0,4 8,0,3 10,0,2 9,0,0 11,1,0 11,1,3 11,1,0 8,1,0 7,1,2 4,1,2 1,1,2 1,1,5 4,1,5 7,1,5 8,0,6 9,0,6 open 11,0,6"},
	{"h44", Skill::Normal, "3,0,0 2,0,1 2,0,0 wait wait wait wait 5,0,0 7,0,1 9,0,0 6,0,0 wait 4,0,1 5,1,0 8,1,0 11,1,0 14,1,0 15,0,1 14,0,1 12,0,0 9,0,0 6,0,0 4,0,1 3,1,0 0,1,0 3,1,0 6,1,0 9,1,0 12,1,0 15,1,0 15,0,0 open 18,0,0 18,0,1 18,0,0"},
	{"h44", Skill::Nightmare, "3,0,0 2,0,0 4,0,1 3,1,0 6,1,0 wait wait wait wait 8,1,0 7,1,0 11,1,0 15,0,1 14,0,1 15,0,0 open 19,0,0"},
	{"h45", Skill::Calm, "1,0,0 2,1,1 0,1,2 2,2,2 2,3,0 0,3,0 throw 6,3,0 0,3,2 2,3,1 2,4,1 0,5,2 2,7,0 1,7,2 0,7,0 1,7,2 1,0,1 2,0,2"},
	{"h45", Skill::Normal, "1,0,0 2,1,1 0,1,2 2,2,2 1,2,2 wait 0,2,0 2,3,0 1,3,2 1,4,2 2,4,0 0,4,0 1,5,2 0,5,0 2,5,1 0,6,1 2,6,0 wait 2,7,1 0,7,2 1,7,0 2,7,2 0,7,1 2,7,0 2,7,2 0,7,0 2,7,1 0,7,2 1,7,0 2,7,2 0,7,1 1,7,0 2,7,2 0,7,1 2,7,0 2,7,1 0,7,2 1,7,0 2,7,1 0,7,2 0,7,1 2,7,0 2,7,1 0,7,2 0,7,0 2,7,0 2,7,2 0,7,1 2,7,0 1,7,2 0,7,0 2,7,1 2,7,2 0,7,1 2,7,0 2,7,2 0,7,2 0,7,0 2,7,1 0,7,2 0,7,0 2,7,1 1,7,2 0,7,0 1,3,1 1,0,1 1,0,2"},
	{"h45", Skill::Nightmare, "1,0,0 2,1,1 1,0,0 2,1,1 0,1,2 wait wait wait wait 0,2,0 wait wait wait wait 2,3,0 0,3,1 2,3,0 0,3,1 1,4,2 0,4,2 0,4,0 0,5,2 wait wait wait wait 2,6,2 1,6,2 1,7,2 1,0,1 2,0,2"},
	{"h47", Skill::Normal, "6,0,6 9,0,6 6,0,6 3,0,6 1,0,7 0,0,8 1,0,6 1,0,3 2,0,1 3,0,0 5,0,1 7,0,0 9,0,1 9,0,4 9,1,6 7,1,7 4,1,7 1,1,7 1,1,4 2,2,5 4,2,6 6,2,5 6,3,3 5,3,5 6,2,6 3,2,6 2,2,4 1,1,5 2,1,7 5,1,7 8,1,7 9,1,5 9,0,3 8,0,1 5,0,1 2,0,1 1,0,3 1,0,6 4,0,6 6,0,7"},
	{"h47", Skill::Nightmare, "6,0,6 9,0,6 6,0,6 3,0,6 1,0,7 0,0,8 1,0,6 1,0,3 2,0,1 3,0,0 5,0,1 7,0,0 9,0,1 9,0,4 9,1,6 7,1,7 4,1,7 1,1,7 1,1,4 2,2,5 4,2,6 6,2,5 6,3,3 6,2,6 2,2,4 2,1,7 8,1,7 9,0,3 5,0,1 1,0,3 4,0,6 5,0,8 4,0,6 1,0,6 1,0,3 2,0,1 5,0,1 7,0,0 6,0,8"},
	{"h48", Skill::Nightmare, "0,3,6 3,4,4 pull 3,4,5 5,4,6 6,4,4 6,4,1 4,4,0 0,3,6 5,2,6 3,0,6 3,0,3 pull wait 3,0,6 wait 1,0,6 0,0,5 1,0,3 6,2,5 6,3,0 3,4,2 3,2,3"},
	{"h49", Skill::Calm, "14,1,8 12,1,7 12,1,4 12,1,1 14,1,0 14,0,2 11,0,2 8,0,2 8,0,5 9,1,6 6,1,6 wait 5,2,3 10,2,2 11,2,3 wait 11,3,2 11,2,7 8,2,7 pull 6,1,6 7,1,9 4,1,6 3,1,1 0,1,2 0,1,0 2,1,2 4,1,4 5,1,9 8,1,6 8,1,5 10,2,4 6,3,3 8,3,4 8,4,3"},
	{"h49", Skill::Normal, "13,1,9 14,1,7 13,1,5 14,1,3 14,1,0 14,0,2 11,0,2 8,0,2 7,0,4 8,0,2 6,0,3 5,0,3 6,0,5 7,0,5 6,0,7 7,0,5 9,0,6 7,1,6 5,2,6 5,2,3 5,3,2 5,2,4 5,2,7 8,2,7 pull 5,2,7 5,2,4 6,2,2 9,2,2 wait wait wait wait 11,3,2 9,2,2 6,2,2 5,2,4 6,2,6 8,1,6 8,1,9 5,1,9 4,1,7 4,1,4 3,1,2 2,1,2 0,1,3 0,1,0 0,1,3 2,1,2 3,1,2 4,1,4 4,1,1 7,1,1 4,1,1 4,1,4 4,1,7 6,1,8 8,1,9 8,1,6 10,1,5 8,1,6 9,0,5 8,0,4 9,0,2 12,0,2 14,0,1 13,1,0 11,1,1 9,1,1 12,1,1 14,1,0 14,0,2 11,0,2 8,0,2 8,0,5 9,1,6 8,1,4 wait wait wait wait 10,1,4 10,2,4 7,2,4 fire 6,3,3 8,3,4 8,3,3"},
	{"h49", Skill::Nightmare, "14,1,8 14,1,5 12,1,4 14,1,3 13,1,1 14,0,0 13,0,2 10,0,2 7,0,2 5,0,3 6,0,5 9,0,5 8,1,6 6,2,6 6,2,7 5,3,7 6,2,7 8,2,7 pull 11,2,7 11,2,4 11,3,2 9,2,2 6,2,2 5,2,4 6,2,6 8,1,6 8,1,9 5,1,9 4,1,7 4,1,4 3,1,2 2,1,2 2,1,3 1,1,2 fire 2,1,2 fire 0,1,0 2,1,2 4,1,4 4,1,7 6,1,9 8,1,5 10,2,4 6,3,3 8,3,4 8,4,3"},
	{"h50", Skill::Calm, "2,0,9 3,1,8 5,1,9 7,0,9 6,0,7 7,0,5 8,0,5 open 11,0,5 11,3,5 pull wait 8,0,5 3,0,4 0,0,1 0,0,0"},
	{"h50", Skill::Normal, "2,0,9 3,1,8 5,1,9 7,0,9 6,0,7 6,0,5 8,0,5 open 11,0,5 11,3,5 pull wait wait wait wait 11,0,5 8,0,5 5,0,5 3,0,4 2,0,2 0,0,1"},
	{"h50", Skill::Nightmare, "2,0,9 3,1,8 5,1,9 7,0,8 5,0,5 6,0,5 8,0,5 open 7,0,5 fire 4,0,5 11,3,5 pull wait wait wait wait wait wait wait wait 8,0,5 3,0,6 2,0,1 0,0,0"},
	{"h51", Skill::Calm, "4,1,9 2,1,10 1,0,9 1,0,6 4,0,6 5,0,4 4,0,2 2,1,2 1,1,2 0,1,1 1,1,3 2,0,2 5,0,2 5,0,5 7,0,4 7,0,1 9,1,1 9,1,4 11,1,3 9,1,2 8,0,1 7,0,3 6,0,5 4,0,6 1,0,6 1,0,9 2,1,10 4,1,9 5,1,7 5,1,4 6,1,2 5,1,0"},
	{"h51", Skill::Normal, "4,1,9 2,1,10 1,0,9 1,0,6 4,0,6 5,0,4 4,0,2 2,1,2 1,1,2 0,1,1 1,1,3 2,0,2 5,0,2 5,0,5 7,0,4 7,0,1 9,1,1 9,1,4 11,1,3 9,1,2 8,0,1 7,0,3 6,0,5 4,0,6 1,0,6 1,0,9 2,1,10 4,1,9 5,1,7 5,1,4 6,1,2 6,1,0"},
	{"h51", Skill::Nightmare, "4,1,9 2,1,10 1,0,9 1,0,6 4,0,6 5,0,4 4,0,2 2,1,2 1,1,2 0,1,1 1,1,3 2,0,2 5,0,2 5,0,5 7,0,4 7,0,1 9,1,1 9,1,4 11,1,3 9,1,2 8,0,1 7,0,3 6,0,5 4,0,6 1,0,6 1,0,9 2,1,10 4,1,9 5,1,7 5,1,4 6,1,2 5,1,0"},
	{"h52", Skill::Calm, "3,3,5 2,3,7 2,2,9 4,2,8 wait wait wait wait 5,2,6 5,2,3 3,2,2 5,1,2 5,1,5 5,1,8 3,0,8 5,0,7 5,0,4 2,0,4 2,0,6 3,0,4 5,0,3 8,0,3 8,1,3 7,1,5 7,1,8 9,2,8 10,2,6 10,2,3 9,3,2 9,3,5 10,3,5 open 11,3,5 12,3,5"},
	{"h52", Skill::Normal, "3,3,5 2,3,7 2,2,9 2,3,9 3,2,8 5,2,7 5,2,4 4,2,2 4,1,2 5,1,4 3,1,5 5,1,6 4,1,8 4,0,8 7,0,8 wait 6,0,8 fire fire fire fire 5,0,7 fire 7,0,7 6,0,6 5,0,4 2,0,4 fire fire fire 2,0,6 3,0,4 5,0,3 8,0,3 10,1,3 10,1,6 9,1,8 7,2,8 7,2,5 7,2,2 9,3,2 9,3,5 10,3,5 open 11,3,5"},
	{"h52", Skill::Nightmare, "3,3,5 2,3,7 2,2,9 wait wait wait wait 4,2,8 5,2,6 5,2,3 3,2,2 5,1,2 5,1,5 5,1,8 3,0,8 5,0,7 6,0,7 5,0,7 6,0,7 5,0,8 3,0,8 wait wait 5,1,8 4,1,6 3,1,4 2,0,4 2,0,6 wait wait wait wait wait wait wait wait wait wait 2,0,4 2,0,5 5,0,3 8,0,3 7,1,5 9,2,8 10,2,3 9,3,5 10,3,5 open 12,3,5"},
	{"h53", Skill::Calm, "5,0,9 wait 3,0,8 0,0,8 2,0,7 3,0,5 4,0,7 6,0,8 8,0,7 open 9,0,5 11,0,4 wait 11,1,2 9,1,3 9,1,6 11,1,7 8,1,7 6,1,8 3,1,8 2,1,6 2,1,3 1,1,2 0,1,3 2,1,2 5,1,2 8,1,2 wait 7,1,2 8,1,3 wait 8,1,6 10,1,7 11,1,5 9,1,4 11,1,3 11,0,3 10,0,5 10,0,4 9,0,4 8,0,5 5,0,2 1,0,0"},
	{"h53", Skill::Normal, "5,0,9 3,0,8 0,0,8 2,0,7 3,0,5 6,0,5 8,0,6 8,0,7 open 9,0,5 11,0,4 11,1,2 9,1,3 9,1,6 11,1,7 8,1,7 6,1,8 3,1,8 2,1,6 2,1,3 0,1,2 2,1,3 4,1,2 7,1,2 8,1,4 8,1,7 11,1,7 11,1,4 9,1,3 11,1,2 11,0,4 11,0,6 9,0,7 8,0,5 8,0,2 5,0,2 4,0,0 2,0,0"},
	{"h53", Skill::Nightmare, "7,0,11 7,0,12 5,0,9 0,0,8 wait 2,0,7 2,0,5 2,0,3 0,0,2 3,0,5 3,0,4 8,0,6 8,0,7 open 11,0,4 9,1,3 9,1,6 11,1,7 wait 10,1,8 wait wait 9,1,8 wait wait 11,1,8 10,1,8 11,1,7 6,1,8 7,1,8 wait 9,1,7 8,1,6 2,1,6 0,1,2 4,1,2 8,1,4 11,1,7 9,1,3 11,0,4 9,0,7 8,0,2 5,0,2 2,0,0 1,0,0"},
	{"h55", Skill::Calm, "3,2,11 5,2,10 5,2,11 6,2,9 8,2,8 11,2,8 12,2,10 11,3,9 14,3,9 pull 12,3,10 12,2,10 11,2,8 8,2,8 5,2,8 4,2,6 wait 4,2,4 4,1,2 4,0,2 3,0,4 1,0,5 1,1,3 1,0,5 3,0,4 4,0,2 4,1,2 4,2,4 4,2,3 fire 4,2,7 4,2,8 4,2,9 7,3,9 8,3,4 7,2,4 open 8,2,6"},
	{"h55", Skill::Normal, "3,2,11 5,2,10 5,2,11 8,2,11 8,2,8 11,2,8 12,2,10 11,3,9 14,3,9 pull 12,3,10 12,2,10 wait 11,2,8 8,2,8 5,2,8 4,2,6 4,2,3 4,1,1 4,0,3 2,0,4 1,1,5 1,1,3 1,0,5 2,0,3 3,0,3 4,0,2 4,1,2 4,2,4 4,2,7 3,2,9 3,2,10 2,3,9 5,3,9 fire 7,3,8 6,3,6 8,3,5 7,2,4 open 8,2,6"},
	{"h55", Skill::Nightmare, "3,2,11 5,2,10 5,2,11 6,2,9 8,2,8 11,2,8 12,2,10 11,3,9 fire 14,3,9 pull 13,3,9 12,3,10 12,2,11 10,2,7 10,2,8 wait 10,1,2 9,0,6 5,0,6 2,0,5 1,1,3 3,0,4 4,1,2 4,2,7 3,3,9 7,3,7 7,2,4 open 8,2,6"},
	{"h56", Skill::Calm, "0,0,8 2,0,7 4,0,6 5,0,4 3,0,3 2,0,1 2,1,1 4,1,2 4,1,1 2,1,2 1,0,1 2,0,3 4,0,4 5,0,6 7,0,7 7,0,4 7,1,4 6,1,6 7,2,5 8,3,4 8,3,6 pull 8,2,4 7,2,6 7,1,6 8,1,4 7,0,5 7,0,8 5,0,9 7,0,10 9,0,11 11,0,12 14,0,12 16,0,11 14,0,10 16,0,9 14,0,8 13,0,10 12,0,10 10,0,9 11,0,7 10,0,5 13,0,5 16,0,5 16,0,2 15,0,0"},
	{"h56", Skill::Normal, "0,0,8 2,0,7 4,0,6 5,0,4 3,0,3 2,0,1 2,1,1 4,1,2 4,1,1 2,1,2 1,0,1 2,0,3 4,0,4 5,0,6 7,0,7 7,0,4 7,1,4 6,1,6 7,2,5 8,3,4 8,3,6 pull 8,2,4 7,2,6 7,1,6 8,1,4 7,0,5 7,0,8 5,0,9 7,0,10 9,0,11 11,0,12 14,0,12 16,0,11 14,0,10 12,0,11 12,0,10 11,0,8 10,0,6 12,0,5 14,0,4 16,0,3 16,0,1"},
	{"h56", Skill::Nightmare, "0,0,8 2,0,7 4,0,6 5,0,4 3,0,3 2,0,1 2,1,1 4,1,2 4,1,1 2,1,2 1,0,1 2,0,3 4,0,4 5,0,6 7,0,7 7,0,4 7,1,4 6,1,6 7,2,5 8,3,4 8,3,6 pull 8,2,4 7,2,6 7,1,6 8,1,4 7,0,5 7,0,8 5,0,9 7,0,10 9,0,11 11,0,12 14,0,12 16,0,11 14,0,10 12,0,11 11,0,9 10,0,7 11,0,5 14,0,5 15,0,3 16,0,1 14,0,0"},
	{"h57", Skill::Calm, "2,0,10 1,0,8 2,1,7 2,2,5 5,2,5 4,2,4 wait wait wait wait 5,2,6 6,2,4 9,2,4 11,2,4 open 12,2,4 wait 13,4,4 12,4,3 wait 13,4,3 8,4,1 4,4,1 1,3,1 5,3,3 9,3,1 7,2,2 3,2,0 6,1,2 8,1,6 11,1,3 12,0,7 10,0,9 open 13,1,9 11,1,10"},
	{"h57", Skill::Normal, "2,0,10 1,0,8 2,1,7 2,2,5 5,2,5 4,2,4 5,2,6 6,2,4 9,2,4 10,2,5 12,2,6 12,2,5 10,2,4 7,2,4 6,2,6 9,2,6 10,2,5 12,2,6 12,2,5 11,2,5 11,2,4 open 13,3,4 12,4,3 9,4,3 7,4,2 5,4,3 3,4,2 1,4,1 1,3,1 4,3,1 5,3,3 7,3,2 9,3,1 10,2,2 7,2,2 4,2,2 3,2,0 4,2,2 6,1,2 6,1,5 8,1,6 10,1,5 11,1,3 12,0,4 12,0,7 10,0,8 10,0,9 open 12,0,10 13,1,9 11,1,9"},
	{"h57", Skill::Nightmare, "2,0,10 1,0,8 2,1,7 2,2,5 5,2,5 4,2,4 4,2,5 2,2,6 1,1,7 2,2,6 wait 4,2,5 6,2,6 6,2,4 9,2,4 11,2,4 open 13,3,4 12,4,3 9,4,3 7,4,2 5,4,3 4,4,1 3,4,1 4,4,1 1,3,1 5,3,3 9,3,1 7,2,2 3,2,0 6,1,2 8,1,6 11,1,3 12,0,7 10,0,9 open 13,1,9 11,1,10"},
	{"h58", Skill::Calm, "3,1,14 5,1,13 7,1,12 9,1,11 11,0,11 9,0,10 9,0,7 wait wait wait wait 7,0,4 6,0,2 5,1,1 8,1,1 9,1,3 9,1,5 8,1,3 5,1,3 5,0,1 7,0,2 7,0,5 9,0,6 9,0,9 11,0,10 10,1,11 10,1,8 8,1,7 5,1,7 2,1,7 3,1,5 3,1,2 2,1,0 1,1,0 3,1,1 3,1,4 2,1,6 4,1,7 7,1,7 6,2,6 4,2,5 4,2,2 5,2,0 8,2,0 10,2,1 10,2,4 9,2,6 8,2,6 10,2,5 10,3,3 9,3,5 6,3,5 5,3,3 open 7,3,4 8,3,2"},
	{"h58", Skill::Normal, "3,1,14 5,1,13 7,1,12 9,1,11 11,0,11 9,0,10 9,0,7 8,0,5 7,0,3 5,0,2 6,1,1 9,1,1 9,1,4 9,1,5 9,1,2 7,1,1 5,0,1 7,0,2 7,0,5 9,0,6 9,0,9 11,0,10 10,1,11 8,1,10 7,1,8 5,1,7 2,1,7 3,1,5 3,1,2 2,1,0 1,1,0 3,1,1 3,1,4 2,1,6 4,1,7 7,1,7 6,2,6 4,2,5 4,2,2 5,2,0 8,2,0 10,2,1 10,2,4 9,2,6 8,2,6 10,2,5 10,3,3 9,3,5 6,3,5 5,3,3 open 7,3,4 8,3,4"},
	{"h58", Skill::Nightmare, "3,1,14 5,1,13 7,1,12 9,1,11 11,0,11 9,0,10 9,0,7 8,0,5 7,0,3 5,0,2 6,1,1 5,1,3 8,1,3 9,1,5 9,1,2 7,1,1 5,0,1 7,0,2 7,0,5 9,0,6 9,0,9 11,0,10 10,1,11 10,1,8 8,1,7 5,1,7 2,1,7 3,1,5 3,1,2 2,1,0 1,1,0 3,1,1 3,1,4 2,1,6 4,1,7 7,1,7 6,2,6 4,2,5 4,2,2 5,2,0 8,2,0 10,2,1 10,2,4 9,2,6 8,2,6 10,2,5 10,3,3 9,3,5 6,3,5 5,3,3 open 7,3,4 8,3,2"},
	{"h59", Skill::Nightmare, "3,2,7 6,2,7 9,2,7 8,1,6 5,1,6 5,1,3 3,1,2 1,1,1 1,0,1 4,0,1 7,0,1 9,0,2 10,0,3 pull 9,1,2 10,2,2"},
	{"h60", Skill::Nightmare, "1,0,4 3,0,3 4,0,1 6,1,1 7,1,3 6,2,4 3,2,4 4,2,5 pull 4,2,4 5,1,3 4,3,3 wait wait wait wait 3,3,1 6,3,1 6,3,3 7,3,1 7,3,4 6,2,5 5,2,3 5,5,3 5,4,4 7,5,3 3,5,5 2,6,3 0,6,3"},
	{"h61", Skill::Nightmare, "2,1,7 4,0,7 5,0,5 5,0,6 5,3,2 4,3,3 5,3,3 4,3,3 5,3,3 4,3,3 5,3,3 wait 4,3,3 wait 5,3,2 5,2,3 wait wait 6,2,3 5,2,2 5,2,3 5,2,2 wait wait 5,3,2 wait wait 5,2,2 5,3,3 wait wait 6,5,3 6,5,2 wait 6,5,2 6,5,3 4,5,2 5,3,2 wait 7,3,3 7,4,7"},
	{"h62", Skill::Nightmare, "6,2,5 4,2,4 1,2,4 1,1,4 3,1,5 4,1,3 2,1,2 3,0,1 5,0,2 wait wait wait wait 7,0,1 6,0,3 5,0,4 2,0,4 0,0,3 0,0,1 wait wait wait wait 11,0,3 9,0,5 8,0,6 10,1,6 open 12,2,7"},
	{"h63", Skill::Calm, "4,0,7 3,0,5 4,0,3 5,1,2 5,4,2 6,4,1 pull 5,3,2 5,0,2 4,0,2 3,0,4 1,0,3 0,0,1 2,0,2 2,0,1 3,0,3 1,0,4 0,0,4 4,0,5 7,0,5 open 10,0,2 10,0,0 11,0,5 11,0,8"},
	{"h63", Skill::Normal, "4,0,7 3,0,5 4,0,3 5,1,2 5,4,2 6,4,1 pull 5,3,2 5,0,2 4,0,2 3,0,4 1,0,3 0,0,1 2,0,2 2,0,1 3,0,3 1,0,4 4,0,4 4,0,5 7,0,5 open 8,0,3 10,0,2 8,0,1 10,0,0 11,0,1 11,0,5 11,0,7"},
	{"h63", Skill::Nightmare, "4,0,7 3,0,5 4,0,4 5,0,2 5,3,2 6,4,1 pull 5,3,2 wait wait wait wait 5,0,2 4,0,4 1,0,4 0,0,2 wait wait wait wait 1,0,2 2,0,2 0,0,1 0,0,4 2,0,5 4,0,5 7,0,5 open 8,0,3 10,0,2 8,0,1 10,0,0 11,0,1 11,0,5 11,0,8"},
	{"h66", Skill::Nightmare, "3,0,9 3,0,6 1,0,5 1,0,2 2,0,2 3,0,2 3,0,1 5,0,2 7,1,2 8,1,4 10,0,4 11,0,2 11,1,2 11,1,4 11,1,2 11,0,1 10,0,4 11,0,2 10,0,9 open 11,0,9 open 12,0,10"},
	{"h67", Skill::Nightmare, "4,6,7 6,6,6 6,6,3 7,6,1 8,5,2 8,4,4 8,4,7 5,4,7 4,4,5 6,4,4 6,1,4 5,0,5 4,0,7 7,0,7 8,0,5 8,0,2 pull 8,0,5 7,0,7 4,0,7 5,0,5 6,1,4 6,4,4 4,4,5 5,4,7 8,4,7 8,4,4 8,5,2 wait 8,4,4 8,4,6 7,4,7 5,4,7 wait 6,4,7 4,4,6 5,4,7 4,4,7 wait wait 4,4,6 wait 5,4,4 6,4,4 5,4,4 6,3,4 wait wait wait wait wait 6,2,4 wait 6,1,4 wait wait wait 6,2,4 5,0,4 wait 6,0,4 wait wait 5,0,4 3,0,5 3,0,4 8,6,2"},
	{"h69", Skill::Nightmare, "1,0,5 4,0,5 2,0,4 2,0,1 2,0,3 3,0,5 3,0,6 7,0,4 fire 11,0,2 11,0,3 11,1,1 11,1,5 11,1,3 wait 9,1,3 fire 7,1,3 10,1,5 4,1,5 3,1,3 fire 3,1,0"},
	{"h70", Skill::Nightmare, "1,1,6 2,1,4 wait wait wait wait 5,1,4 wait wait wait wait 11,1,4 8,0,2 4,0,4 8,0,2 10,0,3 10,0,6 10,1,6 9,1,8 5,1,7 open 5,4,8 fire 4,3,4 4,4,0"},
	{"h72", Skill::Calm, "6,1,10 7,1,8 10,1,8 11,1,9 11,1,6 10,1,4 9,1,2 11,1,1 11,1,2 9,1,1 7,1,2 7,1,5 6,1,7 6,2,7 8,2,6 9,2,4 10,2,2 11,2,2 11,3,2 11,3,5 9,3,6 6,3,6 4,3,5 4,3,2 2,3,1 2,1,2 4,1,3 5,1,1 pull 4,1,3 2,1,2 1,1,4 1,1,7 0,1,9 2,1,10 5,1,10 6,1,8 7,2,7 6,2,8 4,2,7 3,2,6 wait wait wait wait 4,2,4 open 7,2,4 7,2,3 5,2,4 4,2,2 7,2,2 10,2,2 11,2,2 11,3,2 11,3,3 11,3,6 8,3,6 5,3,6 3,3,5 2,3,3 2,3,4 wait wait 4,3,3 3,3,1 2,1,1 1,1,3 1,1,6 1,1,9 1,1,10 3,1,11 6,1,11 5,1,12"},
	{"h72", Skill::Normal, "6,1,10 7,1,8 9,1,9 9,1,7 8,1,5 9,1,3 8,1,3 7,1,1 10,1,1 11,1,1 11,0,3 wait wait 9,0,2 7,0,2 7,0,5 5,0,5 3,0,5 2,0,4 11,1,2 9,1,1 6,1,1 6,1,3 11,0,2 10,0,4 10,0,5 10,0,8 7,0,2 2,0,3 2,0,9 6,1,8 7,2,6 6,2,6 9,2,2 11,3,1 9,3,5 4,3,6 3,3,1 3,1,3 5,1,1 pull 2,1,2 1,1,7 2,1,10 6,1,8 5,2,6 4,2,4 open 5,2,4 5,2,4 7,2,3 11,2,3 9,3,5 2,3,2 1,1,9 5,1,12"},
	{"h72", Skill::Nightmare, "6,1,10 6,1,8 9,1,8 9,1,9 11,1,7 11,1,5 9,1,4 9,1,1 8,1,1 6,1,2 7,1,3 fire 7,1,6 6,1,6 6,1,7 fire 6,1,8 3,1,9 fire 2,1,9 fire 2,1,8 11,1,2 6,1,7 8,2,6 4,2,5 9,2,2 wait 9,3,6 2,3,1 5,1,1 pull 1,1,7 5,1,10 7,2,8 4,2,4 open 7,2,4 10,2,3 8,3,6 8,3,9 3,3,5 4,3,3 2,1,2 2,1,10 5,1,12"},
	{"h73", Skill::Calm, "6,0,4 9,0,4 12,0,4 13,0,2 13,1,4 10,1,4 11,1,6 10,1,4 7,1,4 6,1,6 4,1,5 3,1,5 4,2,4 6,2,3 8,2,2 10,2,3 8,2,3 9,2,3 wait 9,2,4 10,2,4 12,2,3 13,2,3 12,3,2 9,3,2 6,3,2 5,3,4 open 7,3,3 10,3,3 9,4,4 8,4,3"},
	{"h73", Skill::Normal, "4,0,5 6,0,4 9,0,4 12,0,4 13,0,2 13,1,4 10,1,4 11,1,6 8,1,6 6,1,5 4,1,4 3,2,5 2,2,6 3,1,5 4,2,4 3,2,4 6,2,4 7,2,3 9,2,2 8,2,4 11,2,4 13,2,3 12,3,2 9,3,2 6,3,2 5,3,4 open 8,3,4 10,3,3 9,4,4 8,4,3"},
	{"h73", Skill::Nightmare, "6,0,4 7,0,2 10,0,2 9,0,4 12,0,4 13,0,2 13,1,4 10,1,4 11,1,6 8,1,6 7,1,5 5,1,6 4,1,4 3,1,5 2,2,6 3,2,4 6,2,4 7,2,2 9,2,2 8,2,3 wait 10,2,3 9,2,2 7,2,2 fire 11,2,4 13,2,3 9,3,2 5,3,4 open 10,3,3 8,4,3 8,4,4"},
	{"h74", Skill::Calm, "4,4,7 5,4,5 7,4,4 7,3,4 10,3,4 13,3,4 14,3,2 14,3,0 pull 13,3,2 12,3,4 11,3,6 11,2,6 9,2,5 6,2,5 5,2,3 4,2,1 4,2,0 pull 5,2,0 7,2,1 7,1,3 5,1,4 2,1,4 2,1,7 2,0,5 4,0,4 6,0,3 8,0,4 11,0,4 11,0,1 13,1,1 13,1,4 12,2,5 9,2,5 11,2,6 wait wait wait wait 10,3,4 7,4,4 11,4,6 11,4,7 open 13,4,7"},
	{"h74", Skill::Normal, "4,4,7 5,4,5 7,4,4 7,3,4 10,3,4 13,3,4 14,3,2 14,3,0 pull 13,3,2 12,3,4 11,3,6 11,2,6 9,2,5 6,2,5 5,2,3 4,2,1 4,2,0 pull 5,2,0 7,2,1 7,1,3 5,1,4 2,1,4 2,1,7 2,0,5 4,0,4 6,0,3 8,0,4 11,0,4 11,0,1 13,1,1 13,1,4 12,2,5 12,1,5 9,3,7 7,3,3 9,4,6 11,4,7 open 13,4,7"},
	{"h74", Skill::Nightmare, "4,4,7 5,4,5 7,4,4 wait wait wait wait 7,3,4 10,3,4 13,3,4 14,3,2 14,3,0 pull 13,3,2 12,3,4 11,3,6 11,2,6 9,2,5 6,2,5 5,2,3 4,2,1 4,2,0 pull 5,2,0 7,2,1 7,1,3 5,1,4 2,1,4 2,1,7 2,0,5 4,0,4 6,0,3 8,0,4 11,0,4 11,0,1 13,1,1 13,1,4 12,2,5 11,2,7 9,3,7 7,3,6 7,3,3 7,4,5 9,4,6 11,4,7 open 13,4,7"},
	{"h75", Skill::Calm, "8,1,10 11,1,10 13,1,9 11,1,10 10,2,9 7,2,9 7,2,8 9,2,7 pull 8,2,8 6,2,9 7,2,7 6,2,9 wait wait wait wait 4,2,10 5,1,9 3,1,8 2,1,6 1,1,4 1,1,3 1,0,5 4,0,5 6,0,4 8,0,5 10,0,4 11,0,2 12,0,1 11,0,3 10,0,5 7,0,5 5,0,4 3,0,5 1,0,6 2,0,5 wait 5,0,5 4,0,5 5,0,5 6,0,4 1,0,5 3,1,4 7,1,2 9,1,2 14,1,3 open 15,1,1"},
	{"h75", Skill::Normal, "8,1,10 11,1,10 13,1,9 10,1,9 11,2,10 9,2,9 7,2,8 9,2,7 pull 7,2,8 6,2,10 4,1,10 5,1,8 3,1,7 1,1,6 2,1,4 1,0,3 2,0,5 5,0,5 7,0,4 9,0,3 11,0,4 11,0,1 12,0,1 11,0,3 10,0,5 7,0,5 5,0,4 3,0,5 1,0,4 2,1,3 4,1,2 3,1,2 5,1,2 9,1,4 12,1,3 14,1,3 open 15,1,1"},
	{"h75", Skill::Nightmare, "8,1,10 11,1,10 13,1,9 10,1,9 11,2,10 9,2,9 7,2,8 9,2,7 pull wait wait wait wait 7,2,8 wait 8,2,9 wait 10,2,10 4,1,10 4,1,8 1,1,5 1,0,4 5,0,4 10,0,5 12,0,1 11,0,1 13,0,2 10,0,5 8,0,6 5,0,4 5,0,2 1,0,4 1,1,3 wait 8,1,4 14,1,3 open 15,1,1"},
	{"h76", Skill::Calm, "8,1,10 7,1,8 4,1,8 3,1,6 2,1,4 1,1,3 3,1,4 3,1,5 5,1,6 5,1,3 3,1,8 9,1,8 8,1,10 10,1,7 7,2,6 open 10,2,9 10,2,10 7,2,7 10,2,4 9,2,7 7,1,7 7,0,8 13,0,8 14,0,12 pull 12,0,8 7,0,7 7,1,8 10,1,5 13,1,2 10,1,0"},
	{"h76", Skill::Normal, "8,1,10 7,1,8 4,1,8 3,1,6 2,1,4 3,1,4 5,1,5 4,1,8 7,1,8 9,1,8 8,1,8 5,1,8 3,1,8 wait 3,1,6 wait 3,1,4 2,1,3 wait 1,1,4 wait 2,1,4 wait 4,1,3 5,1,3 wait 4,1,3 wait wait wait wait wait wait wait 5,1,3 5,1,5 3,1,6 3,1,9 3,1,8 5,1,8 wait wait wait 8,1,8 wait 6,2,6 2,2,6 3,2,7 wait 6,2,6 10,2,6 wait 12,2,10 15,2,9 15,2,9 wait 14,2,8 7,2,6 open 7,2,9 10,2,9 10,2,4 7,1,7 7,0,8 14,0,12 pull 11,0,8 wait wait wait wait 7,1,8 13,1,2 10,1,0"},
	{"h76", Skill::Nightmare, "8,1,10 7,1,8 4,1,8 3,1,6 3,1,3 2,1,3 1,1,4 wait wait wait wait 3,1,5 3,1,5 3,1,8 wait wait wait wait 9,1,8 7,2,6 open 10,2,9 8,2,8 8,2,6 11,2,5 9,1,8 7,1,7 7,0,8 13,0,8 14,0,12 pull 12,0,12 13,0,10 12,0,11 14,0,12 wait wait wait wait wait wait 11,0,8 7,0,6 7,0,8 10,1,0"},
	{"h77", Skill::Calm, "0,2,8 1,2,6 4,2,6 6,2,5 7,2,3 6,2,1 5,2,3 7,2,2 9,2,1 7,2,2 7,2,5 9,2,6 7,3,6 open 6,4,5 5,4,5 pull 7,4,6 7,2,7 8,2,9 9,3,10 11,4,10 12,4,8 13,4,6 13,2,5 12,1,6 13,0,6 12,0,8 pull 13,0,6 13,1,6 fire 13,2,5 11,2,6 12,1,5 10,1,6 7,1,6 6,0,7"},
	{"h77", Skill::Normal, "1,2,8 2,2,6 5,2,6 7,2,5 6,2,3 5,2,1 6,2,3 7,2,1 wait wait wait wait 7,2,3 7,3,6 open 5,4,5 pull 5,4,6 wait 6,2,7 9,2,10 11,4,8 13,2,6 13,0,6 12,0,8 pull 13,0,7 wait 13,0,5 11,0,4 11,0,6 12,1,6 13,2,6 13,2,6 12,1,6 7,0,6 6,0,7"},
	{"h77", Skill::Nightmare, "1,2,8 2,2,6 5,2,6 7,2,5 6,2,3 5,2,1 6,2,3 7,2,1 7,2,3 7,3,6 open 5,4,5 pull 7,4,4 8,4,6 7,2,9 11,3,10 11,3,11 9,3,12 13,4,7 13,1,6 12,0,8 pull wait wait wait 11,0,6 8,1,6 6,0,7"},
	{"h78", Skill::Calm, "7,1,10 9,1,9 11,1,8 12,1,10 13,2,9 12,2,7 pull 13,2,9 12,1,8 10,1,7 7,1,7 4,1,7 2,1,8 1,0,9 4,0,9 5,0,11 5,0,9 8,0,9 9,0,7 11,0,6 10,1,5 9,1,5 7,1,6 7,0,4 9,0,3 11,0,3 11,0,0 13,0,1 13,1,3 13,1,4 pull 12,1,2 9,1,2 8,1,0 6,1,1 3,1,1 2,1,0"},
	{"h78", Skill::Normal, "7,1,10 9,1,9 11,1,8 12,1,10 13,2,9 12,2,7 pull 13,2,9 12,1,8 10,1,9 7,1,9 4,1,9 2,1,8 1,0,9 4,0,9 5,0,11 wait wait wait wait 6,0,9 9,0,9 11,0,8 9,0,9 9,1,5 7,1,6 9,0,3 7,0,3 13,0,1 13,1,4 pull 9,1,2 6,1,1 2,1,0"},
	{"h78", Skill::Nightmare, "7,1,10 9,1,9 11,1,8 12,1,10 13,2,9 12,2,7 pull 13,2,9 12,1,8 10,1,9 7,1,9 4,1,9 2,1,8 1,0,9 4,0,9 5,0,11 wait wait wait wait 6,0,9 9,0,9 11,0,8 11,1,6 9,1,5 7,1,5 7,0,3 10,0,3 11,0,1 13,1,1 13,1,4 pull 12,1,2 9,1,2 8,1,0 7,1,1 5,1,1 2,1,1"},
	{"n13", Skill::Nightmare, "2,0,1 2,0,0 0,0,1 wait 0,1,1 0,3,0 4,0,1 3,1,3 3,0,2"},
};

const Walkthrough* findWalkthrough(const Level& level, Skill skill) {
	const auto isIt = [&](const Walkthrough& plan) { return plan.level == level.id && plan.skill == skill; };
	const auto found = std::find_if(std::begin(kWalkthroughs), std::end(kWalkthroughs), isIt);
	return found == std::end(kWalkthroughs) ? nullptr : &*found;
}

// Con esa dificultad se puede llegar a la salida, aunque lo atrapen por el camino.
void checkCampaign(Skill skill) {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		Blueprint blueprint = createBlueprint(level);
		blueprint.skill = skill;
		Session session(blueprint);
		const Walkthrough* plan = findWalkthrough(level, skill);
		CHECK((plan ? Bot(session).play(plan->steps) : reachDoorstep(session, level) && leave(session)));
		CHECK(session.isFinished());
	}
}

} // namespace

TEST_CASE("Tranquila: la campaña se puede terminar") {
	checkCampaign(Skill::Calm);
}

TEST_CASE("Pesadilla: la campaña se puede terminar") {
	checkCampaign(Skill::Nightmare);
}

TEST_CASE("Paseo: la campaña se puede terminar, y a tiempo, sin que haya nadie") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		Blueprint blueprint = createBlueprint(level);
		blueprint.skill = Skill::Stroll;
		Session session(blueprint);
		CHECK(session.guards().empty());
		CHECK(session.spiderlings().empty());
		CHECK(((level.id == "h28" ? reachDoorstep(session, level) : walkToDoorstep(session)) && leave(session))); // en el horno, primero el traje
		CHECK(session.isFinished());
		CHECK((session.stars() & StarTime) != 0);
		CHECK((session.challenges() & MedalUnseen) == 0);
	}
}

TEST_CASE("Todos los niveles se pueden terminar con las tres estrellas") {
	std::set<std::string> ids;
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		CHECK(ids.insert(level.id).second); // sin repetir

		// Una partida recogiendo todos los cristales y encontrando todos los secretos.
		Session full(level);
		CHECK((level.drawing || static_cast<int>(full.crystals().size()) == level.crystals));
		Bot fullBot(full);
		if (level.id == "h05" || level.id == "h26" || level.id == "h27" || level.id == "h37" || level.id == "h39" || level.id == "h44" || level.id == "h45" || level.id == "h49") {
			REQUIRE(reachDoorstep(full, level)); // de paso, los coge todos
		}
		if (level.id == "h21") {
			REQUIRE(fullBot.goTo(findItem(full, ItemKind::Invisibility)));
		}
		if (level.id == "h28") {
			REQUIRE(fullBot.openSecrets());
			REQUIRE(fullBot.follow(kFurnacePlan));
		}
		if (level.id == "h29") {
			REQUIRE(fullBot.follow(kChargePlan));
			REQUIRE(fullBot.fight(kChargeRooms));
		}
		if (level.id == "h30") {
			REQUIRE(fullBot.follow(kGalleryPlan));
		}
		if (level.id == "h31") {
			REQUIRE(fullBot.provoke(kNeighborsPlace, kNeighborsCover));
			REQUIRE(fullBot.follow({{4, 0, 0}, {6, 0, 2}, {8, 0, 0}, {8, 0, 1}})); // los cristales, mientras se pelean
		}
		if (level.id == "h32") {
			REQUIRE(fullBot.hunt());
		}
		if (level.id == "h54") {
			REQUIRE(fullBot.joust());
		}
		if (level.id == "h50" || level.id == "h51" || level.id == "h52" || level.id == "h55" || level.id == "h57") {
			REQUIRE(fullBot.hunt()); // en el castillo, al de la gran sala, por los ventanales; en el cementerio, a la araña de las criptas; y en el puerto y en la ladera, a los que cortan el paso
		}
		if (level.id == "h68") {
			fullBot.hunt();
			fullBot.settle();
			REQUIRE(fullBot.openDoors());
			REQUIRE(fullBot.hunt());
			fullBot.settle();
		}
		if (level.id == "h33") {
			REQUIRE(fullBot.chop(kWoodcutterPlan));
		}
		if (level.id == "h34") {
			REQUIRE(fullBot.follow({kDemolitionPlace}));
			REQUIRE(fullBot.fireRocketAt(full.secrets()[0]));
			REQUIRE(fullBot.bombard(kDemolitionPlace));
		}
		if (level.id == "h72") {
			REQUIRE(fullBot.play(kMuseumPlan));
		}
		REQUIRE(fullBot.openDoors());
		REQUIRE(fullBot.openSecrets());
		REQUIRE(fullBot.breakWalls());
		for (const Crystal& crystal : full.crystals()) {
			REQUIRE((crystal.taken || fullBot.sneakTo(crystal.cell)));
			CHECK(crystal.taken);
		}
		while (full.needsRescue()) {
			REQUIRE(fullBot.sneakTo(full.goal())); // a por cada persona, y a por la que se haya asustado
		}
		REQUIRE(leave(full));
		CHECK(full.isFinished());
		CHECK((full.stars() & (StarExit | StarCrystals)) == (StarExit | StarCrystals));

		// Y otra yendo directo, para el reloj. Tiene que sobrar tiempo: una persona no es tan rápida.
		Session direct(level);
		REQUIRE(reachDoorstep(direct, level));
		REQUIRE(leave(direct));
		CHECK((direct.stars() & StarTime) != 0);
		CHECK(direct.seconds() < direct.targetSeconds() * 0.75);
		MESSAGE(level.id << ": directo " << direct.seconds() << " s, completo " << full.seconds() << " s, objetivo "
						 << direct.targetSeconds() << " s, atrapado " << direct.timesCaught() << " y " << full.timesCaught()
						 << " veces");
	}
}

TEST_CASE("Pisar la celda de salida termina la partida, se entre por donde se entre") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		Session session(level);
		REQUIRE(reachDoorstep(session, level));
		// Los últimos pasos, de uno en uno y arrimado a un lado de la puerta.
		const Vec3 step = centerOf(session.maze().cellOf(session.maze().exit)) - session.position();
		session.turn(std::atan2(step[0], -step[2]) - session.look().yaw, 0);
		for (int frame = 0; frame < 240 && !session.isFinished(); ++frame) {
			session.step({1, 0.4, step[1] > 0.7, step[1] < -0.7}, 1.0 / 120);
			CHECK(session.isFinished() == (session.currentCell() == session.maze().exit));
		}
	}
}

TEST_CASE("Los cristales están en sitios distintos, nunca en el inicio ni en la salida, y al azar, en callejones") {
	for (const Level& level : campaignLevels()) {
		const Session session(level);
		std::set<int> cells;
		for (const Crystal& crystal : session.crystals()) {
			CHECK(cells.insert(crystal.cell).second);
			CHECK((level.drawing || session.layout().linkCount(crystal.cell) == 1));
			CHECK(crystal.cell != session.maze().start);
			CHECK(crystal.cell != session.maze().exit);
		}
	}
}

TEST_CASE("El reloj espera al primer movimiento y se para al llegar") {
	Session session(campaignLevels()[0]);
	session.step({}, 1);
	CHECK(session.seconds() == 0);
	session.step({1, 0, false, false}, 0.01);
	CHECK(session.seconds() > 0);

	Bot(session).goTo(session.maze().exit);
	REQUIRE(session.isFinished());
	const double seconds = session.seconds();
	const Vec3 position = session.position();
	session.step({1, 0, false, false}, 1);
	CHECK(session.seconds() == seconds);
	CHECK(session.position() == position);
}

TEST_CASE("Con la palanca a medias se va a media velocidad, volando y andando") {
	for (const int index : {0, 1}) { // uno sin gravedad y otro con ella
		double distances[2];
		for (const double push : {1.0, 0.5}) {
			Session session(campaignLevels()[index]);
			const Vec3 before = session.position();
			for (int frame = 0; frame < 24; ++frame) {
				session.step({push, 0, false, false}, 1.0 / 120);
			}
			const Vec3 moved = session.position() - before;
			distances[push < 1] = std::hypot(moved[0], moved[2]);
		}
		CHECK(distances[0] > 0.3);
		CHECK(distances[1] == doctest::Approx(distances[0] / 2));
	}
}

TEST_CASE("La pista cuesta tiempo, dura unos segundos y no se cobra dos veces seguidas") {
	Session session(campaignLevels()[0]);
	session.showHint();
	CHECK(session.isHintVisible());
	CHECK(session.seconds() == 15);
	session.showHint();
	CHECK(session.seconds() == 15);
	session.step({}, 10);
	CHECK_FALSE(session.isHintVisible());
}

TEST_CASE("Se avisa una sola vez de cada cristal y de la salida") {
	Session session(campaignLevels()[0]);
	Bot bot(session);
	for (const Crystal& crystal : session.crystals()) {
		bot.goTo(crystal.cell);
	}
	bot.goTo(session.maze().exit);
	int crystals = 0;
	int exits = 0;
	for (const GameEvent event : session.takeEvents()) {
		crystals += event == GameEvent::CrystalTaken;
		exits += event == GameEvent::ExitReached;
	}
	CHECK(crystals == campaignLevels()[0].crystals);
	CHECK(exits == 1);
	CHECK(session.takeEvents().empty());
}

TEST_CASE("Se recuerda por dónde se ha pasado") {
	Session session(campaignLevels()[2]);
	const std::vector<int> path = findPath(session.maze(), session.maze().start, session.maze().exit);
	Bot(session).goTo(session.maze().exit);
	int crossed = 0;
	for (int cell = 0; cell < session.maze().cellCount(); ++cell) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			crossed += session.hasCrossed(cell, direction);
		}
	}
	CHECK(crossed == 2 * (static_cast<int>(path.size()) - 1));
	for (const int cell : path) {
		CHECK(session.hasVisited(cell));
	}
}
