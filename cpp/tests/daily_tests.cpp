#include "core/blueprint_check.h"
#include "core/daily.h"
#include "core/progress.h"
#include "core/session.h"

#include <doctest/doctest.h>

using namespace meshmaze;

TEST_CASE("Los días se cuentan bien, también al cambiar de mes y de año") {
	CHECK(nameDay(2026, 1, 9) == "2026-01-09");
	CHECK(isNextDay("2026-12-24", "2026-12-25"));
	CHECK(isNextDay("2026-12-31", "2027-01-01"));
	CHECK(isNextDay("2028-02-28", "2028-02-29"));
	CHECK(!isNextDay("2027-02-28", "2027-02-29")); // no existe
	CHECK(!isNextDay("2026-12-24", "2026-12-24"));
	CHECK(!isNextDay("2026-12-25", "2026-12-24"));
	CHECK(!isNextDay("", "2026-12-24"));
	CHECK(!isNextDay("ayer", "hoy"));
}

TEST_CASE("El laberinto del día cuesta más según avanza la semana, y es siempre el mismo") {
	CHECK(difficultyOf("2026-12-21") == Difficulty::Easy); // lunes
	CHECK(difficultyOf("2026-12-24") == Difficulty::Medium);
	CHECK(difficultyOf("2026-12-26") == Difficulty::Hard);
	CHECK(difficultyOf("2026-12-27") == Difficulty::Extreme);
	CHECK(createBlueprint(createDailyLevel("2026-12-24")) == createBlueprint(createDailyLevel("2026-12-24")));
	CHECK(createBlueprint(createDailyLevel("2026-12-24")) != createBlueprint(createDailyLevel("2026-12-23")));
	for (int day = 1; day <= 28; ++day) {
		CHECK(checkBlueprint(createBlueprint(createDailyLevel(nameDay(2027, 2, day)))).empty());
	}
}

TEST_CASE("Los días seguidos se suman, y se pierden al faltar uno") {
	Progress progress;
	CHECK(progress.streakOn("2026-12-24") == 0);
	CHECK(progress.addDailyResult("2026-12-24", StarExit, 60));
	CHECK(progress.streakOn("2026-12-24") == 1);
	CHECK(!progress.addDailyResult("2026-12-24", StarExit | StarTime, 70)); // el mismo día no cuenta dos veces
	CHECK(progress.streakOn("2026-12-24") == 1);
	CHECK(progress.dailyRecordOf("2026-12-24").stars == (StarExit | StarTime));
	CHECK(progress.dailyRecordOf("2026-12-24").bestSeconds == 60);
	CHECK(progress.dailyRecordOf("2026-12-25").stars == 0);

	progress.addDailyResult("2026-12-25", StarExit, 90);
	CHECK(progress.streakOn("2026-12-26") == 2); // todavía está a tiempo de seguir
	CHECK(progress.streakOn("2026-12-27") == 0);
	const Progress loaded = Progress::fromText(progress.toText());
	CHECK(loaded.toText() == progress.toText());
	CHECK(loaded.streakOn("2026-12-25") == 2);
	CHECK(loaded.dailyRecordOf("2026-12-25").bestSeconds == 90);

	progress.addDailyResult("2026-12-28", StarExit, 90);
	CHECK(progress.streakOn("2026-12-28") == 1);
	CHECK(progress.daily.bestStreak == 2);
	CHECK(!progress.addDailyResult("2026-12-27", StarExit, 20)); // se quedó a medias, y se termina tarde
	CHECK(progress.streakOn("2026-12-28") == 1);
	CHECK(progress.daily.record.bestSeconds == 90);
	CHECK(Progress::fromText("daily\ndaily ayer x\n").daily.day.empty());
}
