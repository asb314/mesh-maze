#pragma once

#include "core/difficulty.h"

namespace meshmaze {

// El laberinto del día: cada fecha tiene el suyo, el mismo para todos, y cuesta más según avanza la semana. Los días van
// como texto, año-mes-día: «2026-12-24».
std::string nameDay(int year, int month, int day);
// ¿Es `after` el día siguiente a `before`?
bool isNextDay(const std::string& before, const std::string& after);

// Fácil el lunes, media hasta el jueves, difícil el viernes y el sábado, y extrema el domingo.
Difficulty difficultyOf(const std::string& day);
Level createDailyLevel(const std::string& day);

} // namespace meshmaze
