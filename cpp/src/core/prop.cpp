#include "core/prop.h"

#include "core/language.h"
#include "core/movement.h"
#include "core/outdoors.h"
#include "core/random.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <utility>

namespace meshmaze {

namespace {

static_assert(kPropDepth < kFlyBody.side && kPropDepth < kWalkBody.side);
static_assert(kLampDrop < kFlyBody.above && kLampDrop < kWalkBody.above);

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
	case Material::Castle:
		return {PropKind::Banner, PropKind::Banner, PropKind::SuitOfArmor, PropKind::SuitOfArmor, PropKind::Barrel};
	case Material::Field:
		return {PropKind::Tree, PropKind::Tree, PropKind::Bush};
	case Material::OpenAir:
		return {PropKind::Barrel, PropKind::Crate};
	case Material::Hotel:
		return {PropKind::Picture, PropKind::Picture, PropKind::Cabinet, PropKind::Plant, PropKind::Sofa};
	case Material::Marble:
		return {PropKind::Plant, PropKind::Vase, PropKind::Sofa, PropKind::Picture};
	case Material::Kitchen:
		return {PropKind::Cooker, PropKind::Cooker, PropKind::Cooker, PropKind::Crate};
	case Material::Pool:
		return {PropKind::Plant, PropKind::Plant, PropKind::Vase};
	case Material::Garage:
		return {PropKind::Barrel, PropKind::Barrel, PropKind::Crate};
	case Material::Gym:
		return {PropKind::Rack, PropKind::Rack, PropKind::Plant};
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
	return kind == PropKind::Picture || kind == PropKind::Mirror || kind == PropKind::Shelf || kind == PropKind::Bed || kind == PropKind::Outlet || kind == PropKind::Banner || (kind >= PropKind::Sofa && !isLamp(kind)) || isLamp(kind) || isOutward(kind) || fixedWallOf(kind) >= 0;
}

// Lo que ocupa cada uno: hacia cada lado, a lo largo de su pared, y lo que se separa de ella.
std::array<double, 2> spanOf(PropKind kind) {
	switch (kind) {
	case PropKind::Picture:
		return {0.3, 0.04};
	case PropKind::Banner:
		return {0.22, 0.04};
	case PropKind::Sconce:
		return {0.08, 0.12};
	case PropKind::Outlet:
		return {0.1, 0.14};
	case PropKind::Vine:
		return {0.16, 0.06};
	case PropKind::Shelf:
		return {0.38, kPropDepth};
	case PropKind::Bed:
		return {0.48, 0.3};
	case PropKind::Curtain:
		return {0.48, 0.08};
	case PropKind::Sofa:
	case PropKind::Cabinet:
	case PropKind::Cooker:
	case PropKind::Rack:
		return {0.4, kPropDepth};
	case PropKind::Barrier:
		return {0.48, kPropDepth};
	default:
		return {0.1, 0.2};
	}
}

// En una celda torcida, ¿cabe sin meterse en otra pared? Un espejo, una proa o unas aspas necesitan la suya recta.
bool fitsBentCell(const Maze& layout, const Prop& prop) {
	if (!layout.isBentCell(prop.cell)) {
		return true;
	}
	const auto isInCell = [&](const Vec3& point) { return layout.indexAt(point) == prop.cell; };
	if (axisOf(prop.wall) == 1) {
		const double reach = prop.kind == PropKind::Lamp ? 0.14 : prop.kind == PropKind::Mast ? 0.1 : prop.kind == PropKind::Drain ? 0.2 : prop.kind == PropKind::Puddle ? 0.34 : 0.42;
		const Vec3 center = centerOf(layout.cellOf(prop.cell));
		return isInCell(center + Vec3{reach, 0, reach}) && isInCell(center + Vec3{-reach, 0, reach}) && isInCell(center + Vec3{reach, 0, -reach}) && isInCell(center + Vec3{-reach, 0, -reach});
	}
	if (prop.kind == PropKind::Mirror || isOutward(prop.kind)) {
		return !layout.isBentWall(prop.cell, prop.wall);
	}
	const auto [half, depth] = spanOf(prop.kind);
	const double along = placeAlong(layout, prop);
	for (const double side : {-half, half}) {
		for (const double out : {0.02, depth}) {
			if (!isInCell(layout.pointOnWall(prop.cell, prop.wall, along + side, 0.5, out))) {
				return false;
			}
		}
	}
	return true;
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
	const char* names[] = {
		tr("Barrels"), tr("Crates"), tr("Plant"), tr("Vines"), tr("Vase"), tr("Bookshelf"), tr("Picture"),
		tr("Mirror"), tr("Puddle"), tr("Sewer cover"), tr("Drainpipe"), tr("Tree"), tr("Bush"), tr("Banner"), tr("Armor"), tr("Tombstones"), tr("Hay"), tr("Statue"), tr("Snowman"), tr("Mast"), tr("Prow"), tr("Windmill"), tr("Bed"),
		tr("Sofa"), tr("Cabinet"), tr("Curtain"), tr("Kitchen unit"), tr("Gym rack"), tr("Rug"), tr("Floor lines"), tr("Net or counter"), tr("Car"), tr("Big furniture"), tr("Gym machine"), tr("Lamp"), tr("Sconce"),
	};
	static_assert(std::size(names) == kPropKindCount);
	return names[static_cast<int>(kind)];
}

int countVariants(PropKind kind) {
	return kind == PropKind::Picture ? kPictureCount * kFrameCount : kind == PropKind::Mirror ? kWallMirror + 1 : kind == PropKind::Tree ? kTreeCount : kind == PropKind::Statue || kind == PropKind::Snowman || kind == PropKind::Sails || kind == PropKind::Curtain || kind == PropKind::Machine ? 3 : kind == PropKind::Sofa || kind == PropKind::Rack || kind == PropKind::Rug || kind == PropKind::Barrier ? 4 : kind == PropKind::Marking ? 18 : kind == PropKind::Cooker ? kKitchenUnits + 1 : isLamp(kind) ? 3 * kLampModels : 6;
}

MirrorShape mirrorShapeOf(int variant) {
	// Uno apaisado, uno de cuerpo entero y uno ovalado. Ninguno llega a donde pasan las tuberías.
	constexpr MirrorShape kShapes[] = {{0.27, 0.165, 0.5}, {0.15, 0.27, 0.39}, {0.165, 0.2, 0.47, true}};
	constexpr MirrorShape kWall = {0.46, 0.31, 0.37};
	static_assert(std::size(kShapes) == kMirrorShapes);
	return variant == kWallMirror ? kWall : kShapes[variant % kMirrorShapes];
}

bool hasMetalCrates(Material material, Land land) {
	return material == Material::Metal || material == Material::Garage || land == Land::Space;
}

bool isFragile(PropKind kind, Material material, Land land) {
	return kind == PropKind::Vase || kind == PropKind::Mirror || ((kind == PropKind::Barrel || kind == PropKind::Crate) && !hasMetalCrates(material, land));
}

std::vector<FragileProp> listFragile(const Maze& layout, const std::vector<Prop>& props, const std::vector<Material>& cells, Land land) {
	std::vector<FragileProp> fragile;
	for (const Prop& prop : props) {
		if (!isFragile(prop.kind, cells[prop.cell], land)) {
			continue;
		}
		const int axis = axisOf(prop.wall);
		Vec3 position = centerOf(layout.cellOf(prop.cell));
		position[axis] += signOf(prop.wall) * (0.5 - kPropDepth / 2);
		position[axis == 0 ? 2 : 0] += placeAlong(layout, prop);
		fragile.push_back({prop, layout.isBentWall(prop.cell, prop.wall) ? layout.pointOnWall(prop.cell, prop.wall, placeAlong(layout, prop), 0.5, kPropDepth / 2) : position});
	}
	return fragile;
}

bool isOnMirror(const Maze& layout, const Prop& mirror, const Vec3& point) {
	constexpr double kReach = 0.1; // lo que puede quedar por delante
	const MirrorShape shape = mirrorShapeOf(mirror.variant);
	const Cell cell = layout.cellOf(mirror.cell);
	const int axis = axisOf(mirror.wall);
	const Vec3 way = point - centerOf(cell);
	const double across = way[axis == 0 ? 2 : 0] / shape.halfWidth;
	const double above = (point[1] - cell[1] - shape.middle) / shape.halfHeight;
	const bool isInside = shape.isOval ? across * across + above * above < 1 : std::abs(across) < 1 && std::abs(above) < 1;
	return isInside && std::abs(0.5 - signOf(mirror.wall) * way[axis]) < kReach;
}

bool isLamp(PropKind kind) {
	return kind == PropKind::Lamp || kind == PropKind::Sconce;
}

bool isLit(const Prop& prop) {
	return isLamp(prop.kind) && (prop.variant < kLampModels || isLoose(prop));
}

bool isTorch(const Prop& prop, Material building) {
	return prop.kind == PropKind::Sconce && building == Material::Castle && isLit(prop);
}

bool isLoose(const Prop& prop) {
	return isLamp(prop.kind) && prop.variant >= 2 * kLampModels;
}

void switchLamps(std::vector<Prop>& props, const std::vector<int>& cells, bool areLit) {
	for (Prop& prop : props) {
		if (isLamp(prop.kind) && std::find(cells.begin(), cells.end(), prop.cell) != cells.end()) {
			prop.variant = prop.variant % kLampModels + (areLit ? 0 : kLampModels);
		}
	}
}

bool isReflective(PropKind kind) {
	return kind == PropKind::Mirror || kind == PropKind::Puddle;
}

int fixedWallOf(PropKind kind) {
	return kind == PropKind::Lamp ? Up : kind == PropKind::Drain || kind == PropKind::Puddle || kind == PropKind::Tombstone || kind == PropKind::Mast || kind == PropKind::Rug || kind == PropKind::Marking ? Down : -1;
}

bool fillsCell(PropKind kind) {
	return kind == PropKind::Car || kind == PropKind::Furniture || kind == PropKind::Machine;
}

int turnMarking(int variant, const std::array<int, kDirectionCount>& directions) {
	constexpr std::array kWays = {North, South, West, East}; // los lados, las T y las flechas van en este orden; y las esquinas, primero norte o sur
	const auto turn = [&](int index) { return static_cast<int>(std::find(kWays.begin(), kWays.end(), directions[kWays[index]]) - kWays.begin()); };
	if (variant < 4) {
		return turn(variant);
	}
	if (variant < 8) {
		const int one = turn((variant - 4) / 2);
		const int other = turn(2 + (variant - 4) % 2);
		return 4 + 2 * std::min(one, other) + std::max(one, other) - 2;
	}
	if (variant < 10) {
		return axisOf(directions[North]) == axisOf(North) ? variant : 17 - variant;
	}
	return variant < 14 ? 10 + turn(variant - 10) : 14 + turn(variant - 14);
}

bool replacesLowWall(const std::vector<Prop>& props, const Maze& layout, int cell, int direction) {
	const int beyond = layout.neighborOf(cell, direction);
	return std::any_of(props.begin(), props.end(), [&](const Prop& prop) {
		const bool isHere = prop.cell == cell || prop.cell == beyond;
		return isHere && (fillsCell(prop.kind) || (prop.kind == PropKind::Barrier && prop.wall == (prop.cell == cell ? direction : oppositeOf(direction))));
	});
}

bool isOutward(PropKind kind) {
	return kind == PropKind::Prow || kind == PropKind::Sails;
}

bool fitsHeight(const Maze& layout, const Prop& prop) {
	const int raise = layout.raiseAt(prop.cell);
	const int drop = layout.dropAt(prop.cell);
	if (drop == 0 && raise < kTallestRaise) {
		return true; // a los más altos el suelo les tapa un poco los pies
	}
	const double floor = raise * kRaiseStep;
	const double ceiling = 1 - drop * kRaiseStep;
	switch (prop.kind) {
	case PropKind::Lamp: // cuelga del techo, y no puede quedar a la altura de los ojos
		return raise + drop < 2;
	case PropKind::Vine:
		return ceiling - floor > 0.66;
	case PropKind::Picture: // a media altura
	case PropKind::Mirror:
		return raise < 2 && ceiling > 0.73;
	case PropKind::Banner:
		return raise < 2 && ceiling > 0.9;
	case PropKind::Sconce:
		return ceiling > 0.81;
	case PropKind::Outlet:
		return raise < 2 && ceiling > 0.39;
	case PropKind::Shelf:
	case PropKind::Statue:
		return raise < 2 && ceiling - floor > 0.699;
	case PropKind::SuitOfArmor:
		return raise < 2 && ceiling - floor > 0.84;
	case PropKind::Tree:
		return raise < 2 && ceiling - floor > 0.96;
	case PropKind::Plant:
		return ceiling - floor > 0.58;
	case PropKind::Cabinet:
	case PropKind::Cooker:
	case PropKind::Curtain:
	case PropKind::Rack:
	case PropKind::Furniture:
		return raise < 2 && ceiling - floor > 0.9;
	case PropKind::Rug:
	case PropKind::Marking:
	case PropKind::Barrier:
		return true;
	default: // lo que se deja en el suelo
		return ceiling - floor > 0.5;
	}
}

bool fitsProp(const Maze& layout, const Prop& prop, const std::vector<std::uint8_t>& airs) {
	const bool isStanding = prop.kind == PropKind::Barrel || prop.kind == PropKind::Crate || prop.kind == PropKind::Plant || prop.kind == PropKind::Vase || prop.kind == PropKind::Tree || prop.kind == PropKind::Bush || prop.kind == PropKind::SuitOfArmor || prop.kind == PropKind::Hay || prop.kind == PropKind::Statue || prop.kind == PropKind::Snowman;
	if (prop.kind == PropKind::Barrier) {
		return axisOf(prop.wall) != 1 && layout.hasLowWall(prop.cell, prop.wall) && !layout.isBentWall(prop.cell, prop.wall);
	}
	if (fillsCell(prop.kind)) {
		return axisOf(prop.wall) != 1 && layout.linkCount(prop.cell) == 0 && prop.cell != layout.start && layout.isInUse(prop.cell) && fitsHeight(layout, prop) && !layout.isBentCell(prop.cell);
	}
	if (!airs.empty() && !isStanding && (airs[prop.cell] >> prop.wall & 1) != 0) {
		return false;
	}
	if (layout.hasStair(prop.cell) || !fitsHeight(layout, prop) || (!layout.bends.empty() && !fitsBentCell(layout, prop))) {
		return false; // no hay sitio: lo ocupan los peldaños, o la pared está torcida
	}
	if (isOutward(prop.kind)) {
		const int beyond = layout.neighborOf(prop.cell, prop.wall);
		return axisOf(prop.wall) != 1 && !airs.empty() && (beyond < 0 || (!layout.isInUse(beyond) && !layout.isHollow(beyond) && airs[beyond] != 0));
	}
	if (prop.kind == PropKind::Mast && (airs.empty() || (airs[prop.cell] >> Up & 1) == 0)) {
		return false; // hace falta el cielo encima
	}
	const bool hasLadder = layout.hasLink(prop.cell, Up);
	if (const int fixed = fixedWallOf(prop.kind); fixed >= 0) {
		return prop.wall == fixed && !layout.hasLink(prop.cell, fixed);
	}
	if (axisOf(prop.wall) == 1 || layout.hasLink(prop.cell, prop.wall) || (hasLadder && prop.wall == East)) {
		return false; // la escalera está en la pared del este
	}
	const bool hasFloor = !layout.hasLink(prop.cell, Down);
	switch (prop.kind) {
	case PropKind::Picture:
	case PropKind::Mirror:
	case PropKind::Banner:
	case PropKind::Sconce:
		return true;
	case PropKind::Vine:
		return !hasLadder;
	case PropKind::Shelf:
	case PropKind::Bed:
	case PropKind::Sofa:
	case PropKind::Cabinet:
	case PropKind::Curtain:
	case PropKind::Cooker:
	case PropKind::Rack:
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
	const double side = layout.isBentWall(prop.cell, prop.wall) ? kCornerSide * layout.lineOf(prop.cell, prop.wall).span() : kCornerSide; // en una más corta, más cerca del medio
	return isHigh ? side : -side;
}

int treeFor(Land land, int variant) {
	const bool isPine = variant == 2 || variant == 3;
	switch (land) {
	case Land::Coast:
		return isPine ? variant : kPalm;
	case Land::Farm:
		return variant == 2 ? kSlimTree : variant == 3 ? kAutumnOak : variant;
	case Land::Jungle:
		return variant == 0 || variant == kAutumnOak ? 0 : kPalm;
	case Land::Snow:
		return isPine || variant == kDeadTree ? variant : variant == 1 ? kDeadTree : 2 + variant % 2;
	case Land::Space:
		return kBoulder;
	case Land::Meadow:
		break;
	}
	return variant;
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
	const std::vector<std::uint8_t> airs = listAirs(layout, cells);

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
		std::copy_if(std::begin(kWalls), std::end(kWalls), std::back_inserter(walls), [&](int wall) { return fitsProp(layout, at(wall), airs); });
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
			prop.variant = random.below(prop.kind == PropKind::Tree ? kPalm : prop.kind == PropKind::Cabinet ? kRoomCabinets : prop.kind == PropKind::Cooker ? kKitchenUnits : countVariants(prop.kind)); // las palmeras y los muebles de recepción, solo donde alguien los pone
		}
		props.push_back(prop);
	}
	return props;
}

