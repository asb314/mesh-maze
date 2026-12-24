#include "core/prop.h"

#include "core/movement.h"
#include "core/random.h"

#include <algorithm>
#include <utility>

namespace meshmaze {

namespace {

static_assert(kPropDepth < kFlyBody.side && kPropDepth < kWalkBody.side);

constexpr int kWalls[] = {East, West, South, North};
// Lo que va en una esquina se aparta esto del centro de la pared.
constexpr double kCornerSide = 0.3;

// Los de cada material. Los que salen dos veces son el doble de frecuentes.
std::vector<PropKind> kindsOf(Material material) {
	switch (material) {
	case Material::Brick:
		return {PropKind::Barrel, PropKind::Barrel, PropKind::Crate, PropKind::Picture};
	case Material::Stone:
		return {PropKind::Vine, PropKind::Vine, PropKind::Vase, PropKind::Barrel};
	case Material::Metal:
		return {PropKind::Barrel, PropKind::Crate, PropKind::Crate};
	case Material::Wood:
		return {PropKind::Picture, PropKind::Shelf, PropKind::Shelf, PropKind::Crate};
	case Material::Tile:
		return {PropKind::Plant, PropKind::Plant, PropKind::Vase, PropKind::Picture};
	case Material::Plain:
	case Material::Mixed:
		break;
	}
	return {}; // las paredes lisas se quedan lisas
}

double chanceIn(const Maze& layout, int cell) {
	const int links = layout.linkCount(cell);
	return links == 1 ? 0.7 : links == 2 ? 0.3 : 0.6;
}

// ¿Cabe uno de esa clase en la celda? No puede haber trampilla en el suelo donde se apoya, ni en el techo del que
// cuelga. Una estantería, además, es demasiado ancha para ponerla junto a una escalera.
bool fits(const Maze& layout, int cell, PropKind kind) {
	const bool hasFloor = !layout.hasLink(cell, Down);
	const bool hasCeiling = !layout.hasLink(cell, Up);
	switch (kind) {
	case PropKind::Picture:
		return true;
	case PropKind::Vine:
		return hasCeiling;
	case PropKind::Shelf:
		return hasFloor && hasCeiling;
	default:
		return hasFloor;
	}
}

// Los planos van en el centro de la pared; el resto, en una esquina.
bool isCentered(PropKind kind) {
	return kind == PropKind::Picture || kind == PropKind::Shelf;
}

} // namespace

std::vector<Prop> placeProps(const Maze& layout, const std::vector<Material>& cells, const std::string& seed) {
	Random random("objetos:" + seed);
	const auto pick = [&](const auto& options) { return options[random.below(static_cast<int>(options.size()))]; };

	// Los cuadros salen barajados: hasta que no han salido todos, no se repite ninguno. Y entonces, con otro marco.
	std::vector<int> pictures(kPictureCount);
	for (int i = 0; i < kPictureCount; ++i) {
		pictures[i] = i;
	}
	for (int i = kPictureCount - 1; i > 0; --i) {
		std::swap(pictures[i], pictures[random.below(i + 1)]);
	}
	int pictureTurn = 0;

	std::vector<Prop> props;
	for (int cell = 0; cell < layout.cellCount(); ++cell) {
		// El inicio y la salida ya se distinguen solos.
		const bool isPlain = layout.linkCount(cell) == 0 || cell == layout.start || cell == layout.exit;
		if (isPlain || random.next() >= chanceIn(layout, cell)) {
			continue;
		}
		// Si el que toca no cabe, nada. Con otro en su lugar, donde hay muchas trampillas todo serían cuadros.
		const std::vector<PropKind> kinds = kindsOf(cells[cell]);
		if (kinds.empty()) {
			continue;
		}
		Prop prop{pick(kinds), cell};
		if (!fits(layout, cell, prop.kind)) {
			continue;
		}
		prop.isMetal = cells[cell] == Material::Metal;

		std::vector<int> walls;
		for (const int wall : kWalls) {
			// La escalera está en la pared del este: ahí no se pone nada.
			if (!layout.hasLink(cell, wall) && !(wall == East && layout.hasLink(cell, Up))) {
				walls.push_back(wall);
			}
		}
		if (isCentered(prop.kind)) {
			// Mejor en una pared con un paso enfrente: se ve al llegar, desde lejos.
			std::vector<int> facing = walls;
			std::erase_if(facing, [&](int wall) { return !layout.hasLink(cell, oppositeOf(wall)); });
			walls = facing.empty() ? walls : facing;
		}
		if (walls.empty()) {
			continue;
		}
		prop.wall = pick(walls);

		if (prop.kind == PropKind::Picture) {
			prop.variant = pictures[pictureTurn % kPictureCount] + kPictureCount * (pictureTurn / kPictureCount % kFrameCount);
			++pictureTurn;
		} else {
			prop.variant = random.below(6);
		}
		if (!isCentered(prop.kind)) {
			// Hacia la esquina que tenga pared al otro lado. Con escalera, siempre la contraria.
			const bool isAlongX = axisOf(prop.wall) == 2;
			const bool hasLow = !layout.hasLink(cell, isAlongX ? West : North);
			const bool hasHigh = !layout.hasLink(cell, isAlongX ? East : South) && !layout.hasLink(cell, Up);
			const bool isHigh = hasLow == hasHigh ? random.next() < 0.5 && !layout.hasLink(cell, Up) : hasHigh;
			prop.along = isHigh ? kCornerSide : -kCornerSide;
		}
		props.push_back(prop);
	}
	return props;
}

} // namespace meshmaze
