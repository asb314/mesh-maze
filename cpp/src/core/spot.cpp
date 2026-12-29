#include "core/spot.h"

#include <algorithm>
#include <cstdlib>

namespace meshmaze {

bool BlockArea::contains(const Cell& cell) const {
	return cell[1] == corner[1] && cell[0] >= corner[0] && cell[0] < corner[0] + width && cell[2] >= corner[2] && cell[2] < corner[2] + depth;
}

BlockArea areaBetween(const Cell& one, const Cell& other) {
	return {{std::min(one[0], other[0]), one[1], std::min(one[2], other[2])}, std::abs(one[0] - other[0]) + 1, std::abs(one[2] - other[2]) + 1};
}

} // namespace meshmaze