void placeFixtures(
	std::vector<Prop>& props,
	const Maze& layout,
	const std::vector<Material>& cells,
	const std::vector<Light>& lights,
	const std::string& seed
) {
	Random random("instalacion:" + seed);
	const std::vector<Prop> before = props;
	const std::vector<std::uint8_t> airs = listAirs(layout, cells);
	const auto isFree = [&](const Prop& prop) {
		return fitsProp(layout, prop, airs) && std::none_of(before.begin(), before.end(), [&](const Prop& other) { return other.cell == prop.cell && other.wall == prop.wall; });
	};
	// Lo pone en una pared libre, mejor si se ve desde un paso que haya enfrente.
	const auto put = [&](PropKind kind, int cell, int variant) {
		std::vector<int> walls;
		for (const int wall : {East, West, Up, Down, South, North}) {
			if (isFree({kind, cell, wall})) {
				walls.push_back(wall);
			}
		}
		prefer(walls, [&](int wall) { return layout.hasLink(cell, oppositeOf(wall)); });
		if (!walls.empty()) {
			props.push_back({kind, cell, walls[random.below(static_cast<int>(walls.size()))], variant});
		}
	};
	for (int cell = 0; cell < layout.cellCount(); ++cell) {
		// Cada celda gasta los mismos números al azar, lleve algo o no.
		const double lampRoll = random.next();
		const double drainRoll = random.next();
		const int model = random.below(kLampModels);
		const bool isBroken = random.next() < 0.12;
		const int variant = random.below(countVariants(PropKind::Drain));
		const bool isOutside = cells[cell] == Material::Field || cells[cell] == Material::OpenAir;
		const bool isPlain = layout.linkCount(cell) == 0 || cell == layout.start || cell == layout.exit || cells[cell] == Material::Plain || isOutside;
		if (isPlain) {
			continue;
		}
		if (lampRoll < 0.3) {
			const bool isOff = isBroken || lights[cell] == Light::Dim || lights[cell] == Light::Dark;
			put(lampRoll < 0.14 ? PropKind::Lamp : PropKind::Sconce, cell, model + (isOff ? kLampModels : 0));
		} else if (cells[cell] != Material::Wood && cells[cell] != Material::Hotel && cells[cell] != Material::Marble && cells[cell] != Material::Gym && drainRoll < 0.18) {
			put(drainRoll < 0.1 ? PropKind::Drain : PropKind::Outlet, cell, variant);
		}
	}
}

