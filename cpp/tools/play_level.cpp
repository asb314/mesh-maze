// El jugador simulado de las pruebas, para probar laberintos sueltos: `mesh_maze_play <nivel.txt>...`
//
// Juega cada uno en las cuatro dificultades y de dos maneras: directo a la salida, esquivando a los vigilantes, y a por todo. Dice lo que
// tarda y cuántas veces lo atrapan. Termina con error si un laberinto tiene fallos graves o si en alguna dificultad no lo acaba de ninguna
// de las dos maneras. Eso no siempre quiere decir que no se pueda: los hay que piden una idea que no tiene.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/skill.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <future>
#include <iterator>
#include <string>
#include <vector>

using namespace meshmaze;

namespace {

constexpr int kPatience = 60; // segundos de verdad para cada laberinto: el jugador puede quedarse dando vueltas

struct Result {
	bool isDone = false;
	double seconds = 0;
	double target = 0;
	int caught = 0;
	int kills = 0;
	Cell place = {0, 0, 0}; // dónde está al dejarlo
};

Result play(Blueprint plan, Skill skill, bool takesAll) {
	plan.skill = skill;
	Session session(planToPlay(std::move(plan)));
	Bot bot(session);
	const bool isDone = takesAll ? bot.playAll() : bot.openDoors() && bot.leave();
	return {isDone && session.isFinished(), session.seconds(), session.targetSeconds(), session.timesCaught(), session.killCount(), session.maze().cellOf(session.currentCell())};
}

void print(const char* name, const Result& result) {
	std::printf("    %-10s ", name);
	if (result.isDone) {
		std::printf("%4.0f s", result.seconds);
	} else {
		std::printf("stuck in %d,%d,%d after %.0f s", result.place[0] + 1, result.place[1] + 1, result.place[2] + 1, result.seconds);
	}
	std::printf(", caught %d, brought down %d\n", result.caught, result.kills);
}

bool check(const char* path) {
	std::ifstream file(path, std::ios::binary);
	std::string error = "cannot open it";
	const std::optional<Blueprint> plan = file ? readBlueprint({std::istreambuf_iterator<char>(file), {}}, error) : std::nullopt;
	if (!plan) {
		std::printf("%s: %s\n", path, error.c_str());
		return false;
	}
	std::printf("%s\n", plan->name.c_str());
	bool isGood = true;
	for (const Problem& problem : checkBlueprint(*plan)) {
		std::printf("  %s: %s\n", problem.isSerious ? "Error" : "Warning", problem.text.c_str());
		isGood = isGood && !problem.isSerious;
	}
	if (!isGood) {
		return false;
	}
	std::vector<std::future<Result>> results; // primero directo y luego a por todo, en cada dificultad
	for (int i = 0; i < 2 * kSkillCount; ++i) {
		results.push_back(std::async(std::launch::async, play, *plan, static_cast<Skill>(i / 2), i % 2 == 1));
	}
	const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(kPatience);
	for (std::future<Result>& result : results) {
		if (result.wait_until(end) != std::future_status::ready) {
			std::printf("  The simulated player goes round and round\n");
			std::fflush(stdout);
			std::_Exit(1); // no hay otra forma de pararlo
		}
	}
	for (int i = 0; i < kSkillCount; ++i) {
		const Result direct = results[2 * i].get();
		const Result all = results[2 * i + 1].get();
		std::printf("  %s, time star in %.0f s\n", fileNameOf(static_cast<Skill>(i)), direct.target);
		print("way out", direct);
		print("everything", all);
		isGood = isGood && (direct.isDone || all.isDone);
	}
	return isGood;
}

} // namespace

int main(int count, char** arguments) {
	if (count < 2) {
		std::puts("mesh_maze_play <level.txt>...");
		return 1;
	}
	bool isGood = true;
	for (int i = 1; i < count; ++i) {
		isGood = check(arguments[i]) && isGood;
		std::fflush(stdout);
	}
	return isGood ? 0 : 1;
}
