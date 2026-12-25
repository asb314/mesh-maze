#include "core/daily.h"

#include <chrono>
#include <cstdio>

namespace meshmaze {

namespace {

// Los días que han pasado desde 1970. Un texto que no sea una fecha da 0.
std::chrono::sys_days toDays(const std::string& day) {
	int year = 0;
	unsigned month = 0;
	unsigned number = 0;
	std::sscanf(day.c_str(), "%d-%u-%u", &year, &month, &number);
	const std::chrono::year_month_day date{std::chrono::year(year), std::chrono::month(month), std::chrono::day(number)};
	return date.ok() ? std::chrono::sys_days(date) : std::chrono::sys_days{};
}

} // namespace

std::string nameDay(int year, int month, int day) {
	char text[32];
	std::snprintf(text, sizeof(text), "%04d-%02d-%02d", year, month, day);
	return text;
}

bool isNextDay(const std::string& before, const std::string& after) {
	return toDays(after) - toDays(before) == std::chrono::days(1);
}

Difficulty difficultyOf(const std::string& day) {
	// De domingo a sábado, como los cuenta <chrono>.
	constexpr Difficulty kWeek[] = {
		Difficulty::Extreme, Difficulty::Easy, Difficulty::Medium, Difficulty::Medium, Difficulty::Medium, Difficulty::Hard, Difficulty::Hard,
	};
	return kWeek[std::chrono::weekday(toDays(day)).c_encoding()];
}

Level createDailyLevel(const std::string& day) {
	return createRandomLevel(difficultyOf(day), "dia " + day);
}

} // namespace meshmaze