void placeReflections(std::vector<Prop>& props, const Maze& layout, const std::vector<Material>& cells, bool gravity, const std::string& seed) {
	constexpr double kMirrorChance = 0.3; // de cada cuadro
	Random random("reflejos:" + seed);
	std::vector<bool> hasFloorProp(layout.links.size(), false);
	std::vector<bool> isDripping(layout.links.size(), false);
	for (Prop& prop : props) {
		// Como en placeFixtures, cada uno gasta los mismos números.
		const bool isChosen = random.next() < kMirrorChance;
		const int variant = random.below(kWallMirror);
		if (isChosen && prop.kind == PropKind::Picture && !layout.isBentWall(prop.cell, prop.wall)) {
			prop = {PropKind::Mirror, prop.cell, prop.wall, variant};
		}
		hasFloorProp[prop.cell] = hasFloorProp[prop.cell] || prop.wall == Down;
		isDripping[prop.cell] = isDripping[prop.cell] || prop.kind == PropKind::Outlet;
	}
	for (int cell = 0; cell < layout.cellCount() && gravity; ++cell) {
		const double roll = random.next();
		const int variant = random.below(countVariants(PropKind::Puddle));
		const bool isPlain = layout.linkCount(cell) == 0 || cell == layout.start || cell == layout.exit || cells[cell] == Material::Plain || cells[cell] == Material::Wood || cells[cell] == Material::Hotel || cells[cell] == Material::Marble || cells[cell] == Material::Gym;
		const double chance = isPlain ? 0 : isDripping[cell] ? 0.6 : cells[cell] == Material::Stone ? 0.12 : 0.05;
		const Prop puddle = {PropKind::Puddle, cell, Down, variant};
		if (roll < chance && !hasFloorProp[cell] && fitsProp(layout, puddle)) {
			props.push_back(puddle);
		}
	}
}

