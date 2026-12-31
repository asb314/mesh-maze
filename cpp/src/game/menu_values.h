#pragma once

#include "core/language.h"

namespace meshmaze {

// Lo que se usa en los menús para enseñar un ajuste y para cambiarlo.

inline const char* yesOrNo(bool value) {
	return value ? tr("Yes") : tr("No");
}

// Pasa al valor siguiente o al anterior, y del último vuelve al primero.
template <typename Enum>
Enum cycle(Enum value, int step, int count) {
	return static_cast<Enum>((static_cast<int>(value) + step + count) % count);
}

} // namespace meshmaze
