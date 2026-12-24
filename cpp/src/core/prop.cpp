#include "core/prop.h"

#include "core/language.h"
#include "core/movement.h"
#include "core/random.h"

#include <algorithm>
#include <iterator>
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

// Los planos van en el centro de la pared; el resto, en una esquina.
bool isCentered(PropKind kind) {
	return kind == PropKind::Picture || kind == PropKind::Shelf;
}

// ¿Hay pared también al otro lado de su esquina?
bool isInCorner(const Maze& layout, const Prop& prop) {
	const int axis = axisOf(prop.wall) == 0 ? 2 : 0;
	return !layout.hasLink(prop.cell, axis * 2 + (placeAlong(layout, prop) > 0 ? 0 : 1));
}

// Deja solo las paredes que cumplen algo, si hay alguna.
template <typename Condition>
void prefer(std::vector<int>& walls, Condition isGood) {
	std::vector<int> good;
	std::copy_if(walls.begin(), walls.end(), std::back_inserter(good), isGood);
	if (!good.empty()) {
		walls = good;
	}
}

} // namespace

const char* nameProp(PropKind kind) {
	const char* names[] = {tr("Barrels"), tr("Crates"), tr("Plant"), tr("Vines"), tr("Vase"), tr("Bookshelf"), tr("Picture")};
	static_assert(std::size(names) == kPropKindCount);
	return names[static_cast<int>(kind)];
}

int countVariants(PropKind kind) {
	return kind == PropKind::Picture ? kPictureCount * kFrameCount : 6;
}

bool fitsProp(const Maze& layout, const Prop& prop) {
	const bool hasLadder = layout.hasLink(prop.cell, Up);
	if (axisOf(prop.wall) == 1 || layout.hasLink(prop.cell, prop.wall) || (hasLadder && prop.wall == East)) {
		return false; // la escalera está en la pared del este
	}
	const bool hasFloor = !layout.hasLink(prop.cell, Down);
	switch (prop.kind) {
	case PropKind::Picture:
		return true;
	case PropKind::Vine:
		return !hasLadder;
	case PropKind::Shelf:
		return hasFloor && !hasLadder; // es demasiado ancha para ponerla junto a una escalera
	default:
		return hasFloor;
	}
}

double placeAlong(const Maze& layout, const Prop& prop) {
	if (isCentered(prop.kind)) {
		return 0;
	}
	const bool isNorthOrEast = prop.wall == North || prop.wall == East;
	// Con escalera, que está al sureste, todas giran a la siguiente esquina.
	const bool isHigh = layout.hasLink(prop.cell, Up) ? isNorthOrEast : !isNorthOrEast;
	return isHigh ? kCornerSide : -kCornerSide;
}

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
		const std::vector<PropKind> kinds = kindsOf(cells[cell]);
		if (kinds.empty()) {
			continue;
		}
		Prop prop{pick(kinds), cell};
		const auto at = [&](int wall) { return Prop{prop.kind, cell, wall}; };
		std::vector<int> walls;
		std::copy_if(std::begin(kWalls), std::end(kWalls), std::back_inserter(walls), [&](int wall) { return fitsProp(layout, at(wall)); });
		if (walls.empty()) {
			continue; // si el que toca no cabe, nada: con otro en su lugar, donde hay muchas trampillas todo serían cuadros
		}
		if (isCentered(prop.kind)) {
			// Mejor en una pared con un paso enfrente: se ve al llegar, desde lejos.
			prefer(walls, [&](int wall) { return layout.hasLink(cell, oppositeOf(wall)); });
		} else {
			prefer(walls, [&](int wall) { return isInCorner(layout, at(wall)); });
		}
		prop.wall = pick(walls);
		if (prop.kind == PropKind::Picture) {
			prop.variant = pictures[pictureTurn % kPictureCount] + kPictureCount * (pictureTurn / kPictureCount % kFrameCount);
			++pictureTurn;
		} else {
			prop.variant = random.below(countVariants(prop.kind));
		}
		props.push_back(prop);
	}
	return props;
}

} // namespace meshmaze