void loosenLamps(std::vector<Prop>& props, const std::vector<Light>& lights, const std::string& seed) {
	constexpr double kChance = 0.25; // de cada lámpara encendida
	Random random("flojas:" + seed);
	for (Prop& prop : props) {
		const bool isChosen = random.next() < kChance;
		if (isChosen && isLit(prop) && lights[prop.cell] != Light::Flickering) {
			prop.variant += 2 * kLampModels;
		}
	}
}

std::vector<PanelGlow> findGlows(const Maze& layout, const std::vector<Panel>& panels, const std::vector<Prop>& props, const std::vector<bool>& burning, const std::vector<bool>& toxic, const std::vector<Light>& lights) {
	std::vector<Glow> sides(layout.links.size() * kDirectionCount, Glow::None); // cada lado de cada celda
	for (const Prop& prop : props) {
		if (isLit(prop)) {
			sides[prop.cell * kDirectionCount + prop.wall] = lights[prop.cell] == Light::Flickering ? Glow::FailingLamp : Glow::Lamp;
		}
	}
	for (int cell = 0; cell < layout.cellCount(); ++cell) {
		if (burning[cell]) {
			sides[cell * kDirectionCount + Down] = Glow::Fire;
		}
		if (toxic[cell]) {
			sides[cell * kDirectionCount + Down] = Glow::Toxic;
			for (const int direction : {East, West, South, North}) {
				Glow& side = sides[cell * kDirectionCount + direction];
				side = side == Glow::None ? Glow::ToxicWall : side; // un aplique brilla más
			}
		}
	}
	std::vector<PanelGlow> glows;
	glows.reserve(panels.size());
	for (const Panel& panel : panels) {
		Cell low = panel.corner;
		--low[panel.axis];
		const bool hasLow = low[panel.axis] >= 0;
		const bool hasHigh = panel.corner[panel.axis] < layout.size[panel.axis];
		// El panel es el lado de más coordenada de una celda y el de menos de la otra.
		glows.push_back({
			hasLow ? sides[layout.indexOf(low) * kDirectionCount + panel.axis * 2] : Glow::None,
			hasHigh ? sides[layout.indexOf(panel.corner) * kDirectionCount + panel.axis * 2 + 1] : Glow::None,
		});
	}
	return glows;
}

} // namespace meshmaze
