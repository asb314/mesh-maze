#include "view/scene_builder.h"

#include "core/fountain.h"
#include "core/light.h"
#include "core/low_passage.h"
#include "core/outdoors.h"
#include "core/recording.h"
#include "core/stair.h"
#include "render/prop_maker.h"
#include "view/palette.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <initializer_list>
#include <numbers>

namespace meshmaze {

namespace {

// El mismo color, más o menos encendido.
Color3 scale(const Color3& color, double factor) {
	const auto part = static_cast<float>(factor);
	return {color[0] * part, color[1] * part, color[2] * part};
}

// Cuánta luz le llega a algo que no brilla solo. A oscuras y sin linterna, lo de al lado aún se ve un poco.
// La luz de una celda, de 0 a 1. Con la visión nocturna, no hay sitios a oscuras.
double brightnessAt(const Session& session, int cell) {
	return session.seesInDark() ? 1 : brightnessOf(session.lights()[cell]);
}

double lightAt(const Scene& scene, const Session& session, int cell, const Vec3& point) {
	const double nearby = 0.5 * std::exp(-1.2 * length(point - scene.camera.eye));
	return std::min(1.0, std::max(brightnessAt(session, cell), nearby) + flashlightAt(scene, point));
}

// Las líneas del camino van algo por debajo de los ojos, para no taparlos.
constexpr Vec3 kGuideOffset = {0.08, -0.3, 0.08};
// Hasta dónde se dibujan las escaleras. En la malla se ven a través de las paredes y estorban.
constexpr double kLadderRange = 9;
constexpr double kLadderRangeMesh = 2.5;
constexpr double kWebRange = 6;
constexpr double kSparkRange = 7;
constexpr double kTrapRange = 12;
constexpr double kLooseRange = 14; // más lejos, que una lámpara parpadee no se nota
// Lo que alumbra una explosión: durante cuántos segundos y hasta cuántas celdas.
constexpr double kBlastLight = 0.4;
constexpr double kMuzzle = 0.3; // más cerca de los ojos que esto, no se dibuja lo que sale del arma
constexpr double kBlastLightRange = 7;

// ¿Queda ese punto demasiado lejos para dibujar lo que hay en él? En una maqueta, donde se ve todo a la vez, solo lo que se ha cortado.
bool isFar(const Scene& scene, const Vec3& point, double range) {
	return scene.cut ? point[scene.cut->axis] > scene.cut->place : length(point - scene.camera.eye) > range;
}

// Qué celdas se enseñan. En la partida, todas; en el mapa, las que se han visto.
using CellFilter = std::function<bool(int cell)>;
bool showEveryCell(int) {
	return true;
}

// La salida. Mientras falta el ídolo, o queda en pie un jefe, está cerrada: apagada, quieta y sin la gema de dentro.
void addExit(Scene& scene, const Session& session, double time) {
	if (session.isArena()) {
		return; // no hay
	}
	const Vec3 exit = centerOf(session.maze().cellOf(session.maze().exit));
	if (session.isExitClosed()) {
		scene.addCube(exit, 0.22, 0, scale(palette::kExit, 0.4), 3);
		return;
	}
	scene.addCube(exit, 0.22, time, palette::kExit, 3);
	scene.addGem(exit, 0.15, -time, palette::kExit);
}

// La secreta es igual, de otro color, y no se enseña hasta que se ha visto: en la malla se vería a través de las paredes.
void addSecretExit(Scene& scene, const Session& session, double time, const CellFilter& isShown) {
	const int cell = session.blueprint().secretExit;
	if (cell < 0 || !isShown(cell)) {
		return;
	}
	const Vec3 exit = centerOf(session.maze().cellOf(cell));
	scene.addCube(exit, 0.22, time, palette::kSecret, 3);
	scene.addGem(exit, 0.15, -time, palette::kSecret);
	scene.secretCell = session.maze().cellOf(cell);
}

// El ídolo: una figura de oro, a bloques, sobre un pedestal de piedra. Brilla algo aunque esté a oscuras.
void addIdol(Scene& scene, const Vec3& center, double light) {
	const Color3 gold = scale(palette::kIdol, std::max(light, 0.55));
	const Color3 stone = scale(palette::kPedestal, std::max(light, 0.3));
	const auto add = [&](const Vec3& place, const Vec3& half, const Color3& color) { scene.addBlock(center + place, half, color); };
	add({0, -0.44, 0}, {0.17, 0.06, 0.17}, stone);
	add({0, -0.29, 0}, {0.11, 0.09, 0.11}, scale(stone, 0.8));
	add({0, -0.18, 0}, {0.15, 0.025, 0.15}, stone);
	add({0, -0.125, 0}, {0.085, 0.03, 0.085}, gold); // las piernas, el cuerpo, los brazos y la cabeza
	add({0, -0.03, 0}, {0.055, 0.075, 0.045}, gold);
	add({0, 0.0, 0}, {0.095, 0.022, 0.03}, gold);
	add({0, 0.095, 0}, {0.06, 0.05, 0.055}, gold);
	add({0, 0.165, 0}, {0.085, 0.02, 0.02}, gold); // la corona
	add({0, 0.195, 0}, {0.02, 0.03, 0.02}, gold);
	for (const double front : {-0.058, 0.058}) { // los ojos, por los cuatro lados: siempre mira a quien lo mira
		for (const double aside : {-0.028, 0.028}) {
			add({aside, 0.1, front}, {0.013, 0.013, 0.004}, palette::kIdolEyes);
			add({front * 1.07, 0.1, aside}, {0.004, 0.013, 0.013}, palette::kIdolEyes);
		}
	}
}

void addCrystals(Scene& scene, const Session& session, double time, const CellFilter& isShown) {
	for (const Crystal& crystal : session.crystals()) {
		if (!crystal.taken && isShown(crystal.cell)) {
			const double bob = 0.03 * std::sin(time * 2 + crystal.cell); // sube y baja un poco
			scene.addGem(middleOf(session.layout(), crystal.cell) + Vec3{0, bob, 0}, 0.14, time, palette::kCrystal);
		}
	}
}

// Algo que se coge, hecho con líneas: para el mapa y para verla a través de las paredes de la malla.
void addItemMark(Scene& scene, const Vec3& center, ItemKind kind, double time, double strength = 1) {
	const Rgba& paint = palette::kItems[static_cast<int>(kind)];
	const Color3 color = scale({paint.r, paint.g, paint.b}, strength);
	const Vec3 base = center + Vec3{0, 0.03 * std::sin(time * 2), 0};
	if (kind == ItemKind::Ammo) {
		scene.addCube(base, 0.09, time, color, 4);
		scene.addCube(base, 0.045, time, color, 3);
		return;
	}
	if (kind == ItemKind::Barrel) { // el cuerpo, con sus aros, y las tapas
		for (const double y : {-0.17, -0.06, 0.06, 0.17}) {
			scene.addRing(center + Vec3{0, y, 0}, {0.12, 0, 0}, {0, 0, 0.12}, color, 3);
		}
		for (const double x : {-0.12, 0.12}) {
			scene.addLine(center + Vec3{x, -0.17, 0}, center + Vec3{x, 0.17, 0}, color, 3);
			scene.addLine(center + Vec3{0, -0.17, x}, center + Vec3{0, 0.17, x}, color, 3);
		}
		return;
	}
	if (kind == ItemKind::Friend) { // la cabeza, los hombros y las piernas
		scene.addRing(base + Vec3{0, 0.13, 0}, {std::cos(time) * 0.06, 0, std::sin(time) * 0.06}, {0, 0.06, 0}, color, 4);
		for (const double x : {-0.09, 0.09}) {
			const Vec3 out = {x * std::cos(time), 0, x * std::sin(time)};
			scene.addLine(base + Vec3{0, 0.05, 0}, base + out + Vec3{0, -0.02, 0}, color, 5);
			scene.addLine(base + Vec3{0, -0.06, 0}, base + out * 0.6 + Vec3{0, -0.18, 0}, color, 5);
		}
		scene.addLine(base + Vec3{0, 0.05, 0}, base + Vec3{0, -0.06, 0}, color, 5);
		return;
	}
	if (kind == ItemKind::Survivor) { // con los brazos en alto
		scene.addRing(base + Vec3{0, 0.09, 0}, {std::cos(time) * 0.06, 0, std::sin(time) * 0.06}, {0, 0.06, 0}, color, 4);
		for (const double x : {-0.1, 0.1}) {
			const Vec3 out = {x * std::cos(time), 0, x * std::sin(time)};
			scene.addLine(base + Vec3{0, 0.02, 0}, base + out + Vec3{0, 0.17, 0}, color, 5);
			scene.addLine(base + Vec3{0, -0.08, 0}, base + out * 0.6 + Vec3{0, -0.2, 0}, color, 5);
		}
		scene.addLine(base + Vec3{0, 0.03, 0}, base + Vec3{0, -0.08, 0}, color, 5);
		return;
	}
	if (kind == ItemKind::Bystander) { // agachada, con los brazos por encima de las rodillas
		const Vec3 front = {std::cos(time), 0, std::sin(time)};
		scene.addRing(base + Vec3{0, 0.02, 0}, front * 0.06, {0, 0.06, 0}, color, 4);
		const Vec3 body[] = {base + Vec3{0, -0.04, 0}, base + front * -0.05 + Vec3{0, -0.2, 0}, base + front * 0.1 + Vec3{0, -0.09, 0}, base + front * 0.08 + Vec3{0, -0.21, 0}};
		for (std::size_t i = 1; i < std::size(body); ++i) {
			scene.addLine(body[i - 1], body[i], color, 5);
		}
		scene.addLine(body[0], body[2], color, 5);
		return;
	}
	if (kind == ItemKind::Camera) { // en el techo, con lo que ve desde ahí
		const Vec3 top = center + Vec3{0, 0.36, 0};
		scene.addCube(top, 0.07, time, color, 4);
		for (int corner = 0; corner < 4; ++corner) {
			const double angle = std::numbers::pi / 2 * corner + time;
			const double next = angle + std::numbers::pi / 2;
			const Vec3 foot = {0.2 * std::cos(angle), -0.5, 0.2 * std::sin(angle)};
			scene.addLine(top, top + foot, color, 2);
			scene.addLine(top + foot, top + Vec3{0.2 * std::cos(next), -0.5, 0.2 * std::sin(next)}, color, 2);
		}
		return;
	}
	if (kind == ItemKind::Cable) { // cuelga del techo, torcido, y le salta un rayo
		const Vec3 turn = {std::cos(time), 0, std::sin(time)};
		const Vec3 bends[] = {{0, 0.45, 0}, turn * 0.05 + Vec3{0, 0.27, 0}, turn * -0.03 + Vec3{0, 0.1, 0}};
		scene.addLine(center + bends[0], center + bends[1], color, 5);
		scene.addLine(center + bends[1], center + bends[2], color, 5);
		const Vec3 bolt[] = {bends[2], turn * 0.07 + Vec3{0, 0.02, 0}, turn * -0.05 + Vec3{0, -0.06, 0}, turn * 0.04 + Vec3{0, -0.2, 0}};
		for (std::size_t i = 1; i < std::size(bolt); ++i) {
			scene.addLine(center + bolt[i - 1], center + bolt[i], scale(palette::kArc, strength), 3);
		}
		return;
	}
	if (kind == ItemKind::Fountain) { // el pilón, el pie y el agua que cae a los lados
		scene.addRing(center + Vec3{0, -0.05, 0}, {0.15, 0, 0}, {0, 0, 0.15}, color, 4);
		scene.addLine(center + Vec3{0, 0.1, 0}, center + Vec3{0, -0.2, 0}, color, 5);
		for (int jet = 0; jet < 4; ++jet) {
			const double angle = std::numbers::pi / 2 * jet + time;
			for (int drop = 0; drop < 3; ++drop) {
				const double age = std::fmod(0.9 * time + drop / 3.0, 1.0);
				const Vec3 fall = {0.12 * age * std::cos(angle), 0.1 + 0.1 * age - 0.25 * age * age, 0.12 * age * std::sin(angle)};
				scene.addPoint(center + fall, color, 0.02);
			}
		}
		return;
	}
	if (kind == ItemKind::Idol) {
		scene.addRing(base + Vec3{0, 0.12, 0}, {0.07, 0, 0}, {0, 0.07, 0}, color, 4);
		scene.addRing(base + Vec3{0, 0.12, 0}, {0, 0, 0.07}, {0, 0.07, 0}, color, 4);
		scene.addCube(base + Vec3{0, -0.06, 0}, 0.08, time, color, 4);
		return;
	}
	const Vec3 side = {std::cos(time), 0, std::sin(time)};
	const Vec3 up = {0, 1, 0};
	// Una línea quebrada, en un plano que gira.
	const auto trace = [&](std::initializer_list<std::array<double, 2>> points, const Color3& ink) {
		for (const std::array<double, 2>* point = points.begin() + 1; point != points.end(); ++point) {
			scene.addLine(base + side * point[-1][0] + up * point[-1][1], base + side * point[0][0] + up * point[0][1], ink, 3);
		}
	};
	if (kind == ItemKind::Invisibility) { // una esfera: tres aros
		const Vec3 across = {-side[2], 0, side[0]};
		scene.addRing(base, side * 0.13, up * 0.13, color, 3);
		scene.addRing(base, across * 0.13, up * 0.13, color, 3);
		scene.addRing(base, side * 0.13, across * 0.13, color, 3);
		return;
	}
	if (kind == ItemKind::NightVision) { // unas gafas
		for (const double x : {-0.09, 0.09}) {
			scene.addRing(base + side * x, side * 0.07, up * 0.07, color, 4);
		}
		scene.addLine(base - side * 0.02, base + side * 0.02, color, 4);
		return;
	}
	if (kind == ItemKind::Plan) { // una hoja con un camino pintado
		trace({{-0.13, -0.1}, {0.13, -0.1}, {0.13, 0.1}, {-0.13, 0.1}, {-0.13, -0.1}}, color);
		trace({{-0.08, -0.05}, {-0.08, 0.03}, {0.02, 0.03}, {0.02, -0.04}, {0.08, -0.04}}, palette::kHint);
		return;
	}
	if (kind == ItemKind::Medikit) { // un maletín con su asa y su cruz
		trace({{-0.12, -0.09}, {0.12, -0.09}, {0.12, 0.07}, {-0.12, 0.07}, {-0.12, -0.09}}, color);
		trace({{-0.04, 0.07}, {-0.04, 0.11}, {0.04, 0.11}, {0.04, 0.07}}, color);
		trace({{0, -0.06}, {0, 0.04}}, palette::kCross);
		trace({{-0.05, -0.01}, {0.05, -0.01}}, palette::kCross);
		return;
	}
	if (kind == ItemKind::Mask) { // la cara, los dos cristales, el filtro y las correas
		trace({{0, 0.13}, {-0.08, 0.11}, {-0.12, 0.04}, {-0.1, -0.04}, {-0.05, -0.1}, {0.05, -0.1}, {0.1, -0.04}, {0.12, 0.04}, {0.08, 0.11}, {0, 0.13}}, color);
		for (const double x : {-0.052, 0.052}) {
			scene.addRing(base + side * x + up * 0.035, side * 0.036, up * 0.036, color, 4);
		}
		scene.addRing(base + up * -0.1, side * 0.045, up * 0.045, color, 4);
		trace({{-0.12, 0.06}, {-0.17, 0.08}}, color);
		trace({{0.12, 0.06}, {0.17, 0.08}}, color);
		return;
	}
	if (kind == ItemKind::Heart) {
		trace({{0, -0.12}, {-0.12, 0.01}, {-0.12, 0.07}, {-0.07, 0.11}, {-0.02, 0.09}, {0, 0.06}, {0.02, 0.09}, {0.07, 0.11}, {0.12, 0.07}, {0.12, 0.01}, {0, -0.12}}, color);
		return;
	}
	if (kind == ItemKind::Armor) { // un peto, con sus hombreras
		trace({{-0.05, 0.1}, {-0.15, 0.1}, {-0.15, 0.03}, {-0.09, 0.02}, {-0.07, -0.12}, {0.07, -0.12}, {0.09, 0.02}, {0.15, 0.03}, {0.15, 0.1}, {0.05, 0.1}, {0, 0.05}, {-0.05, 0.1}}, color);
		return;
	}
	if (kind == ItemKind::Suit) { // el casco, los brazos y las piernas
		scene.addRing(base + up * 0.14, side * 0.055, up * 0.055, color, 3);
		trace({{-0.06, 0.08}, {-0.13, -0.05}, {-0.08, -0.06}, {-0.06, -0.01}, {-0.07, -0.2}, {-0.01, -0.2}, {0, -0.08}, {0.01, -0.2}, {0.07, -0.2}, {0.06, -0.01}, {0.08, -0.06}, {0.13, -0.05}, {0.06, 0.08}, {-0.06, 0.08}}, color);
		return;
	}
	if (kind == ItemKind::Strength) { // una esfera con un rayo dentro
		scene.addRing(base, side * 0.13, up * 0.13, color, 3);
		scene.addRing(base, side * 0.13, Vec3{-side[2], 0, side[0]} * 0.13, color, 3);
		trace({{0.03, 0.09}, {-0.04, 0}, {0.03, 0}, {-0.03, -0.09}}, palette::kHint);
		return;
	}
	if (kind == ItemKind::Axe) { // el mango y la hoja, con su filo
		trace({{0.1, -0.18}, {-0.04, 0.15}}, color);
		trace({{0, 0.13}, {-0.12, 0.13}, {-0.17, 0.02}, {-0.12, -0.05}, {0.04, 0.05}}, color);
		trace({{0, 0.13}, {0.04, 0.05}}, color);
		return;
	}
	if (kind == ItemKind::Bottles) { // dos, una un poco más arriba que la otra
		for (const std::array<double, 2>& place : {std::array{-0.07, 0.02}, std::array{0.07, -0.02}}) {
			const auto [x, y] = place;
			trace({{x - 0.05, y - 0.13}, {x + 0.05, y - 0.13}, {x + 0.05, y + 0.02}, {x + 0.018, y + 0.07}, {x + 0.018, y + 0.14}, {x - 0.018, y + 0.14}, {x - 0.018, y + 0.07}, {x - 0.05, y + 0.02}, {x - 0.05, y - 0.13}}, color);
		}
		return;
	}
	if (kind == ItemKind::Grenades) { // la bola, el cuello, la palanca y la anilla
		trace({{-0.05, -0.13}, {0.05, -0.13}, {0.1, -0.07}, {0.1, 0.01}, {0.04, 0.07}, {0.04, 0.11}, {-0.04, 0.11}, {-0.04, 0.07}, {-0.1, 0.01}, {-0.1, -0.07}, {-0.05, -0.13}}, color);
		trace({{0.04, 0.12}, {0.1, 0.09}, {0.13, 0}}, color);
		scene.addRing(base + side * -0.09 + up * 0.12, side * 0.035, up * 0.035, color, 3);
		return;
	}
	if (kind == ItemKind::SmokeBombs) { // un bote con dos franjas, y el tapón
		trace({{-0.07, -0.14}, {0.07, -0.14}, {0.07, 0.08}, {-0.07, 0.08}, {-0.07, -0.14}}, color);
		trace({{-0.07, -0.06}, {0.07, -0.06}}, color);
		trace({{-0.07, 0}, {0.07, 0}}, color);
		trace({{-0.03, 0.08}, {-0.03, 0.13}, {0.03, 0.13}, {0.1, 0.05}}, color);
		return;
	}
	const auto at = [&](double x, double y) { return base + side * x + Vec3{0, y, 0}; };
	if (kind == ItemKind::Plasma || kind == ItemKind::Launcher) { // un cuerpo grueso; el del cohete, con la boca abierta
		const double tip = kind == ItemKind::Launcher ? 0.26 : 0.2;
		trace({{-0.2, 0}, {-0.2, 0.09}, {tip, 0.09}, {tip, 0}, {-0.2, 0}}, color);
		scene.addLine(at(-0.05, 0), at(-0.08, -0.1), color, 7); // la empuñadura
		if (kind == ItemKind::Launcher) {
			trace({{tip, 0.09}, {tip + 0.05, 0.12}, {tip + 0.05, -0.03}, {tip, 0}}, color);
		} else {
			for (const double x : {-0.1, 0.0, 0.1}) { // las bobinas
				scene.addLine(at(x, 0.01), at(x, 0.08), palette::kPlasma, 4);
			}
		}
		return;
	}
	if (kind == ItemKind::Knife) { // la hoja, la guarda y el mango
		trace({{0.04, 0.03}, {0.2, 0.03}, {0.27, -0.01}, {0.04, -0.02}, {0.04, 0.03}}, color);
		trace({{0.04, 0.06}, {0.04, -0.05}}, color);
		scene.addLine(at(0.03, 0.005), at(-0.12, 0.005), color, 8);
		return;
	}
	if (kind == ItemKind::Pistols) { // una mirando a cada lado
		for (const double way : {-1.0, 1.0}) {
			const double height = 0.05 - 0.05 * way;
			scene.addLine(at(-0.06 * way, height), at(0.17 * way, height), color, 7);
			scene.addLine(at(-0.03 * way, height - 0.01), at(-0.06 * way, height - 0.13), color, 9);
		}
		return;
	}
	const bool isLong = kind == ItemKind::Shotgun || kind == ItemKind::DoubleShotgun || kind == ItemKind::Rifle;
	const double tip = kind == ItemKind::Rifle ? 0.34 : isLong ? 0.28 : 0.15;
	const double back = isLong ? -0.12 : -0.1;
	scene.addLine(at(back, 0.05), at(tip, 0.05), color, 7); // el cañón
	if (kind == ItemKind::Rifle) { // la mira
		scene.addLine(at(-0.08, 0.11), at(0.1, 0.11), color, 8);
		scene.addLine(at(-0.03, 0.11), at(-0.03, 0.05), color, 4);
		scene.addLine(at(0.06, 0.11), at(0.06, 0.05), color, 4);
	}
	if (isLong) {
		scene.addLine(at(0.02, 0.01), at(kind == ItemKind::DoubleShotgun ? tip : 0.2, 0.01), color, kind == ItemKind::DoubleShotgun ? 7 : 6); // la corredera, o el otro cañón
		scene.addLine(at(back, 0.04), at(-0.28, -0.05), color, 9); // la culata
	} else {
		scene.addLine(at(-0.07, 0.04), at(-0.1, -0.11), color, 9); // la empuñadura
		scene.addLine(at(-0.03, -0.01), at(0.01, 0.04), color, 4);
	}
}

// Por el suelo, las que nadie ha cogido.
void addItems(Scene& scene, const Session& session, WallView view, double time) {
	for (const Item& item : session.items()) {
		if (session.hasTaken(item) || item.kind == ItemKind::Friend || item.kind == ItemKind::Fountain) { // el amigo es una figura más, y la fuente, un objeto
			continue;
		}
		if (item.kind == ItemKind::Idol) {
			// Sobre un suelo elevado, el pedestal se hunde la mitad de lo que sube: si no, la corona daría en el techo.
			addIdol(scene, item.position - Vec3{0, session.layout().raiseOf(item.cell) / 2, 0}, lightAt(scene, session, item.cell, item.position));
		} else if (view == WallView::Mesh) {
			addItemMark(scene, item.position, item.kind, time);
		} else {
			scene.figures.push_back({
				.kind = FigureKind::Item,
				.variant = static_cast<int>(item.kind),
				.isFloating = !session.hasGravity(),
				.stance = {.position = item.position},
				.light = std::max(brightnessAt(session, item.cell), isPower(item.kind) || item.kind == ItemKind::Heart ? 1 : 0.25), // a oscuras se adivina; un poder brilla
				.age = 0,
			});
		}
	}
}

// Una explosión alumbra todo alrededor.
void addBlastLight(Scene& scene, const Vec3& position, double seconds) {
	const double closeness = std::max(0.0, 1 - length(position - scene.camera.eye) / kBlastLightRange);
	scene.flash = std::max(scene.flash, 1.6 * closeness * (1 - seconds / kBlastLight));
}

// Los barriles, y las explosiones de los que revientan.
void addBarrels(Scene& scene, const Session& session) {
	for (const Barrel& barrel : session.barrels()) {
		const bool isGone = barrel.state == Barrel::State::Gone;
		if (isGone && barrel.seconds > kBlastSeconds) {
			continue;
		}
		const Vec3 center = centerOf(session.maze().cellOf(barrel.cell));
		scene.figures.push_back({
			.kind = FigureKind::Barrel,
			.isFloating = !session.hasGravity(),
			.stance = {.position = isGone ? center : barrel.position}, // la explosión llena el pasillo: en la esquina, la cortaría la pared
			.isInPain = barrel.state == Barrel::State::Burning,
			.light = isGone ? 1 : std::max(brightnessAt(session, barrel.cell), 0.25),
			.age = isGone ? barrel.seconds : -1,
		});
		if (isGone) {
			addBlastLight(scene, center, barrel.seconds);
		}
	}
}

// La luz roja de un vigilante. Cuando persigue, late más deprisa.
Scene::GuardLight lightOf(const Guard& guard, const Vec3& position, double time) {
	const double beat = 0.5 + 0.5 * std::sin(time * (guard.isChasing() ? 14 : 3));
	return {position, guard.isChasing() ? 1.3 + 0.5 * beat : 0.8 + 0.2 * beat};
}

// Un vigilante de lejos, en el mapa o a través de las paredes de la malla: un núcleo rojo con dos aros que giran.
void addGuardMark(Scene& scene, const Guard& guard, const Vec3& position, double time) {
	const bool isChasing = guard.isChasing();
	const double angle = time * (isChasing ? 7 : 1.6);
	const double beat = 0.5 + 0.5 * std::sin(time * (isChasing ? 14 : 3));
	scene.addGem(position, 0.1 + 0.03 * beat, angle, palette::kGuard);
	const double radius = isChasing ? 0.24 : 0.2;
	const Vec3 side = {radius * std::cos(angle), 0, radius * std::sin(angle)};
	const Vec3 across = {-radius * std::sin(angle), 0, radius * std::cos(angle)};
	const Vec3 up = {0, radius, 0};
	scene.addRing(position, side, up, palette::kGuard, 3);
	scene.addRing(position, across, (side + up) * std::sqrt(0.5), palette::kGuard, 2);
}

// La luz que hay en un punto: entre dos celdas que se comunican cambia poco a poco, como en las paredes.
double roomLightAt(const Session& session, const Vec3& point) {
	const Maze& maze = session.layout();
	const int cell = maze.indexAt(point);
	const Vec3 aside = maze.unbent(point) - centerOf(maze.cellOf(cell));
	int direction = East;
	for (int other = 0; other < kDirectionCount; ++other) {
		if (aside[axisOf(other)] * signOf(other) > aside[axisOf(direction)] * signOf(direction)) {
			direction = other; // el lado del que está más cerca
		}
	}
	const double here = brightnessAt(session, cell);
	if (!maze.hasLink(cell, direction)) {
		return here;
	}
	const double share = std::clamp(aside[axisOf(direction)] * signOf(direction), 0.0, 0.5);
	return here + (brightnessAt(session, maze.neighborOf(cell, direction)) - here) * share;
}

// Una flecha en el suelo, junto a un explorador que señala. Es del color de la pista, porque dice lo mismo.
void addPointer(Scene& scene, const Vec3& from, const Vec3& way, double time) {
	// Si apunta hacia arriba o hacia abajo, la punta se abre hacia los lados de quien mira.
	const Vec3 sight = way[1] == 0 ? way : Vec3{from[0] - scene.camera.eye[0], 0, from[2] - scene.camera.eye[2]};
	const Vec3 side = Vec3{sight[2], 0, -sight[0]} * (1 / std::max(length(sight), 0.001));
	const Vec3 base = from + way * (0.04 * std::sin(time * 4));
	const Vec3 tip = base + way * 0.5;
	scene.addLine(base + way * 0.1, tip, palette::kHint, 5);
	for (const double wing : {-0.13, 0.13}) {
		scene.addLine(tip, tip - way * 0.17 + side * wing, palette::kHint, 5);
	}
}

// Unas telas en los rincones del techo de una celda: avisan de que ahí hay un nido.
void addWebs(Scene& scene, const Session& session, int cell) {
	const Vec3 center = centerOf(session.layout().cellOf(cell));
	if (isFar(scene, center, kWebRange)) {
		return;
	}
	const Color3 color = scale(palette::kWeb, std::max(roomLightAt(session, center), 0.15));
	for (const double x : {-1.0, 1.0}) {
		for (const double z : {-1.0, 1.0}) {
			const Vec3 corner = session.layout().bent(center + Vec3{0.48 * x, session.layout().ceilingOf(cell) - 0.52, 0.48 * z});
			const Vec3 rays[] = {{-0.4 * x, 0, 0}, {-0.26 * x, -0.12, -0.12 * z}, {0, -0.4, 0}, {-0.12 * x, -0.12, -0.26 * z}, {0, 0, -0.4 * z}};
			for (std::size_t i = 0; i < std::size(rays); ++i) {
				scene.addLine(corner, corner + rays[i], color, 1.2);
				for (const double turn : {0.4, 0.7, 0.95}) {
					scene.addLine(corner + rays[i] * turn, corner + rays[(i + 1) % std::size(rays)] * turn, color, 1);
				}
			}
		}
	}
}

// Los lanzaclavos: una placa en la pared, con agujeros que se ponen al rojo antes de disparar, y los clavos que vuelan.
void addTraps(Scene& scene, const Session& session, double blend) {
	constexpr double kSides[] = {-0.24, -0.12, 0, 0.12, 0.24}; // a qué lado del centro va cada clavo, y a qué altura
	constexpr double kHeights[] = {0.06, -0.12, 0.12, -0.04, 0.1};
	const auto placeNail = [&](const Vec3& from, int direction, double ahead, std::size_t nail) {
		Vec3 place = from + Vec3{0, kHeights[nail], 0};
		place[axisOf(direction)] += ahead * signOf(direction);
		place[2 - axisOf(direction)] += kSides[nail];
		return place;
	};
	const auto sizeAlong = [](int direction, double along, double aside, double height) {
		return axisOf(direction) == 0 ? Vec3{along, height, aside} : Vec3{aside, height, along};
	};
	for (const Trap& trap : session.traps()) {
		Vec3 wall = centerOf(session.layout().cellOf(trap.cell));
		wall[axisOf(trap.direction)] -= 0.5 * signOf(trap.direction);
		if (isFar(scene, wall, kTrapRange)) {
			continue;
		}
		const double light = lightAt(scene, session, trap.cell, wall);
		const double heat = trap.isGlowing() ? 1 - 0.6 * trap.wait / kTrapWarning : 0;
		// Un marco oscuro y, encima, la placa, que al calentarse también se enrojece.
		const Color3 cold = scale(palette::kTrapPlate, light);
		const Color3 hot = scale(palette::kTrapGlow, 0.3 * heat);
		Vec3 plate = wall;
		plate[axisOf(trap.direction)] += 0.008 * signOf(trap.direction);
		scene.addBlock(plate, sizeAlong(trap.direction, 0.008, 0.33, 0.21), scale(palette::kTrapPlate, 0.45 * light));
		plate[axisOf(trap.direction)] += 0.008 * signOf(trap.direction);
		scene.addBlock(plate, sizeAlong(trap.direction, 0.008, 0.3, 0.18), {cold[0] + hot[0], cold[1] + hot[1], cold[2] + hot[2]});
		for (std::size_t nail = 0; nail < std::size(kSides); ++nail) {
			const Color3 hole = heat > 0 ? scale(palette::kTrapGlow, heat) : scale(palette::kTrapPlate, 0.15 * light);
			scene.addBlock(placeNail(wall, trap.direction, 0.026, nail), sizeAlong(trap.direction, 0.004, 0.032, 0.032), hole);
		}
		if (heat > 0) {
			scene.guardLights.push_back({wall, 0.5 * heat});
		}
	}
	for (const Volley& volley : session.volleys()) {
		if (volley.stuckAge > kStuckSeconds) {
			continue;
		}
		const double reach = volley.previous + (volley.reach - volley.previous) * blend;
		for (std::size_t nail = 0; nail < std::size(kSides); ++nail) {
			const double behind = 0.05 + (volley.isFlying() ? 0.05 * static_cast<double>(nail * 2 % 5) : 0); // no van todos a la par
			const Vec3 place = placeNail(volley.from, volley.direction, std::max(0.06, reach - behind), nail);
			const double light = std::max(0.35, lightAt(scene, session, session.layout().indexAt(place), place));
			scene.addBlock(place, sizeAlong(volley.direction, 0.055, 0.009, 0.009), scale(palette::kNail, light));
		}
	}
}

// Las bolas de fuego y lo que lanza el jugador. Alumbran a su alrededor mientras vuelan y, al reventar, se apagan; un cohete explota.
void addMissiles(Scene& scene, const Session& session, double blend) {
	int blueLights = 0;
	for (const Missile& missile : session.missiles()) {
		const bool isPlasma = missile.kind == MissileKind::Plasma;
		const bool isExplosive = missile.kind == MissileKind::Rocket || missile.kind == MissileKind::Grenade;
		const bool isDull = missile.kind == MissileKind::Bottle || missile.kind == MissileKind::Knife || missile.isLobbed(); // no alumbra
		if ((missile.kind == MissileKind::Knife || missile.kind == MissileKind::SmokeBomb) && !missile.isFlying()) {
			continue; // uno ya está en el suelo, con las demás cosas; de la otra queda el humo
		}
		Vec3 position = missile.previous + (missile.position - missile.previous) * blend;
		if (isExplosive && !missile.isFlying()) {
			// La explosión llena el pasillo: junto a una pared, la cortaría. De cerca no se aparta tanto, que se vería a un lado.
			const double share = 0.6 * std::min(length(position - scene.camera.eye) / 2, 1.0);
			position = position + (centerOf(session.maze().cellOf(session.walls().indexAt(position))) - position) * share;
			scene.figures.push_back({.kind = FigureKind::Barrel, .variant = 1, .isFloating = true, .stance = {.position = position}, .age = missile.burstAge});
			addBlastLight(scene, position, missile.burstAge);
			continue;
		}
		if (!missile.thrower && missile.isFlying()) {
			// Sale del arma, que está más abajo que los ojos, y enseguida se pone en su línea. Recién salido taparía todo.
			const double way = length(position - scene.camera.eye);
			if (way < kMuzzle) {
				continue;
			}
			position = position - basisOf(scene.camera.look).up * (0.16 * std::max(0.0, 1 - missile.age / 0.3));
		}
		scene.figures.push_back({
			.kind = FigureKind::Missile,
			.variant = static_cast<int>(missile.kind),
			.isFloating = true,
			.stance = {.position = position, .yaw = std::atan2(missile.direction[0], -missile.direction[2]), .walked = missile.rolled},
			.light = isDull ? std::max(brightnessAt(session, session.walls().indexAt(position)), 0.25) : 1,
			.age = missile.burstAge,
		});
		if (isDull) {
			continue;
		}
		const double strength = 1.2 * (1 - std::max(0.0, missile.burstAge) / kBurstSeconds);
		if (!isPlasma) {
			scene.guardLights.push_back({position, strength});
		} else if (++blueLights <= 2) { // las más lejanas; todas juntas dejarían sin luz a los demás
			scene.guardLights.push_back({position, -strength});
		}
	}
}

// Las arañas pequeñas. Las que lleva encima el jugador le andan por delante de los ojos.
void addSpiderlings(Scene& scene, const Session& session, double blend, double time) {
	for (std::size_t i = 0; i < session.spiderlings().size(); ++i) {
		const Spiderling& spiderling = session.spiderlings()[i];
		if (!session.isInSight(spiderling)) {
			continue;
		}
		const auto number = static_cast<double>(i);
		Stance stance = spiderling.stanceAt(blend);
		if (spiderling.isClinging()) {
			// Cada una da vueltas por su esquina de la pantalla.
			const double angle = time * 1.3 + 2 * number;
			stance.position = {(i % 2 == 0 ? -0.95 : 0.95) + 0.22 * std::sin(angle), (i % 4 < 2 ? -0.45 : 0.4) + 0.2 * std::cos(1.3 * angle), 0};
			stance.yaw = 0.5 * std::sin(angle + 1);
			stance.walked = time * 1.2 + number;
			stance.stride = 1;
		}
		scene.figures.push_back({
			.kind = FigureKind::Spiderling,
			.isFloating = !session.hasGravity(),
			.stance = stance,
			.light = std::max(roomLightAt(session, spiderling.position()), spiderling.isClinging() ? 0.35 : 0.0),
			.isOnFace = spiderling.isClinging(),
			.age = spiderling.isAlive() ? -1 : spiderling.secondsDead(),
		});
	}
}

// Sin gravedad, cuelgan de un hilo del techo de su celda.
void addThreads(Scene& scene, const Session& session, double blend) {
	const auto addThread = [&](const Vec3& position) {
		const int cell = session.layout().indexAt(position);
		if (!session.layout().hasLink(cell, Up)) {
			const Vec3 ceiling = {position[0], std::ceil(position[1]), position[2]};
			scene.addLine(position, ceiling, scale(palette::kWeb, std::max(roomLightAt(session, position), 0.15)), 1);
		}
	};
	for (std::size_t i = 0; i < session.guards().size(); ++i) {
		if (session.isSpider(i) && session.guards()[i].isAlive()) {
			addThread(session.guards()[i].stanceAt(blend).position);
		}
	}
	for (const Spiderling& spiderling : session.spiderlings()) {
		if (spiderling.isAlive() && !spiderling.isClinging()) {
			addThread(spiderling.stanceAt(blend).position);
		}
	}
}

// Donde han dado las balas y el arma que lleva en la mano, que se mece al andar y sube al sacarla.
void addShooting(Scene& scene, const Session& session) {
	for (const Impact& impact : session.impacts()) {
		if (impact.age < 0) {
			continue; // aún no ha salido
		}
		scene.figures.push_back({
			.kind = FigureKind::Impact,
			.variant = impact.isBlood ? 1 : 0,
			.isFloating = true,
			.stance = {.position = impact.position},
			.light = 1,
			.age = impact.age,
		});
	}
	const std::optional<Weapon> weapon = session.weapon();
	if (!weapon) {
		return;
	}
	if (session.isFlashing()) {
		scene.flash = std::max(scene.flash, 1 - session.secondsSinceShot() / kFlashSeconds);
	}
	const double sway = 5 * session.walked();
	const double lower = std::max(0.0, 1 - session.secondsSinceDraw() / kDrawSeconds);
	scene.figures.push_back({
		.kind = FigureKind::Held,
		.variant = static_cast<int>(*weapon),
		.stance = {.position = {0.035 * std::sin(sway), -0.03 * std::abs(std::cos(sway)) - 0.8 * lower, 0}},
		.isLeftHand = !session.player(session.watched()).isLeftNext,
		.light = session.isFlashing() ? 1 : std::max(roomLightAt(session, session.position()), 0.12), // el fogonazo se ve igual a oscuras
		.opacity = session.hasPower(Power::Invisibility) ? 0.35 : 1,
		.isOnFace = true,
		.age = session.secondsSinceShot(),
	});
}

// Una linterna que no es la de quien mira: alumbra esas celdas, que son las que tiene delante, y a quien la tiene de cara lo deslumbra.
void addBeam(Scene& scene, const Session& session, const std::vector<int>& cells, const Vec3& position, const Look& look) {
	if (cells.empty()) {
		return;
	}
	const Maze& maze = session.layout();
	Vec3 low = centerOf(maze.cellOf(cells.front()));
	Vec3 high = low;
	for (const int cell : cells) {
		const Vec3 center = centerOf(maze.cellOf(cell));
		for (int axis = 0; axis < 3; ++axis) {
			low[axis] = std::min(low[axis], center[axis] - 0.5);
			high[axis] = std::max(high[axis], center[axis] + 0.5);
		}
	}
	const Basis basis = basisOf(look);
	const Vec3 lamp = position + basis.forward * 0.18 + basis.right * 0.1 + Vec3{0, 0.05, 0};
	scene.beams.push_back({lamp, basis.forward, 0.9, low, high});
	const Vec3 way = scene.camera.eye - lamp;
	if (const double facing = dot(way, basis.forward) / std::max(length(way), 1e-4); facing > 0) {
		scene.addPoint(lamp, scale(palette::kFlashlight, 1 + 2 * std::pow(facing, 12)), 0.02 + 0.04 * std::pow(facing, 12));
	}
}

// Los ojos de quien ve a oscuras brillan donde no hay luz. También los de un espectro, que por lo demás no se ve.
void addNightEyes(Scene& scene, const Session& session, const Guard& guard, const Stance& stance) {
	struct Face {
		double height; // la de los ojos, contada desde el medio de la celda
		double gap;	   // lo que se separan del centro
	};
	constexpr Face kFaces[] = {{0.12, 0.05}, {-0.18, 0.05}, {0.08, 0.04}, {0.2, 0.04}, {0.22, 0.05}, {0.13, 0}, {0.02, 0.1}, {0.24, 0.05}, {0.12, 0.03}}; // en el orden de GuardKind
	static_assert(std::size(kFaces) == kGuardKindCount);
	const Basis basis = basisOf({stance.yaw, 0});
	const double glow = 1 - 1.4 * roomLightAt(session, stance.position);
	if (guard.eyes() != Eyes::Night || !guard.isAlive() || glow <= 0 || dot(scene.camera.eye - stance.position, basis.forward) <= 0) {
		return;
	}
	const Face& face = kFaces[static_cast<int>(guard.kind())];
	for (const double side : {-1.0, 1.0}) {
		scene.addPoint(stance.position + basis.forward * 0.2 + basis.right * (side * face.gap) + Vec3{0, face.height, 0}, scale(palette::kNightEyes, 1.5 * glow), 0.02);
	}
}

void addFigures(Scene& scene, const Session& session, double blend, double time) {
	constexpr FigureKind kGuards[] = {FigureKind::Guard, FigureKind::Spider, FigureKind::Shooter, FigureKind::Hunter, FigureKind::Boss, FigureKind::Wraith, FigureKind::Flyer, FigureKind::Pursuer, FigureKind::Zombie}; // en el orden de GuardKind
	static_assert(std::size(kGuards) == kGuardKindCount);
	for (std::size_t i = 0; i < session.guards().size(); ++i) {
		const Guard& guard = session.guards()[i];
		if (!session.isInSight(guard)) {
			continue;
		}
		const double fading = session.isHorde() && !guard.isAlive() ? std::min(1.0, kHordeCorpseSeconds - guard.secondsDead()) : 1;
		const Stance stance = guard.stanceAt(blend);
		const bool isReflected = guard.isUnseen() && scene.hasReflections;
		const bool isThrower = guard.kind() == GuardKind::Shooter || guard.kind() == GuardKind::Boss || guard.kind() == GuardKind::Flyer;
		(isReflected ? scene.reflectedFigures : scene.figures).push_back({
			.kind = kGuards[static_cast<int>(guard.kind())],
			.variant = static_cast<int>(i),
			.isFloating = !session.hasGravity(),
			.stance = stance,
			// Se queda un momento quieto al ver al jugador; un tirador, un jefe o un volador se encienden al apuntar.
			.isGesturing = guard.isStriking() || (isThrower ? guard.isAiming() : guard.isChasing() && stance.stride < 0.5),
			.isInPain = guard.isInPain(),
			.isBurst = guard.kind() == GuardKind::Zombie && !guard.isAlive() && !guard.isDown(),
			.light = roomLightAt(session, stance.position),
			.opacity = guard.isUnseen() && !isReflected ? 0.25 : fading,
			.age = !guard.isAlive() ? guard.secondsDead() : guard.secondsLeftToStand() > 0 ? guard.secondsLeftToStand() : -1,
		});
		if (guard.isAlive() && guard.kind() != GuardKind::Zombie && (isReflected || !guard.isUnseen())) { // un zombi no lleva luz
			(isReflected ? scene.reflectedLights : scene.guardLights).push_back(lightOf(guard, stance.position, time));
		}
		addBeam(scene, session, session.listBeam(guard), stance.position, {stance.yaw, 0});
		addNightEyes(scene, session, guard, stance);
	}
	if (const std::optional<Friend>& companion = session.companion()) {
		const Stance stance = companion->stanceAt(blend);
		scene.figures.push_back({
			.kind = FigureKind::Friend,
			.isFloating = !session.hasGravity(),
			.stance = stance,
			.isGesturing = companion->isAiming(),
			.isInPain = companion->secondsSinceShot() < 0.15,
			.light = std::max(roomLightAt(session, stance.position), 0.3), // lleva un farol, como los exploradores
		});
	}
	for (const Survivor& survivor : session.survivors()) {
		const Stance stance = survivor.stanceAt(blend);
		scene.figures.push_back({
			.kind = FigureKind::Survivor,
			.isFloating = !session.hasGravity(),
			.stance = stance,
			.isGesturing = survivor.isScared(),
			.light = std::max(roomLightAt(session, stance.position), 0.3), // llevan una luz en el casco
		});
	}
	for (const Bystander& person : session.bystanders()) {
		const Stance stance = person.stanceAt(blend);
		scene.figures.push_back({
			.kind = FigureKind::Bystander,
			.isFloating = !session.hasGravity(),
			.stance = stance,
			.isGesturing = person.isCrouched(),
			.light = std::max(roomLightAt(session, stance.position), 0.08), // casi no se la ve: está escondida
			.age = person.isAlive() ? -1 : person.secondsDead(),
		});
	}
	constexpr FigureKind kKinds[] = {FigureKind::Explorer, FigureKind::Robot, FigureKind::Critter}; // en el orden de CharacterKind
	static_assert(std::size(kKinds) == kCharacterKindCount);
	for (std::size_t i = 0; i < session.characters().size(); ++i) {
		const Character& character = session.characters()[i];
		if (isDeep(session.now().waters[character.cell()])) {
			continue; // se lo ha llevado el agua que sube
		}
		Stance stance = character.stanceAt(blend);
		const std::optional<Vec3>& pointing = character.pointing();
		if (pointing && (*pointing)[1] == 0) {
			stance.yaw = std::atan2((*pointing)[0], -(*pointing)[2]); // apunta con el arma hacia allí
		}
		scene.figures.push_back({
			.kind = kKinds[static_cast<int>(character.kind())],
			.variant = static_cast<int>(i / kCharacterKindCount) % kFigureVariants, // los de una clase, de colores distintos
			.isFloating = !session.hasGravity(),
			.stance = stance,
			.isGesturing = pointing.has_value() || (character.kind() == CharacterKind::Critter && character.isMeeting()),
			// El explorador lleva un farol: a oscuras se le ve algo.
			.light = std::max(roomLightAt(session, stance.position), character.kind() == CharacterKind::Explorer ? 0.3 : 0.0),
		});
		if (pointing) {
			const Vec3 offset = {0, (*pointing)[1] == 0 ? kGuideOffset[1] : 0, 0};
			addPointer(scene, session.maze().middleOf(character.cell()) + offset, *pointing, time);
		}
	}
}

// La linterna, mientras nadie la ha cogido: un tubo que gira, con su haz.
void addFlashlight(Scene& scene, const Vec3& center, double time) {
	const Vec3 side = {std::cos(time), 0, std::sin(time)};
	const Vec3 up = {0, 1, 0};
	const Vec3 across = {-side[2], 0, side[0]};
	const Vec3 base = center + up * (0.03 * std::sin(time * 2));
	const auto ring = [&](double x, double radius) { scene.addRing(base + side * x, up * radius, across * radius, palette::kFlashlight, 4); };
	ring(-0.16, 0.03);
	ring(0.04, 0.03);
	ring(0.1, 0.06);
	for (const double y : {-0.03, 0.03}) {
		scene.addLine(base + side * -0.16 + up * y, base + side * 0.04 + up * y, palette::kFlashlight, 5);
		scene.addLine(base + side * 0.04 + up * y, base + side * 0.1 + up * (2 * y), palette::kFlashlight, 5);
		scene.addLine(base + side * 0.13 + up * (2 * y), base + side * 0.24 + up * (3.4 * y), palette::kExit, 3);
	}
}

// Una escalera por paso vertical, pegada al borde de la trampilla y asomando por arriba.
void addLadders(Scene& scene, const Session& session, double range) {
	const Maze& maze = session.layout();
	for (int index = 0; index < maze.cellCount(); ++index) {
		if (!maze.hasLink(index, Up) || maze.hasLift(index) || maze.opensWide(index)) {
			continue;
		}
		const double height = session.walls().hasLink(index, Up) ? 1.12 : 0.98; // con la trampilla cerrada no asoma
		const Cell cell = maze.cellOf(index);
		const double x = cell[0] + 0.94;
		const double y = cell[1];
		const double left = cell[2] + 0.54;
		const double right = cell[2] + 0.82;
		if (isFar(scene, {x, y + 0.5, (left + right) / 2}, range)) {
			continue;
		}
		const auto colorAt = [&](double from) {
			return scale(palette::kLadder, lightAt(scene, session, index, {x, y + from, (left + right) / 2}));
		};
		for (const double z : {left, right}) {
			for (const double part : {0.0, 0.5}) {
				scene.addLine({x, y + height * part, z}, {x, y + height * (part + 0.5), z}, colorAt(height * (part + 0.25)), 3);
			}
		}
		for (double rung = 0.08; rung < height - 0.02; rung += 0.125) {
			scene.addLine({x, y + rung, left}, {x, y + rung, right}, colorAt(rung), 3);
		}
	}
}

// El canto de cada peldaño, para que se distingan unos de otros. De una rampa, solo dónde empieza y dónde acaba.
void addStairEdges(Scene& scene, const Session& session, double range) {
	const Maze& maze = session.layout();
	for (int index = 0; index < maze.cellCount() && !maze.stairs.empty(); ++index) {
		const int way = maze.stairAt(index);
		if (way < 0 || isFar(scene, centerOf(maze.cellOf(index)), range)) {
			continue;
		}
		Vec3 ahead = {0, 0, 0};
		ahead[axisOf(way)] = signOf(way);
		const Vec3 aside = Vec3{ahead[2], 0, ahead[0]} * 0.5;
		const Vec3 foot = centerOf(maze.cellOf(index)) - Vec3{0, 0.5, 0} - ahead * 0.5;
		for (const double along : {0.0, 1.0}) {
			if (maze.isRamp(index)) {
				const Vec3 middle = foot + ahead * along + Vec3{0, along + 0.004, 0};
				scene.addLine(middle - aside, middle + aside, scale(palette::kStair, 0.8 * lightAt(scene, session, index, middle)), 1.5);
			}
		}
		for (int step = 0; step < kStairSteps && !maze.isRamp(index); ++step) {
			const double high = (step + 1.0) / kStairSteps;
			const Vec3 middle = foot + ahead * ((step + 0.5) / kStairSteps - 0.004) + Vec3{0, high + 0.002, 0};
			scene.addLine(middle - aside, middle + aside, scale(palette::kStair, 0.8 * lightAt(scene, session, index, middle)), 1.5);
		}
	}
}

// El borde de cada suelo elevado, donde se baja de él: de frente, si no, no se vería que lo hay.
void addRaiseEdges(Scene& scene, const Session& session, double range) {
	const Maze& maze = session.walls();
	for (int index = 0; index < maze.cellCount() && !maze.raises.empty(); ++index) {
		if (maze.raiseAt(index) == 0 || isFar(scene, centerOf(maze.cellOf(index)), range)) {
			continue;
		}
		for (const int side : {East, West, South, North}) {
			const int beyond = maze.neighborOf(index, side);
			const bool isOpen = maze.hasLink(index, side) || (maze.hasAir(index, side) && !maze.hasLowWall(index, side));
			if (!isOpen || (beyond >= 0 && maze.raiseAt(beyond) >= maze.raiseAt(index))) {
				continue;
			}
			Vec3 middle = centerOf(maze.cellOf(index)) + Vec3{0, maze.raiseOf(index) - 0.5 + 0.002, 0};
			middle[axisOf(side)] += signOf(side) * 0.494;
			const Vec3 along = axisOf(side) == 0 ? Vec3{0, 0, 0.5} : Vec3{0.5, 0, 0};
			scene.addLine(maze.bent(middle - along), maze.bent(middle + along), scale(palette::kStair, 0.8 * lightAt(scene, session, index, middle)), 1.5);
		}
	}
}

// Las cámaras de seguridad. Sobre el suelo, dos filas de puntos de luz que se alejan de ella dicen hasta dónde está mirando.
void addCameras(Scene& scene, const Session& session, double range, double time) {
	constexpr double kSpacing = 0.25; // entre un punto y el siguiente
	constexpr double kLane = 0.24;	  // y del medio del pasillo a cada fila
	for (const SecurityCamera& camera : session.cameras()) {
		const Vec3& center = camera.position();
		if (isFar(scene, center, range)) {
			continue;
		}
		const double light = std::clamp(lightAt(scene, session, camera.cell(), center), 0.15, 1.0);
		const Color3 body = scale(palette::kCameraBody, light);
		const Color3 dark = scale(palette::kCameraBody, 0.2 * light);
		scene.addBlock(center + Vec3{0, 0.13, 0}, {0.06, 0.01, 0.06}, body);
		scene.addBlock(center + Vec3{0, 0.08, 0}, {0.014, 0.05, 0.014}, dark);
		// Mira algo hacia abajo; rota, se queda colgando.
		const Vec3 aim = camera.aim();
		const double drop = camera.isBroken() ? 1.25 : 0.35;
		const Vec3 forward = aim * std::cos(drop) - Vec3{0, std::sin(drop), 0};
		const Vec3 up = aim * std::sin(drop) + Vec3{0, std::cos(drop), 0};
		const Vec3 side = {-aim[2], 0, aim[0]};
		scene.addTurnedBlock(center + forward * 0.02, std::array{forward * 0.115, up * 0.045, side * 0.05}, body);
		scene.addTurnedBlock(center + forward * 0.01 + up * 0.052, std::array{forward * 0.14, up * 0.007, side * 0.06}, scale(body, 0.75));
		scene.addTurnedBlock(center + forward * 0.145, std::array{forward * 0.012, up * 0.034, side * 0.036}, dark);
		if (camera.isBroken()) {
			continue;
		}
		const bool isAlarm = camera.alert() >= 1;
		const Color3& color = isAlarm ? palette::kCameraAlarm : camera.alert() > 0 ? palette::kCameraWary : palette::kCameraCalm;
		const bool isOn = camera.alert() <= 0 || std::fmod(time, isAlarm ? 0.3 : 0.2) < 0.13; // avisa parpadeando
		scene.addPoint(center + forward * 0.175, isOn ? color : scale(color, 0.3), 0.05);
		if (isAlarm && isOn) {
			scene.guardLights.push_back({center - Vec3{0, 0.1, 0}, 0.9});
		}
		const double reach = session.reachOf(camera) + 0.45;
		for (double along = 0.5 + std::fmod(0.6 * time, kSpacing); camera.direction() >= 0 && along < reach; along += kSpacing) {
			const double size = 0.024 * std::min({1.0, 4 * (along - 0.5), 2 * (reach - along)}); // crecen al salir y menguan al llegar
			for (const double lane : {-kLane, kLane}) {
				const Vec3 point = center + aim * along + side * lane - Vec3{0, kCameraHeight + 0.47, 0};
				scene.addPoint(point + Vec3{0, session.layout().raiseUnder(point), 0}, color, size);
			}
		}
	}
}

// Las lámparas flojas de alrededor, empezando por la más cercana. Por una puerta cerrada no sale su luz y, con gravedad, tampoco entre dos
// plantas, como en lightsOf.
void addLooseLamps(Scene& scene, const Session& session) {
	const Maze& walls = session.walls();
	for (const int cell : session.looseLamps()) {
		const Vec3 center = centerOf(walls.cellOf(cell));
		if (isFar(scene, center, kLooseRange)) {
			continue;
		}
		int ways = 0;
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			const bool isWay = (walls.hasLink(cell, direction) && (!(session.hasGravity() && axisOf(direction) == 1) || walls.isStairWay(cell, direction))) || walls.hasLowWall(cell, direction);
			ways |= isWay ? 1 << direction : 0;
		}
		scene.looseLamps.push_back({cell, center, loosePowerAt(session.age(), cell), ways});
	}
	std::sort(scene.looseLamps.begin(), scene.looseLamps.end(), [&](const Scene::LooseLamp& one, const Scene::LooseLamp& other) {
		return length(one.center - scene.camera.eye) < length(other.center - scene.camera.eye);
	});
}

// De dónde cuelga un cable roto, contado desde el centro de su celda: junto a una pared, para no cruzarse con los ojos de quien pasa.
Vec3 hangCable(const Maze& maze, int cell) {
	constexpr double kAside = 0.27;
	for (const int direction : {North, South, West, East}) {
		if (!maze.hasLink(cell, direction)) {
			Vec3 place = {0, 0.5, 0};
			place[axisOf(direction)] = kAside * signOf(direction);
			return place;
		}
	}
	return {kAside, 0.5, kAside}; // en un cruce, a una esquina
}

// Un número de 0 a 1 que parece al azar, siempre el mismo para el mismo.
double rollOf(double number) {
	const double roll = 43758.5453 * std::sin(12.9898 * number);
	return roll - std::floor(roll);
}

// Un rayo entre dos puntos: una línea quebrada, que cambia de forma con cada `shape`.
void addArc(Scene& scene, const Vec3& from, const Vec3& to, double shape, double width) {
	constexpr int kBends = 6;
	const double spread = 0.16 * length(to - from);
	Vec3 last = from;
	for (int bend = 1; bend <= kBends; ++bend) {
		Vec3 next = from + (to - from) * (static_cast<double>(bend) / kBends);
		for (int axis = 0; axis < 3 && bend < kBends; ++axis) {
			next[axis] += spread * (rollOf(shape + 7 * bend + axis) - 0.5);
		}
		scene.addLine(last, next, palette::kArc, width);
		last = next;
	}
}

// Los cables rotos: uno largo que se balancea y otro corto, por un agujero del techo. De la punta saltan chispas y, en la descarga, rayos
// que llegan a toda la celda y, si hay un estanque, a todo él.
void addCables(Scene& scene, const Session& session, double range) {
	constexpr double kLength = 0.46;
	constexpr int kPieces = 7;
	constexpr double kSparkRate = 90;	// las que saltan por segundo cuando da
	constexpr double kSparkLife = 0.55; // y lo que dura cada una
	const Maze& maze = session.layout();
	for (const Cable& cable : session.cables()) {
		const Vec3 center = centerOf(maze.cellOf(cable.cell));
		if (isFar(scene, center, range + (cable.reach.size() > 1 ? 4 : 0))) {
			continue;
		}
		const double time = cable.time;
		const double spark = sparkAt(time);
		const double jerk = cable.isLive() ? 0.05 * std::sin(31 * time) : 0; // la descarga lo sacude
		const Vec3 aside = hangCable(maze, cable.cell);
		const Vec3 top = center + aside;
		const double light = std::clamp(std::max(lightAt(scene, session, cable.cell, center), 0.6 * spark), 0.15, 1.0);
		const Color3 rubber = scale(palette::kCableRubber, light);
		scene.addBlock(top - Vec3{0, 0.006, 0}, {0.075, 0.006, 0.06}, scale(palette::kCableHole, light));
		// A trozos, cada uno un poco más torcido que el anterior.
		const auto hang = [&](const Vec3& from, double size, double lean, double sway) {
			const auto pointAt = [&](double share) {
				const double swing = share * share * sway;
				return from + Vec3{lean * std::sin(3 * share) + swing, -size * share, 0.6 * lean * share * share - 0.5 * swing};
			};
			for (int piece = 0; piece < kPieces; ++piece) {
				const Vec3 start = pointAt(static_cast<double>(piece) / kPieces);
				const Vec3 end = pointAt((piece + 1.0) / kPieces);
				const Vec3 along = (end - start) * 0.52; // algo más de la mitad: que no queden huecos en los codos
				scene.addTurnedBlock((start + end) * 0.5, std::array{along, Vec3{0.011, 0, 0}, Vec3{0, 0, 0.011}}, rubber);
			}
			const Vec3 tip = pointAt(1);
			for (const double turn : {0.0, 2.1, 4.2}) { // los hilos de cobre, abiertos
				const Vec3 strand = {0.016 * std::cos(turn), -0.04, 0.016 * std::sin(turn)};
				scene.addTurnedBlock(tip + strand * 0.5, std::array{strand * 0.5, Vec3{0.003, 0, 0}, Vec3{0, 0, 0.003}}, scale(palette::kCopper, light));
			}
			return tip;
		};
		hang(top + Vec3{0.03, 0, 0.02}, 0.17, -0.05, 0.01 * std::sin(1.7 * time));
		const Vec3 tip = hang(top - Vec3{0.02, 0, 0.01}, kLength, 0.05, 0.05 * std::sin(1.3 * time) + jerk) - Vec3{0, 0.04, 0};

		// Cada chispa salta en un instante fijo; las hay según lo que chisporrotease entonces. Cae y se apaga.
		const auto newest = static_cast<long long>(time * kSparkRate);
		for (long long number = newest; number >= 0 && number > newest - static_cast<long long>(kSparkRate * kSparkLife); --number) {
			const double birth = static_cast<double>(number) / kSparkRate;
			const double seed = static_cast<double>(number % 4001) + 0.37 * cable.cell;
			if (rollOf(seed) >= sparkAt(birth)) {
				continue;
			}
			const double angle = 2 * std::numbers::pi * rollOf(seed + 0.1);
			const double speed = 0.15 + 0.75 * rollOf(seed + 0.2);
			const Vec3 push = {speed * std::cos(angle), 0.9 * rollOf(seed + 0.3) - 0.1, speed * std::sin(angle)};
			const auto placeAt = [&](double age) {
				Vec3 place = tip + push * age - Vec3{0, 1.6 * age * age, 0};
				for (const int axis : {0, 2}) { // sin meterse en las paredes
					place[axis] = std::clamp(place[axis], center[axis] - 0.48, center[axis] + 0.48);
				}
				place[1] = std::max(place[1], center[1] - 0.49);
				return place;
			};
			const double age = time - birth;
			const double left = 1 - age / kSparkLife;
			const Color3 color = left > 0.6 ? palette::kSpark : palette::kSparkCold;
			scene.addLine(placeAt(std::max(0.0, age - 0.035)), placeAt(age), scale(color, 0.35 + 0.65 * left), 1.5 + 1.5 * left);
		}
		if (spark < 0.1) {
			continue;
		}
		scene.addPoint(tip, palette::kArc, 0.012 + 0.014 * spark);
		scene.guardLights.push_back({tip, cable.isLive() ? -1.1 : -0.35 * spark}); // azul
		const double shape = 0.37 * cable.cell + std::floor(15 * time) * 13; // cambia unas cuantas veces por segundo
		for (int ray = 0; ray < 7; ++ray) { // un destello en la punta
			const double angle = 2 * std::numbers::pi * rollOf(shape + ray);
			const double rise = 2 * rollOf(shape + ray + 0.4) - 1;
			const double reach = (0.03 + 0.07 * rollOf(shape + ray + 0.7)) * spark;
			scene.addLine(tip, tip + Vec3{std::cos(angle), rise, std::sin(angle)} * reach, palette::kArc, 2);
		}
		const double floor = center[1] - 0.485;
		if (!cable.isLive()) {
			continue;
		}
		for (int arc = 0; arc < 5; ++arc) {
			const double angle = 2 * std::numbers::pi * (arc + rollOf(shape + arc)) / 5;
			const double reach = 0.42 * std::sqrt(rollOf(shape + arc + 0.5));
			addArc(scene, tip, {center[0] + reach * std::cos(angle), floor, center[2] + reach * std::sin(angle)}, shape + 50 * arc, 2.5);
		}
		// Por el agua corren de un lado a otro.
		for (std::size_t i = 0; i < cable.reach.size() && cable.reach.size() > 1; ++i) {
			const Vec3 middle = centerOf(maze.cellOf(cable.reach[i]));
			for (int arc = 0; arc < 3; ++arc) {
				const double seed = shape + 17 * static_cast<double>(i) + 5 * arc;
				const auto place = [&](double number) { return Vec3{middle[0] + 0.9 * (rollOf(seed + number) - 0.5), floor + 0.01, middle[2] + 0.9 * (rollOf(seed + number + 0.3) - 0.5)}; };
				addArc(scene, place(0.1), place(0.2), seed, 2);
			}
		}
	}
}

// Las prensas: un bloque de hierro que llena su celda, con planchas remachadas a los lados y el canto de abajo a franjas amarillas
// y negras. En el suelo, un marco igual dice dónde cae, aunque ahora esté arriba.
void addCrushers(Scene& scene, const Session& session, double range, double time) {
	constexpr double kHalf = 0.485; // casi hasta las paredes
	constexpr double kBand = 0.05;	// la mitad de lo alto que es el canto
	constexpr int kStripes = 8;
	constexpr double kStripe = kHalf / kStripes; // la mitad de una franja
	const Maze& maze = session.layout();
	for (const Crusher& crusher : session.crushers()) {
		const Vec3 floor = centerOf(maze.cellOf(crusher.cell)) - Vec3{0, 0.5, 0};
		if (isFar(scene, floor + Vec3{0, 0.5, 0}, range)) {
			continue;
		}
		const double shake = crusher.isShaking() ? 0.012 * std::sin(70 * time) - 0.02 : 0;
		const double bottom = 0.93 * crusher.height() + shake;
		const double light = std::clamp(lightAt(scene, session, crusher.cell, floor + Vec3{0, bottom, 0}), 0.12, 1.0);
		// Un trozo de cada uno de sus cuatro lados: de qué altura a cuál, a qué lado del medio y cuánto sobresale. Lo que ya ha
		// entrado en el techo no se dibuja.
		const auto addToSides = [&](double from, double to, double along, double half, double out, const Color3& color) {
			const double high = std::min(bottom + to, 0.998);
			const double middle = (bottom + from + high) / 2;
			const double rise = (high - bottom - from) / 2;
			if (rise <= 0) {
				return;
			}
			for (const double side : {-1.0, 1.0}) {
				scene.addBlock(floor + Vec3{along, middle, side * (kHalf - 0.03)}, {half, rise, out}, color);
				scene.addBlock(floor + Vec3{side * (kHalf - 0.03), middle, along}, {out, rise, half}, color);
			}
		};
		addToSides(0, 1, 0, kHalf - 0.03, 0.002, scale(palette::kCrusherIron, 0.45 * light));
		for (const double from : {0.13, 0.42, 0.71}) {
			for (const double along : {-0.225, 0.225}) {
				addToSides(from, from + 0.27, along, 0.215, 0.012, scale(palette::kCrusherIron, light));
				for (const double rivet : {-0.185, 0.185}) {
					addToSides(from + 0.025, from + 0.045, along + rivet, 0.01, 0.018, scale(palette::kCrusherIron, 1.7 * light));
					addToSides(from + 0.225, from + 0.245, along + rivet, 0.01, 0.018, scale(palette::kCrusherIron, 1.7 * light));
				}
			}
		}
		scene.addBlock(floor + Vec3{0, bottom + 0.012, 0}, {kHalf - 0.05, 0.01, kHalf - 0.05}, scale(palette::kCrusherIron, light));
		const auto addStripes = [&](double height, double half, double inside, double depth) {
			for (int i = 0; i < kStripes; ++i) {
				const double along = (2 * i + 1) * kStripe - kHalf;
				const Color3 color = scale(i % 2 == 0 ? palette::kCrusher : palette::kCrusherStripe, light);
				for (const double side : {-1.0, 1.0}) {
					scene.addBlock(floor + Vec3{along, height, side * inside}, {kStripe, half, depth}, color);
					scene.addBlock(floor + Vec3{side * inside, height, -along}, {depth, half, kStripe}, color);
				}
			}
		};
		addStripes(bottom + kBand, kBand, kHalf - 0.03, 0.03);
		addStripes(0.003, 0.003, kHalf - 0.025, 0.025);
	}
}

// Los ascensores: la plataforma, con el borde pintado, y las cuatro guías por las que sube.
void addLifts(Scene& scene, const Session& session, double range) {
	const Maze& maze = session.layout();
	for (const Lift& lift : session.lifts()) {
		const Cell cell = maze.cellOf(lift.cell);
		const Vec3 base = {cell[0] + kHatchCenter, static_cast<double>(cell[1]), cell[2] + kHatchCenter};
		if (isFar(scene, base + Vec3{0, 0.5, 0}, range)) {
			continue;
		}
		const double half = (kHatchTo - kHatchFrom) / 2 - 0.01;
		const Vec3 center = base + Vec3{0, lift.height + 0.005, 0};
		const int floor = lift.height > 0.9 ? maze.neighborOf(lift.cell, Up) : lift.cell;
		const double light = std::min(1.0, lightAt(scene, session, floor, center));
		scene.addBlock(center, {half, 0.02, half}, scale(palette::kLift, std::max(light, 0.15)));
		const Color3 edge = scale(palette::kLiftEdge, std::max(light, 0.2));
		for (const double side : {-1.0, 1.0}) {
			const Vec3 top = center + Vec3{0, 0.024, 0};
			const double inner = half - 0.02;
			scene.addLine(top + Vec3{-inner, 0, side * inner}, top + Vec3{inner, 0, side * inner}, edge, 5);
			scene.addLine(top + Vec3{side * inner, 0, -inner}, top + Vec3{side * inner, 0, inner}, edge, 5);
			for (const double other : {-1.0, 1.0}) {
				scene.addLine(base + Vec3{side * half, 0, other * half}, base + Vec3{side * half, 1, other * half}, scale(palette::kLadder, light), 2.5);
			}
		}
	}
}

// Los montacargas: la plataforma, con rayas de aviso en el borde, los cables de los que cuelga y los carriles de las esquinas. En cada planta,
// la franja que avisa del hueco y un poste para llamarlo, con una luz: verde, si está ahí; ámbar, si viene; roja, si no.
void addHoists(Scene& scene, const Session& session, double range, double time) {
	constexpr double kHalf = 0.48;
	constexpr int kDashes = 8;
	const Maze& maze = session.layout();
	const Vec3& eye = scene.camera.eye;
	// Una fila de rayas amarillas y negras entre dos puntos.
	const auto addDashes = [&](const Vec3& from, const Vec3& to, double light, float width) {
		for (int dash = 0; dash < kDashes; ++dash) {
			const Vec3 step = (to - from) * (1.0 / kDashes);
			scene.addLine(from + step * dash, from + step * (dash + 1), scale(dash % 2 == 0 ? palette::kCrusher : palette::kCrusherStripe, light), width);
		}
	};
	for (const Hoist& hoist : session.hoists()) {
		const Cell cell = maze.cellOf(hoist.cell);
		const Vec3 base = {cell[0] + 0.5, static_cast<double>(cell[1]), cell[2] + 0.5};
		if (std::hypot(base[0] - eye[0], base[2] - eye[2]) > range || eye[1] < cell[1] - range || eye[1] > cell[1] + hoist.floors + 1 + range) {
			continue;
		}
		const auto cellAt = [&](int floor) { return maze.indexOf({cell[0], cell[1] + floor, cell[2]}); };
		const Vec3 center = base + Vec3{0, hoist.height, 0};
		const double light = std::max(0.2, std::min(1.0, lightAt(scene, session, cellAt(static_cast<int>(std::lround(hoist.height))), center + Vec3{0, 0.1, 0})));
		scene.addBlock(center - Vec3{0, 0.016, 0}, {kHalf, 0.022, kHalf}, scale(palette::kLift, 0.8 * light)); // asoma un poco: abajo del todo está a ras de suelo
		for (int plank = -2; plank <= 2; ++plank) { // las juntas de las planchas
			const Vec3 middle = center + Vec3{0, 0.008, plank * 0.16};
			scene.addLine(middle - Vec3{0.42, 0, 0}, middle + Vec3{0.42, 0, 0}, scale(palette::kLift, 0.45 * light), 2);
		}
		const double top = hoist.floors + 0.99;
		for (const double side : {-1.0, 1.0}) {
			const Vec3 edge = center + Vec3{0, 0.01, 0};
			addDashes(edge + Vec3{-kHalf, 0, side * 0.45}, edge + Vec3{kHalf, 0, side * 0.45}, light, 6);
			addDashes(edge + Vec3{side * 0.45, 0, -kHalf}, edge + Vec3{side * 0.45, 0, kHalf}, light, 6);
			for (const double other : {-1.0, 1.0}) {
				const Vec3 corner = {side * kHalf, 0, other * kHalf};
				scene.addLine(base + corner, base + corner + Vec3{0, top, 0}, scale(palette::kLadder, 0.6 * light), 3);
				scene.addLine(center + corner * 0.94, base + corner * 0.94 + Vec3{0, top, 0}, scale(palette::kLift, 0.5 * light), 2);
			}
		}
		for (int floor = 0; floor <= hoist.floors; ++floor) {
			const int here = cellAt(floor);
			for (const int direction : {East, West, South, North}) {
				if (!maze.hasLink(here, direction)) {
					continue;
				}
				Vec3 out = {0, 0, 0};
				out[axisOf(direction)] = signOf(direction);
				const Vec3 along = {out[2], 0, out[0]};
				const Vec3 mouth = base + Vec3{0, floor + 0.004, 0} + out * 0.53;
				const double shine = std::max(0.2, std::min(1.0, lightAt(scene, session, maze.neighborOf(here, direction), mouth + Vec3{0, 0.1, 0})));
				addDashes(mouth - along * 0.48, mouth + along * 0.48, shine, 6);
				const Vec3 post = mouth + out * 0.05 + along * 0.43;
				scene.addBlock(post + Vec3{0, 0.17, 0}, {0.014, 0.17, 0.014}, scale(palette::kLift, 0.6 * shine));
				scene.addBlock(post + Vec3{0, 0.37, 0}, {0.022, 0.04, 0.022}, scale(palette::kCrusher, 0.9 * shine));
				const bool isHere = hoist.height == floor;
				const bool isLit = isHere || hoist.target != floor || std::fmod(time, 0.5) < 0.25; // mientras viene, parpadea
				const Color3 lamp = isHere ? palette::kVisited : hoist.target == floor ? palette::kCrusher : palette::kGuard;
				scene.addBlock(post + Vec3{0, 0.42, 0}, {0.013, 0.012, 0.013}, scale(lamp, isLit ? 1 : 0.2));
			}
		}
	}
}

// Las plataformas que van y vienen: sobre el fuego, de hierro, con rayas de aviso; en el agua, de tablas. Y por dónde van, un carril en el suelo.
void addRafts(Scene& scene, const Session& session, double range) {
	constexpr double kHalf = 0.46;
	constexpr double kThick = 0.018;
	const Vec3& eye = scene.camera.eye;
	for (const Raft& raft : session.rafts()) {
		const bool isIron = session.now().burning[raft.row[0]];
		const Vec3 aside = {std::abs(raft.way[2]), 0, std::abs(raft.way[0])};
		for (const int cell : raft.row) {
			const Vec3 floor = centerOf(session.layout().cellOf(cell)) - Vec3{0, 0.494, 0};
			if (length(floor - eye) > range) {
				continue;
			}
			const double shine = std::max(0.25, std::min(1.0, lightAt(scene, session, cell, floor + Vec3{0, 0.1, 0})));
			const Vec3 before = cell == raft.row.front() ? Vec3{0, 0, 0} : raft.way * -0.5;
			const Vec3 after = cell == raft.row.back() ? Vec3{0, 0, 0} : raft.way * 0.5;
			const double half = length(after - before) / 2;
			for (const double side : {-0.3, 0.3}) {
				scene.addBlock(floor + (before + after) * 0.5 + aside * side, {std::abs(raft.way[0]) * half + aside[0] * 0.018, 0.012, std::abs(raft.way[2]) * half + aside[2] * 0.018}, scale(isIron ? palette::kLift : palette::kRaftWood, 0.45 * shine));
			}
		}
		if (length(raft.center - eye) > range) {
			continue;
		}
		const int here = session.layout().indexAt(raft.center + Vec3{0, 0.5, 0});
		const double light = std::max(isIron ? 0.45 : 0.3, std::min(1.0, lightAt(scene, session, here, raft.center + Vec3{0, 0.1, 0}))); // el fuego también la alumbra
		const Vec3 middle = raft.center + Vec3{0, 0.014, 0};
		if (isIron) {
			scene.addBlock(middle, {kHalf, kThick, kHalf}, scale(palette::kLift, 0.75 * light));
		}
		for (int plank = -2; plank <= 2; ++plank) {
			const Vec3 place = middle + aside * (plank * 0.186);
			if (isIron) { // las juntas de las planchas
				scene.addLine(place - raft.way * 0.4 + Vec3{0, kThick + 0.003, 0}, place + raft.way * 0.4 + Vec3{0, kThick + 0.003, 0}, scale(palette::kLift, 0.45 * light), 2);
			} else { // y las tablas, cada una de un tono
				const Vec3 half = {std::abs(raft.way[0]) * kHalf + aside[0] * 0.085, kThick, std::abs(raft.way[2]) * kHalf + aside[2] * 0.085};
				scene.addBlock(place, half, scale(palette::kRaftWood, (plank % 2 == 0 ? 1.0 : 0.82) * light));
			}
		}
		for (const double end : {-1.0, 1.0}) { // los bordes por los que se sube y se baja
			const Vec3 edge = raft.center + raft.way * (end * (kHalf - 0.03)) + Vec3{0, 0.036, 0};
			constexpr int kDashes = 8;
			for (int dash = 0; dash < kDashes; ++dash) {
				const Vec3 start = edge + aside * (kHalf * (2.0 * dash / kDashes - 1));
				const Color3 color = !isIron ? scale(palette::kRaftWood, 0.55) : dash % 2 == 0 ? palette::kCrusher : palette::kCrusherStripe;
				scene.addLine(start, start + aside * (2 * kHalf / kDashes), scale(color, light), 6);
			}
		}
	}
}

// Chispas que suben de donde quema el suelo.
void addSparks(Scene& scene, const Session& session, double time) {
	for (int cell = 0; cell < session.layout().cellCount(); ++cell) {
		const Vec3 floor = centerOf(session.layout().cellOf(cell)) - Vec3{0, 0.5, 0};
		if (!session.now().burning[cell] || isFar(scene, floor, kSparkRange)) {
			continue;
		}
		for (int spark = 0; spark < 9; ++spark) {
			const double turn = 0.45 * time + 0.37 * spark + 0.13 * cell;
			const double rise = turn - std::floor(turn);
			const double angle = 2.4 * spark + 5.1 * std::floor(turn); // cada vez sale de un sitio
			const double reach = 0.14 + 0.3 * std::abs(std::sin(7.0 * angle));
			const Vec3 place = {reach * std::cos(angle) + 0.03 * std::sin(6 * time + spark), 0.6 * rise, reach * std::sin(angle)};
			scene.addPoint(floor + place, scale(palette::kFire, 1.5 - 0.9 * rise), 0.028 * (1 - rise)); // mengua: si se apagara, se vería un punto negro
		}
	}
}

// Las aspas de los molinos, que giran delante de su pared.
void addWindmills(Scene& scene, const Session& session, double time) {
	constexpr double kSpeed = 0.55; // radianes por segundo
	constexpr double kReach = 1.5;
	const float light = scene.walls == WallView::Mesh ? 0.35f : scene.sky == Sky::Night ? 0.4f : 1.0f;
	const Color3 tint = scene.sky == Sky::Sunset ? Color3{light, 0.78f * light, 0.6f * light} : Color3{light, light, light};
	const auto colorOf = [&](const Color3& color) { return Color3{color[0] * tint[0], color[1] * tint[1], color[2] * tint[2]}; };
	const Color3 wood = colorOf({0.5f, 0.36f, 0.22f});
	const Color3 cloths[] = {{0.86f, 0.82f, 0.72f}, {0.72f, 0.24f, 0.18f}};
	for (const Prop& prop : session.windmills()) {
		const int axis = axisOf(prop.wall);
		Vec3 out = {0, 0, 0};
		out[axis] = signOf(prop.wall);
		const Vec3 along = {axis == 0 ? 0.0 : 1.0, 0, axis == 0 ? 1.0 : 0.0};
		const Vec3 hub = centerOf(session.layout().cellOf(prop.cell)) + Vec3{0, kSailsHeight - 0.5, 0} + out * (0.5 + kSailsOut);
		// Un bloque a `reach` del eje y a `aside` de su palo. `halfReach` y `halfAside` son la mitad de lo que mide en esas dos direcciones.
		for (int arm = 0; arm < 4; ++arm) {
			const double angle = kSpeed * time + arm * std::numbers::pi / 2;
			const Vec3 way = along * std::cos(angle) + Vec3{0, std::sin(angle), 0};
			const Vec3 side = along * -std::sin(angle) + Vec3{0, std::cos(angle), 0};
			const auto addBar = [&](double reach, double aside, double halfReach, double halfAside, double ahead, const Color3& color) {
				scene.addTurnedBlock(hub + way * reach + side * aside + out * ahead, std::array{way * halfReach, out * 0.008, side * halfAside}, color);
			};
			addBar(kReach / 2, 0, kReach / 2, 0.022, 0, wood);
			addBar(0.58 * kReach, 0.27, 0.4 * kReach, 0.01, 0, wood);
			if (prop.variant < 2) {
				addBar(0.58 * kReach, 0.14, 0.4 * kReach, 0.12, -0.006, colorOf(cloths[prop.variant]));
			}
			for (int bar = 0; bar < 7; ++bar) {
				addBar((0.2 + 0.127 * bar) * kReach, 0.14, 0.009, 0.14, 0.002, wood);
			}
		}
		scene.addTurnedBlock(hub, std::array{along * 0.07, out * 0.04, Vec3{0, 0.07, 0}}, wood);
	}
}

// La nieve que cae alrededor de los ojos, solo donde hay cielo encima. Cada copo cae siempre por el mismo sitio y vuelve a salir por arriba; al
// andar, el que se queda atrás aparece por delante.
void addSnowfall(Scene& scene, const Session& session, double time) {
	if (session.blueprint().land != Land::Snow || !scene.hasOutdoors || scene.cut) { // cae alrededor de quien mira
		return;
	}
	constexpr int kFlakes = 700;
	constexpr double kWide = 9; // lo que mide el trozo de aire en el que cae
	constexpr double kTall = 5;
	const Maze& maze = session.layout();
	const Vec3& eye = scene.camera.eye;
	const float light = scene.walls == WallView::Mesh ? 0.4f : scene.sky == Sky::Night ? 0.5f : 0.95f;
	const auto wrap = [](double value, double from, double size) { return from + value - from - size * std::floor((value - from) / size); };
	for (int flake = 0; flake < kFlakes; ++flake) {
		const double a = 0.7549 * flake - std::floor(0.7549 * flake); // repartidos por igual, sin que se note la fila
		const double b = 0.5698 * flake - std::floor(0.5698 * flake);
		const double fall = 0.45 + 0.25 * std::fmod(0.37 * flake, 1.0);
		const Vec3 place = {
			wrap(kWide * a + 0.18 * time + 0.12 * std::sin(1.1 * time + flake), eye[0] - kWide / 2, kWide),
			wrap(kTall * std::fmod(0.6180 * flake, 1.0) - fall * time, eye[1] - kTall / 2, kTall),
			wrap(kWide * b + 0.1 * std::sin(0.8 * time + 1.7 * flake), eye[2] - kWide / 2, kWide),
		};
		bool isInside = true;
		for (int axis = 0; axis < 3; ++axis) {
			isInside = isInside && place[axis] >= 0 && place[axis] < maze.size[axis];
		}
		if (isInside ? session.isOutdoors(maze.indexAt(place)) : place[1] > scene.ground) {
			scene.addPoint(place, {light, light, light}, 0.008 + 0.006 * std::fmod(0.23 * flake, 1.0));
		}
	}
}

// Burbujas que suben por el agua, y las del jugador, que echa el aire. En un estanque tóxico, solo asoman.
void addBubbles(Scene& scene, const Session& session, double time) {
	const auto addBubble = [&](const Vec3& place, double light, double size) { scene.addPoint(place, scale(palette::kBubble, light), size); };
	for (int cell = 0; cell < session.layout().cellCount(); ++cell) {
		const Water water = session.now().waters[cell];
		const Vec3 floor = centerOf(session.layout().cellOf(cell)) - Vec3{0, 0.5, 0};
		if (water == Water::None || water == Water::Pond || isFar(scene, floor, kSparkRange)) {
			continue;
		}
		if (water == Water::ToxicPond) {
			for (int bubble = 0; bubble < 4; ++bubble) {
				const double turn = 0.7 * time + 0.27 * bubble + 0.31 * cell;
				const double age = turn - std::floor(turn);
				const double angle = 2.4 * bubble + 4.3 * std::floor(turn);
				const double reach = 0.1 + 0.26 * std::abs(std::sin(5.0 * angle));
				const double size = age < 0.85 ? 0.008 + 0.022 * age : 0; // crece y, de golpe, revienta
				scene.addPoint(floor + Vec3{reach * std::cos(angle), 0.01 + 0.5 * size, reach * std::sin(angle)}, scale(palette::kToxic, 0.75 + 0.25 * age), size);
			}
			continue;
		}
		const double light = std::max(0.2, brightnessOf(session.lights()[cell]));
		for (int bubble = 0; bubble < 5; ++bubble) {
			const double turn = 0.16 * time + 0.23 * bubble + 0.31 * cell;
			const double rise = turn - std::floor(turn);
			const double angle = 2.4 * bubble + 4.3 * std::floor(turn); // cada vez sale de un sitio
			const double reach = 0.12 + 0.3 * std::abs(std::sin(5.0 * angle));
			const Vec3 place = {reach * std::cos(angle) + 0.02 * std::sin(5 * time + bubble), 0.02 + 0.95 * rise, reach * std::sin(angle)};
			addBubble(floor + place, 0.7 * light, 0.012 + 0.006 * (bubble % 3));
		}
	}
	if (session.isInWater() && session.air() > 0 && std::fmod(time, 2.4) < 1.1) {
		const Basis basis = basisOf(scene.camera.look);
		const double age = std::fmod(time, 2.4);
		for (int bubble = 0; bubble < 7; ++bubble) {
			const double rise = age - 0.05 * bubble;
			if (rise > 0) {
				const double away = 0.06 * std::sin(2.6 * bubble + 7 * age);
				addBubble(scene.camera.eye + basis.forward * 0.3 + basis.right * away + Vec3{0, 0.4 * rise - 0.14, 0}, 0.8 * (1 - rise / 1.1), 0.006 + 0.002 * (bubble % 3));
			}
		}
	}
}

// La corriente: rayas de espuma que corren hacia donde lleva, más deprisa que quien se deja llevar.
void addCurrents(Scene& scene, const Session& session, double time) {
	const Blueprint& plan = session.now();
	constexpr int kStreaks = 22;
	constexpr double kRush = 1.3; // celdas por segundo
	for (int cell = 0; cell < session.layout().cellCount(); ++cell) {
		const int direction = plan.currents[cell];
		const Vec3 center = centerOf(session.layout().cellOf(cell));
		if (direction < 0 || isFar(scene, center, kSparkRange)) {
			continue;
		}
		const int axis = axisOf(direction);
		const bool isInHatch = axis == 1 && session.hasGravity(); // por ahí el paso es más estrecho
		const double light = std::max(0.25, brightnessOf(session.lights()[cell]));
		for (int streak = 0; streak < kStreaks; ++streak) {
			const double turn = kRush * time + 0.618 * streak;
			const double along = turn - std::floor(turn);
			const double angle = 2.4 * streak + 4.3 * std::floor(turn); // cada vez, por otro lado
			const double reach = (isInHatch ? 0.24 : 0.42) * std::sqrt(0.15 + 0.85 * std::abs(std::sin(5.0 * angle)));
			Vec3 place = center;
			place[(axis + 1) % 3] += reach * std::cos(angle);
			place[(axis + 2) % 3] += reach * std::sin(angle);
			if (isInHatch) {
				place[0] += kHatchCenter - 0.5;
				place[2] += kHatchCenter - 0.5;
			}
			Vec3 tail = place;
			place[axis] += signOf(direction) * (along - 0.5);
			tail[axis] += signOf(direction) * (std::max(0.0, along - 0.22) - 0.5);
			const double shine = light * std::sin(3.1416 * along); // aparece y se apaga dentro de su celda
			scene.addLine(tail, place, scale(palette::kBubble, 0.7 * shine), 2);
		}
	}
}

// El agua de las fuentes: las gotas que caen, las que salpican y las ondas que hacen. Mientras quede por beber, sube además un brillo.
// Las chispas que suben de las antorchas.
void addTorches(Scene& scene, const Session& session, double time) {
	for (const Prop& prop : session.torches()) {
		Vec3 flame = centerOf(session.layout().cellOf(prop.cell));
		const int axis = axisOf(prop.wall);
		flame[1] += kSconceHeight - 0.5;
		flame[axis] += signOf(prop.wall) * (0.5 - kTorchOut);
		flame[axis == 0 ? 2 : 0] += placeAlong(session.layout(), prop);
		flame = session.layout().isBentWall(prop.cell, prop.wall) ? session.layout().pointOnWall(prop.cell, prop.wall, placeAlong(session.layout(), prop), kSconceHeight, kTorchOut) : flame;
		if (isFar(scene, flame, kSparkRange)) {
			continue;
		}
		for (int spark = 0; spark < 7; ++spark) {
			const double turn = 0.9 * time + 0.31 * spark + 0.17 * prop.cell;
			const double rise = turn - std::floor(turn);
			const double angle = 2.4 * spark + 5.1 * std::floor(turn);
			const Vec3 place = {0.016 * std::cos(angle) + 0.012 * std::sin(5 * time + spark), 0.04 + 0.2 * rise, 0.016 * std::sin(angle)};
			scene.addPoint(flame + place, scale(palette::kFire, 1.6 - 0.8 * rise), 0.024 * (1 - rise)); // mengua, como en addSparks
		}
	}
}

void addFountains(Scene& scene, const Session& session, double time) {
	for (const Item& item : session.items()) {
		const Vec3 center = centerOf(session.layout().cellOf(item.cell));
		if (item.kind != ItemKind::Fountain || isFar(scene, center, kSparkRange)) {
			continue;
		}
		const int wall = wallOfFountain(session.blueprint(), item.cell);
		Vec3 out = {0, 0, 0};
		out[axisOf(wall)] = -signOf(wall);
		const Vec3 along = {out[2], 0, out[0]};
		const auto place = [&](const Vec3& point) { return center + along * point[0] + Vec3{0, point[1] - 0.5, 0} + out * (point[2] - 0.5); };
		const double light = std::max(0.25, brightnessAt(session, item.cell));
		const auto ageOf = [&](double turnsPerSecond, double shift) { return std::fmod(turnsPerSecond * time + shift + 0.37 * item.cell, 1.0); };
		const Vec3 fall = kFountainWater - kFountainMouth;
		for (int drop = 0; drop < 8; ++drop) {
			const double age = ageOf(2.1, drop / 8.0);
			const double aside = 0.008 * std::sin(2.4 * drop);
			scene.addPoint(place(kFountainMouth + Vec3{aside, fall[1] * age * age, fall[2] * age + 0.004}), scale(palette::kBubble, light), 0.009);
		}
		for (int splash = 0; splash < 5; ++splash) { // salta y vuelve a caer
			const double age = ageOf(2.6, 0.21 * splash);
			const double angle = 2.4 * splash + 1.7 * std::floor(2.6 * time + 0.21 * splash + 0.37 * item.cell);
			const Vec3 hop = {0.035 * age * std::cos(angle), 0.16 * age * (1 - age), 0.035 * age * std::sin(angle)};
			scene.addPoint(place(kFountainWater + hop), scale(palette::kBubble, 0.8 * light), 0.006);
		}
		for (int ripple = 0; ripple < 2; ++ripple) {
			const double age = ageOf(1.1, 0.5 * ripple);
			const double radius = 0.01 + 0.03 * age;
			scene.addRing(place(kFountainWater + Vec3{0, 0.002, 0}), along * radius, out * radius, scale(palette::kBubble, light * (0.85 - 0.2 * age)), 2 * (1 - age));
		}
		for (int spark = 0; spark < 4 && !session.hasTaken(item); ++spark) {
			const double age = ageOf(0.45, 0.25 * spark);
			const double angle = 2.4 * spark + 0.6 * time;
			const Vec3 rise = {0.1 * std::cos(angle), 0.03 + 0.17 * age, 0.03 * std::sin(angle)};
			scene.addPoint(place(kFountainWater + rise), palette::kFountain, 0.015 * (1 - age));
		}
	}
}

// Un punto del paso que hay entre una celda y su vecina: `u` y `v` van de -1 a 1, de un borde a otro, por los dos ejes que siguen al de
// `direction`.
Vec3 pointOn(const Session& session, int cell, int direction, double u, double v) {
	const int axis = axisOf(direction);
	// Algo menos de media celda, para que el marco no se meta en la esquina de las paredes.
	double middle = 0;
	double half = 0.44;
	if (session.hasGravity() && axis == 1 && !session.layout().opensWide(direction == Up ? cell : session.layout().neighborOf(cell, Down))) {
		middle = kHatchCenter - 0.5;
		half = (kHatchTo - kHatchFrom) / 2;
	}
	const int beyond = session.maze().neighborOf(cell, direction);
	const bool isLow = axis != 1 && (session.layout().isLow(cell) || (beyond >= 0 && session.layout().isLow(beyond)));
	Vec3 point = centerOf(session.maze().cellOf(cell));
	point[axis] += signOf(direction) * 0.5;
	point[(axis + 1) % 3] += middle + u * half;
	point[(axis + 2) % 3] += middle + v * half;
	point[1] = isLow ? std::floor(point[1]) + kLowHeight * (point[1] - std::floor(point[1])) : point[1]; // aplastado, como el paso
	return session.layout().bent(point);
}

// Un cuadrado tan grande como el paso entre una celda y su vecina. `scale` lo encoge.
void addFrame(Scene& scene, const Session& session, int cell, int direction, double scale, const Color3& color, double width) {
	const auto corner = [&](int u, int v) { return pointOn(session, cell, direction, u * scale, v * scale); };
	scene.addLine(corner(-1, -1), corner(1, -1), color, width);
	scene.addLine(corner(1, -1), corner(1, 1), color, width);
	scene.addLine(corner(1, 1), corner(-1, 1), color, width);
	scene.addLine(corner(-1, 1), corner(-1, -1), color, width);
}

// En la malla, un marco en cada paso de la celda en la que se está: lo que no tiene marco es pared.
void addOpenings(Scene& scene, const Session& session) {
	const int current = session.currentCell();
	for (int direction = 0; direction < kDirectionCount; ++direction) {
		if (session.maze().hasLink(current, direction)) {
			const bool isCrossed = session.hasCrossed(current, direction);
			Vec3 middle = centerOf(session.maze().cellOf(current));
			middle[axisOf(direction)] += signOf(direction) * 0.5;
			const Color3 color = scale(isCrossed ? palette::kOpeningVisited : palette::kOpening, lightAt(scene, session, current, middle));
			addFrame(scene, session, current, direction, 1, color, 2);
		}
	}
}

// La forma de esa puerta (Lock::color), que tiene cada una además de su color: un círculo, un triángulo o un cuadrado. `side` y `up` dicen
// cómo está puesta y lo grande que es. Las mismas están en getLockEdge (shaders.h) y en drawLockShape (icons.cpp).
void addLockShape(Scene& scene, const Vec3& center, const Vec3& side, const Vec3& up, int lock, const Color3& color, double width) {
	if (lock == 0) {
		scene.addRing(center, side, up, color, width);
		return;
	}
	const std::vector<Vec3> corners = lock == 1 ? std::vector<Vec3>{up * 1.4, side * 1.21 - up * 0.7, side * -1.21 - up * 0.7} : std::vector<Vec3>{(side + up) * 0.88, (side - up) * 0.88, (side + up) * -0.88, (up - side) * 0.88};
	for (std::size_t corner = 0; corner < corners.size(); ++corner) {
		scene.addLine(center + corners[corner], center + corners[(corner + 1) % corners.size()], color, width);
	}
}

// Una marca de tiza: una cruz, una flecha o un círculo.
void addChalkMark(Scene& scene, const ChalkMark& mark, double size, const Color3& color, double width) {
	const auto at = [&](double right, double up) { return mark.position + mark.side * (right * size) + mark.up * (up * size); };
	switch (mark.shape) {
	case ChalkShape::Cross:
		scene.addLine(at(-0.8, -0.8), at(0.8, 0.8), color, width);
		scene.addLine(at(0.8, -0.8), at(-0.8, 0.8), color, width);
		break;
	case ChalkShape::Left:
	case ChalkShape::Right: {
		const double way = mark.shape == ChalkShape::Right ? 1 : -1;
		scene.addLine(at(-way, 0), at(way, 0), color, width);
		scene.addLine(at(way, 0), at(way * 0.3, 0.65), color, width);
		scene.addLine(at(way, 0), at(way * 0.3, -0.65), color, width);
		break;
	}
	case ChalkShape::Ring:
		scene.addRing(mark.position, mark.side * (size * 0.85), mark.up * (size * 0.85), color, width);
		break;
	}
}

// En la malla se ven a través de las paredes, y a oscuras queda algo de ellas: si no, no servirían para encontrar el camino.
void addChalk(Scene& scene, const Session& session, double range) {
	constexpr double kLeast = 0.3;
	for (const ChalkMark& mark : session.chalk()) {
		const Vec3 way = scene.camera.eye - mark.position;
		if (length(way) < range && dot(way, mark.normal()) > 0) {
			const double light = std::max(kLeast, lightAt(scene, session, mark.cell, mark.position));
			addChalkMark(scene, mark, kChalkSize, scale(palette::chalkOf(mark.owner, session.playerCount()), 0.85 * light), 3);
		}
	}
}

// Una llave que gira: un aro con la forma de su puerta, la tija y dos dientes.
void addKey(Scene& scene, const Vec3& center, double time, int lock) {
	const Color3& color = palette::kLocks[lock];
	const Vec3 side = {std::cos(time), 0, std::sin(time)};
	const Vec3 base = center + Vec3{0, 0.03 * std::sin(time * 2), 0};
	const auto at = [&](double x, double y) { return base + side * x + Vec3{0, y, 0}; };
	addLockShape(scene, at(0, 0.12), side * 0.085, {0, 0.085, 0}, lock, color, 7);
	scene.addLine(at(0, lock == 1 ? 0.06 : 0.035), at(0, -0.18), color, 7);
	scene.addLine(at(0, -0.17), at(0.075, -0.17), color, 7);
	scene.addLine(at(0, -0.1), at(0.055, -0.1), color, 7);
}

// Hacia qué lado, en horizontal, hay que extender algo que está ahí para que se vea de cara.
Vec3 sideTo(const Scene& scene, const Vec3& point) {
	const Vec3 way = point - scene.camera.eye;
	const double away = std::max(std::hypot(way[0], way[2]), 1e-6);
	return {-way[2] / away, 0, way[0] / away};
}

// Una palanca: una caja en el suelo, con su ranura, y el brazo, que acaba en una bola del color de su puerta dentro de su forma. Al tirar cae
// al otro lado. Sin gravedad, flota a media altura.
void addLever(Scene& scene, const Session& session, const Lock& lock, int number, double time) {
	const Color3& color = palette::kLocks[lock.color];
	const Vec3 base = session.leverPosition(number) - Vec3{0, session.hasGravity() ? 0.45 : 0.2, 0};
	const double light = std::max(brightnessAt(session, lock.keyCell), 0.3); // a oscuras se adivina
	const Color3 metal = scale(palette::kLeverBox, light);
	scene.addBlock(base, {0.13, 0.05, 0.07}, metal);
	scene.addBlock(base + Vec3{0, 0.05, 0}, {0.09, 0.004, 0.02}, scale(metal, 0.15));
	// Va más deprisa que la puerta. Si se va a cerrar, vuelve poco a poco a su sitio, como un temporizador.
	const double pulled = lock.isCounting() ? std::min(1.6 * lock.openness, lock.closeLeft / lock.openSeconds) : 1.6 * lock.openness;
	const double lean = 0.75 * (1 - 2 * std::min(1.0, pulled));
	const Vec3 tip = base + Vec3{-0.3 * std::sin(lean), 0.05 + 0.3 * std::cos(lean), 0};
	scene.addLine(base + Vec3{0, 0.05, 0}, tip, metal, 14);
	const Color3 paint = lock.isOpen ? scale(color, 0.55) : color;
	scene.addGem(tip, lock.isOpen ? 0.05 : 0.055 + 0.01 * std::sin(time * 4), 0, paint);
	addLockShape(scene, tip, sideTo(scene, tip) * 0.1, {0, 0.1, 0}, lock.color, paint, 5);
}

// Una diana sobre su poste, siempre de cara, del color y de la forma de su puerta. Al darle, cae hacia atrás y se apaga.
void addTarget(Scene& scene, const Session& session, const Lock& lock, int number, double time) {
	constexpr double kRadius = 0.17;
	constexpr int kRings = 6;
	const double light = std::max(brightnessAt(session, lock.keyCell), 0.6); // a oscuras también se ve
	const Color3 color = scale(palette::kLocks[lock.color], lock.isOpen ? 0.45 : 1.05 + 0.15 * std::sin(time * 4));
	const double gap = lock.color == 2 ? 0.2 : 1; // la de la puerta blanca alterna con gris oscuro
	const Color3 other = scale(palette::kTargetWhite, gap * (lock.isOpen ? 0.45 * light : light));
	const Vec3& center = session.leverPosition(number);
	const Vec3 side = sideTo(scene, center);
	const Vec3 back = {side[2], 0, -side[0]};
	const double lean = 1.45 * std::min(1.0, 1.6 * lock.openness);
	const Vec3 up = Vec3{0, std::cos(lean), 0} + back * std::sin(lean);
	const Vec3 hinge = center - Vec3{0, kRadius, 0};
	if (session.hasGravity()) {
		scene.addLine({center[0], std::floor(center[1]) + 0.02, center[2]}, hinge, scale(palette::kLeverBox, light), 9);
	}
	for (int ring = 0; ring < kRings; ++ring) { // dos aros de cada color, para que no se vea lo de detrás
		const double radius = kRadius * (ring + 0.6) / kRings;
		addLockShape(scene, hinge + up * kRadius, side * radius, up * radius, lock.color, ring / 2 % 2 == 0 ? color : other, 16);
	}
}

void addKeys(Scene& scene, const Session& session, double time, const CellFilter& isShown) {
	for (std::size_t i = 0; i < session.locks().size(); ++i) {
		const Lock& lock = session.locks()[i];
		if (lock.isTarget && isShown(lock.keyCell)) {
			addTarget(scene, session, lock, static_cast<int>(i), time);
		} else if (lock.isLever && isShown(lock.keyCell)) {
			addLever(scene, session, lock, static_cast<int>(i), time);
		} else if (!lock.hasKey && isShown(lock.keyCell)) {
			addKey(scene, middleOf(session.layout(), lock.keyCell) + Vec3{0, session.layout().isLow(lock.keyCell) ? 0.03 : 0, 0}, time, lock.color);
		}
	}
}

// Un teletransporte: aros de luz que suben desde el suelo, girando, dentro de un círculo.
void addTeleports(Scene& scene, const Session& session, double time, const CellFilter& isShown) {
	constexpr int kRings = 5;
	constexpr double kRadius = 0.3;
	for (int color = 0; color < kMaxTeleports; ++color) {
		const TeleportPlan& pair = session.blueprint().teleports[color];
		for (const int cell : {pair.one, pair.other}) {
			if (!pair.isWhole() || !isShown(cell)) {
				continue;
			}
			const Color3& paint = palette::kTeleports[color];
			const Vec3 floor = centerOf(session.maze().cellOf(cell)) - Vec3{0, 0.48, 0};
			for (const double radius : {kRadius + 0.05, 0.1}) {
				scene.addRing(floor, {radius, 0, 0}, {0, 0, radius}, paint, 6);
			}
			for (int ring = 0; ring < kRings; ++ring) {
				const double rise = std::fmod(0.4 * time + static_cast<double>(ring) / kRings, 1.0);
				const double radius = kRadius * (1 - 0.35 * rise);
				scene.addRing(floor + Vec3{0, 0.9 * rise, 0}, {radius, 0, 0}, {0, 0, radius}, scale(paint, 1.1 * (1 - rise)), 5);
			}
			for (int ray = 0; ray < 4; ++ray) {
				const double angle = 1.5 * time + ray * 1.5708;
				const Vec3 side = {kRadius * std::cos(angle), 0, kRadius * std::sin(angle)};
				scene.addLine(floor + side * 0.35, floor + side, paint, 5);
			}
		}
	}
}

// El hueco que tapa la puerta de ese lado de la celda.
Panel panelOf(const Session& session, int cell, int direction) {
	Panel panel = panelAt(session.maze(), cell, direction);
	if (session.hasGravity() && panel.axis == 1) {
		panel.from = {kHatchFrom, kHatchFrom};
		panel.to = {kHatchTo, kHatchTo};
	}
	return panel;
}

void addDoors(Scene& scene, const Session& session) {
	for (const Lock& lock : session.locks()) {
		if (lock.openness < 1) {
			const Scene::DoorStyle style = lock.isTarget ? Scene::DoorStyle::Target : lock.isTimed() ? Scene::DoorStyle::Timed : lock.isLever ? Scene::DoorStyle::Remote : Scene::DoorStyle::Locked;
			scene.doors.push_back({panelOf(session, lock.cell, lock.direction), palette::kLocks[lock.color], lock.openness, style, 1, lock.color});
		}
	}
	for (const Door& door : session.doors()) {
		if (door.openness >= 1) {
			continue;
		}
		// De madera o de metal, según las paredes. Entre dos plantas es una tapa.
		const Material material = session.blueprint().materials[door.cell];
		const bool isLid = axisOf(door.direction) == 1;
		const bool isWood = material == Material::Wood || material == Material::Plain || material == Material::Castle || material == Material::Field || material == Material::Hotel || material == Material::Marble || (material == Material::Brick && !isLid);
		const Panel panel = panelOf(session, door.cell, door.direction);
		// La luz, la del lado desde el que se mira.
		const bool isBeyond = scene.camera.eye[panel.axis] > panel.corner[panel.axis]; // las direcciones de Door van a más
		const int side = isBeyond ? session.layout().neighborOf(door.cell, door.direction) : door.cell;
		scene.doors.push_back({
			panel,
			isWood ? palette::kWoodDoor : isLid ? palette::kLid : palette::kMetalDoor,
			door.openness,
			isWood ? Scene::DoorStyle::Wood : Scene::DoorStyle::Metal,
			brightnessAt(session, side),
		});
	}
	for (const Secret& secret : session.secrets()) {
		scene.secrets.push_back({secret.openness, secret.isCracked});
	}
	for (const Shutter& shutter : session.shutters()) {
		scene.secrets.push_back({shutter.openness, false});
	}
}

void addWindows(Scene& scene, const Session& session) {
	scene.sky = skyOf(session.blueprint());
	scene.hasOutdoors = hasOutdoors(session.blueprint().materials);
	scene.ground = groundOutside(session.blueprint());
	scene.land = session.blueprint().land;
	for (const Window& window : session.windows()) {
		const Panel wall = panelAt(session.layout(), window.cell, window.direction);
		// La luz del vidrio, la del lado desde el que se mira.
		const bool isHigher = scene.camera.eye[wall.axis] > wall.corner[wall.axis];
		const bool isHere = isHigher != (signOf(window.direction) > 0);
		const int side = isHere || window.isOutside ? window.cell : session.layout().neighborOf(window.cell, window.direction);
		scene.panes.push_back({windowIn(wall), window.isOutside && !scene.hasOutdoors, window.glass, brightnessAt(session, side)}); // con zonas al aire libre, el paisaje ya está alrededor
	}
}

// Los espejos y los charcos que están cerca. De los que están a la vista se dibuja el reflejo: hay que saber cuáles son, porque
// cada uno es dibujar el laberinto otra vez.
void addMirrors(Scene& scene, const Session& session) {
	constexpr double kMirrorRange = 12;
	constexpr double kReflectionRange = 9;
	const Vec3& eye = scene.camera.eye;
	const auto add = [&](Mirror mirror, int cell) {
		const double range = length(mirror.center - eye);
		if (isFar(scene, mirror.center, kMirrorRange) || distanceTo(mirror, eye) <= 0) {
			return;
		}
		mirror.light = brightnessAt(session, cell);
		// Basta con ver un trozo: se prueba con puntos repartidos por todo el cristal. El agua tóxica es opaca, y no refleja.
		constexpr double kSpots[] = {-0.95, -0.5, 0, 0.5, 0.95};
		for (const double along : kSpots) {
			for (const double across : kSpots) {
				mirror.isInSight = mirror.isInSight || (!mirror.isToxic && range < kReflectionRange && isInSight(session.walls(), session.hasGravity(), eye, pointOn(mirror, along, across)));
			}
		}
		scene.mirrors.push_back(mirror);
	};
	for (const Prop& prop : session.reflectors()) {
		Mirror mirror = mirrorOf(session.layout(), prop);
		const std::vector<FragileProp>& fragile = session.fragileProps();
		mirror.isBroken = std::any_of(fragile.begin(), fragile.end(), [&](const FragileProp& other) { return other.isBroken && other.prop == prop; });
		add(mirror, prop.cell);
	}
	for (int cell = 0; cell < session.layout().cellCount(); ++cell) {
		if (isShallow(session.now().waters[cell])) {
			add(pondIn(session.layout(), session.now().waters, cell, session.waterRise(cell)), cell);
		}
	}
}

// Los que están en un estanque, hundidos: el suelo les tapa los pies. Si el agua ha subido, los tapa ella.
void sinkFigures(std::vector<Figure>& figures, const Session& session) {
	for (Figure& figure : figures) {
		const Vec3 inside = {figure.stance.position[0], std::max(0.0, figure.stance.position[1]), figure.stance.position[2]};
		const bool isStanding = !figure.isFloating && !figure.isOnFace && figure.kind != FigureKind::Item && figure.kind != FigureKind::Player && figure.kind != FigureKind::Ghost;
		if (const int cell = session.layout().indexAt(inside); isStanding && isShallow(session.now().waters[cell])) {
			figure.stance.position[1] -= std::max(0.0, kWadeDepth - session.waterRise(cell));
		}
	}
}

// Quien va por un pasadizo bajo, o está a punto de entrar, se encoge. Y quien no cabe de pie entre el suelo y el techo, un poco.
void stoopFigures(std::vector<Figure>& figures, const Session& session) {
	constexpr double kLowRoom = 0.42;
	constexpr double kStart = 0.3; // a qué distancia de la boca empieza a agacharse
	const Maze& maze = session.layout();
	for (Figure& figure : figures) {
		if ((maze.lows.empty() && maze.raises.empty() && maze.drops.empty()) || figure.isFloating || figure.isOnFace || figure.kind == FigureKind::Item || figure.kind == FigureKind::Player) {
			continue;
		}
		const int here = maze.indexAt(figure.stance.position);
		const Vec3 place = maze.unbent(figure.stance.position);
		double closeness = maze.isLow(here) ? 1 : 0;
		double ceiling = maze.isLow(here) ? 1 : maze.ceilingOf(here);
		for (const int direction : {East, West, South, North}) {
			const int axis = axisOf(direction);
			if (!maze.hasLink(here, direction)) {
				continue;
			}
			const int beyond = maze.neighborOf(here, direction);
			const double along = place[axis] - std::floor(place[axis]);
			const double nearness = 1 - (signOf(direction) > 0 ? 1 - along : along) / kStart;
			if (maze.isLow(beyond)) {
				closeness = std::max(closeness, nearness);
			} else {
				ceiling = std::min(ceiling, maze.ceilingOf(here) - (maze.ceilingOf(here) - maze.ceilingOf(beyond)) * std::max(0.0, nearness));
			}
		}
		const bool hasCeiling = !session.walls().hasAir(here, Up); // sobre una tarima, a los más altos les falta algo
		figure.headroom = std::min(1 - (1 - kLowRoom) * closeness, hasCeiling ? ceiling - maze.raiseUnder(figure.stance.position) : 1);
	}
}

// A lo que está al aire libre le da la luz del día, y no la de su celda.
void lightOutdoors(Scene& scene, const Session& session) {
	if (!scene.hasOutdoors) {
		return;
	}
	const Maze& maze = session.layout();
	const auto isOutside = [&](const Vec3& point) { return session.isOutdoors(maze.indexAt(point)); };
	const bool isEyeOutside = isOutside(scene.camera.eye);
	for (std::vector<Figure>* figures : {&scene.figures, &scene.reflectedFigures}) {
		for (Figure& figure : *figures) {
			if (figure.isOnFace ? isEyeOutside : isOutside(figure.stance.position)) { // lo que se lleva en la mano, como quien lo lleva
				figure.light = kDaylight;
			}
		}
	}
	for (Mirror& mirror : scene.mirrors) {
		Vec3 front = mirror.center;
		front[mirror.axis] += 0.1 * mirror.side;
		if (isOutside(front)) {
			mirror.light = kDaylight;
		}
	}
	for (Scene::Door& door : scene.doors) {
		// La cara de la puerta que se ve es la del lado de los ojos.
		Vec3 front = centerOf(door.panel.corner);
		front[door.panel.axis] += scene.camera.eye[door.panel.axis] > door.panel.corner[door.panel.axis] ? 0 : -1;
		if (isOutside(front)) {
			door.light = kDaylight;
		}
	}
}

// La dirección de la malla más parecida a esa.
int directionOf(const Vec3& way) {
	int best = 0;
	for (int direction = 1; direction < kDirectionCount; ++direction) {
		best = signOf(direction) * way[axisOf(direction)] > signOf(best) * way[axisOf(best)] ? direction : best;
	}
	return best;
}

// Las personas que juegan. A la que mira, solo en los espejos. A quien nadie puede ver tampoco se le ve el reflejo, pero las demás sí la
// adivinan.
// Con `isOutside` no se mira por los ojos de quien juega: se le ve como a las demás personas, salvo desde muy cerca.
void addPlayers(Scene& scene, const Session& session, double blend, bool isOutside) {
	constexpr double kStrideSpeed = 1.2; // celdas por segundo a las que ya da pasos enteros
	constexpr double kTooClose = 0.3;	 // al empezar están casi en el mismo sitio, y taparía toda la vista
	constexpr double kPainSeconds = 0.3;
	for (int number = 0; number < session.playerCount(); ++number) {
		const Player& player = session.player(number);
		const bool isSelf = number == session.watched();
		const bool isUnseen = isSelf ? session.isUnseen() : player.powerLeft[static_cast<int>(Power::Invisibility)] > 0;
		const Vec3 position = session.bodyAt(number, blend);
		const bool isTooClose = length(player.positionAt(blend) - scene.camera.eye) < kTooClose;
		const bool isMirrored = isSelf && (!isOutside || isTooClose); // solo sale en los espejos
		if (player.isAway() || (isSelf ? isUnseen : isTooClose)) {
			continue;
		}
		if (!isSelf && session.isVersus() && scene.walls == WallView::Mesh && !isPersonInSight(session.walls(), session.hasGravity(), scene.camera.eye, player.positionAt(blend))) {
			continue; // con la malla se ve lo que hay detrás de las paredes: a quien se busca, no
		}
		const double speed = length(player.positionAt(1) - player.positionAt(0)) / kStepSeconds;
		const bool isShooting = player.shotAge < kFlashSeconds && traitsOf(player.weapon).reach == 0;
		const double glow = player.isFlashlightOn ? 0.45 : 0.12; // con la linterna encendida se ve de lejos
		if (!isMirrored && player.isFlashlightOn) {
			scene.flashlight = isSelf ? 0 : scene.flashlight; // la suya ya no alumbra desde la cámara
			addBeam(scene, session, session.listBeam(player.cell, directionOf(basisOf(player.look).forward)), position, player.look);
		}
		(isMirrored ? scene.reflectedFigures : scene.figures).push_back({
			.kind = FigureKind::Player,
			.variant = number + (session.playerCount() > 1 ? 1 : 0),
			.isFloating = !session.hasGravity(),
			.stance = {.position = position, .yaw = player.look.yaw, .walked = player.walked, .stride = std::min(1.0, speed / kStrideSpeed)},
			.isGesturing = isShooting,
			.isInPain = player.hurtAge < kPainSeconds,
			.light = isShooting ? 1 : std::max(roomLightAt(session, player.position), glow),
			.opacity = isUnseen ? 0.35 : player.shield > 0 ? 0.6 : 1,
			.headroom = 1 - 0.55 * player.walker.crouch,
		});
	}
}

// Ese sitio, pero sin acercarse tanto a las paredes de su celda.
Vec3 clearOfWalls(const Maze& walls, const Vec3& position, double margin) {
	const int cell = walls.indexAt(position);
	const Cell corner = walls.cellOf(cell);
	const auto place = [&](int axis, int before, int after) {
		const double least = corner[axis] + (walls.hasLink(cell, before) ? 0 : margin);
		const double most = corner[axis] + 1 - (walls.hasLink(cell, after) ? 0 : margin);
		return std::clamp(position[axis], least, most);
	};
	return {place(0, West, East), position[1], place(2, North, South)};
}

// Las demás personas, donde acaban de caer: se quedan un momento en el suelo y se borran. Ellas ya están en otro sitio.
void addDownfalls(Scene& scene, const Session& session) {
	constexpr double kSeconds = 4;
	constexpr double kFadeSeconds = 0.8;
	constexpr double kSlideSeconds = 0.4; // quien estaba pegado a una pared cae algo hacia dentro: ocupa más que de pie
	for (int number = 0; number < session.playerCount(); ++number) {
		const Downfall& downfall = session.player(number).downfall;
		if (number == session.watched() || downfall.age > kSeconds) {
			continue;
		}
		if (session.isVersus() && scene.walls == WallView::Mesh && !isPersonInSight(session.walls(), session.hasGravity(), scene.camera.eye, downfall.body)) {
			continue; // como de pie (ver addPlayers)
		}
		const Vec3 clear = clearOfWalls(session.walls(), downfall.body, downfall.isBurst ? 0.36 : 0.26);
		const Vec3 body = downfall.body + (clear - downfall.body) * std::min(1.0, downfall.age / kSlideSeconds);
		scene.figures.push_back({
			.kind = FigureKind::Player,
			.variant = number + 1,
			.isFloating = downfall.isAdrift,
			.stance = {.position = body, .yaw = downfall.yaw},
			.isBurst = downfall.isBurst,
			.light = std::max(roomLightAt(session, downfall.body), 0.12),
			.opacity = std::min(1.0, (kSeconds - downfall.age) / kFadeSeconds),
			.age = downfall.age,
		});
		if (!downfall.isBurst && downfall.age < kImpactSeconds) { // el dibujo de reventar ya lleva la suya
			scene.figures.push_back({
				.kind = FigureKind::Impact,
				.variant = 1,
				.isFloating = true,
				.stance = {.position = downfall.body},
				.age = downfall.age,
			});
		}
	}
}

// `isOnMap`: por el medio de las celdas, como el resto del mapa. Si no, por encima de los peldaños.
void addHintPath(Scene& scene, const Session& session, const std::vector<int>& path, const Vec3& offset, double lineWidth, bool isOnMap = false) {
	const Maze& maze = session.layout(); // sin puertas de color: el camino llega al otro lado de la primera
	const auto placeOf = [&](int cell) { return (isOnMap ? centerOf(maze.cellOf(cell)) : maze.middleOf(cell)) + offset; };
	for (std::size_t i = 1; i < path.size(); ++i) {
		if (!maze.areLinked(path[i - 1], path[i])) {
			continue; // un teletransporte: la línea acaba en uno y sigue en el otro
		}
		scene.addLine(placeOf(path[i - 1]), placeOf(path[i]), palette::kHint, lineWidth);
	}
}

// El jugador de la mejor partida, medio transparente. De cerca se va borrando: al empezar están en el mismo sitio.
void addGhost(Scene& scene, const Session& session, const Stance& stance) {
	const double opacity = 0.45 * std::clamp((length(stance.position - scene.camera.eye) - 0.5) / 0.8, 0.0, 1.0);
	if (opacity > 0) {
		scene.figures.push_back({
			.kind = FigureKind::Ghost,
			.isFloating = !session.hasGravity(),
			.stance = stance,
			.opacity = opacity,
		});
	}
}

// En la maqueta: el canto de las paredes, los suelos y los techos que se han cortado y, donde no se puede estar, la roca.
void addCutWalls(Scene& scene, const Session& session) {
	const Maze& maze = session.walls();
	const auto [axis, place] = *scene.cut;
	const int slice = static_cast<int>(place);
	const int wide = axis == 0 ? 2 : 0; // los dos ejes del corte
	const int tall = axis == 1 ? 2 : 1;
	// Una esquina de las celdas, en el corte o un poco por debajo, para que no se corte también. `up` es la parte de la celda que se sube.
	const auto cornerOf = [&](int i, int j, double depth, double up = 0) {
		Vec3 corner = maze.cornerAt(axis == 0 ? slice + 1 : i, axis == 1 ? j : axis == 2 ? slice + 1 : i);
		corner[1] = j + up;
		corner[axis] = place - depth;
		return corner;
	};
	const auto fill = [&](int i, int j, double from, double to) { // de abajo arriba, esa parte de la celda
		const Vec3 corners[] = {cornerOf(i, j, 0.012, from), cornerOf(i + 1, j, 0.012, from), cornerOf(i + 1, axis == 1 ? j + 1 : j, 0.012, to), cornerOf(i, axis == 1 ? j + 1 : j, 0.012, to)};
		const Color3& color = palette::kCutRock;
		for (const int corner : {0, 1, 2, 0, 2, 3}) { // dos triángulos
			const Vec3& point = corners[corner];
			scene.solids.insert(scene.solids.end(), {static_cast<float>(point[0]), static_cast<float>(point[1]), static_cast<float>(point[2]), color[0], color[1], color[2]});
		}
	};
	const auto isRock = [&](int cell) { return cell < 0 || isSolidRock(session, cell); };
	for (int j = 0; j < maze.size[tall]; ++j) {
		for (int i = 0; i < maze.size[wide]; ++i) {
			Cell spot;
			spot[axis] = slice;
			spot[wide] = i;
			spot[tall] = j;
			const int cell = maze.indexOf(spot);
			if (isRock(cell)) {
				fill(i, j, 0, 1);
			} else if (axis != 1) { // un suelo más alto, o un techo más bajo
				const double floor = maze.raiseOf(cell);
				const double ceiling = maze.ceilingOf(cell);
				if (floor > 0) {
					fill(i, j, 0, floor);
					scene.addLine(cornerOf(i, j, 0.004, floor), cornerOf(i + 1, j, 0.004, floor), palette::kCutWall, 2.5);
				}
				if (ceiling < 1) {
					fill(i, j, ceiling, 1);
					scene.addLine(cornerOf(i, j, 0.004, ceiling), cornerOf(i + 1, j, 0.004, ceiling), palette::kCutWall, 2.5);
				}
			}
			for (const int direction : {2 * wide, 2 * wide + 1, 2 * tall, 2 * tall + 1}) {
				const int next = maze.neighborOf(cell, direction);
				const int sign = signOf(direction);
				const bool isRepeated = next >= 0 && sign < 0; // ya la ha puesto la celda de al lado
				const bool isOpen = session.layout().hasLink(cell, direction) || maze.hasLowWall(cell, direction) || maze.hasAir(cell, direction) || maze.opensHall(cell, direction);
				if (!isRepeated && !isOpen && !(isRock(cell) && isRock(next))) {
					const bool isWide = axisOf(direction) == wide;
					const int edge = sign > 0 ? 1 : 0;
					scene.addLine(cornerOf(i + (isWide ? edge : 0), j + (isWide ? 0 : edge), 0.004), cornerOf(i + (isWide ? edge : 1), j + (isWide ? 1 : edge), 0.004), palette::kCutWall, 2.5);
				}
			}
		}
	}
}

} // namespace

bool isSolidRock(const Session& session, int cell) {
	return !session.layout().isInUse(cell) && !session.layout().isHall(cell) && !session.isOutdoors(cell);
}

Scene buildPlayScene(
	const Session& session,
	const std::vector<int>& hint,
	WallView view,
	bool hasReflections,
	double blend,
	double time,
	const std::optional<Stance>& ghost,
	const std::optional<Camera>& outside,
	const std::optional<Cut>& cut
) {
	const Maze& maze = session.maze();
	Scene scene;
	scene.cut = cut;
	scene.hasReflections = hasReflections;
	scene.camera = {session.positionAt(blend), session.look()};
	if (const double rise = session.waterRise(session.currentCell()); rise > 0 && session.isWading()) { // agachado, la cabeza fuera del agua
		scene.camera.eye[1] = std::max(scene.camera.eye[1], session.maze().cellOf(session.currentCell())[1] + rise + 0.04);
	}
	scene.camera = outside.value_or(scene.camera);
	scene.walls = view;
	scene.mazeSize = maze.size;
	scene.exitCell = session.isArena() ? Cell{-9, -9, -9} : maze.cellOf(maze.exit); // en una arena no hay salida
	scene.flashlight = session.isFlashlightOn() ? 1 : 0;
	scene.nightVision = session.seesInDark() ? 0.9 : 0;
	const double battery = session.powerLeft(Power::NightVision);
	scene.goggles = session.seesInDark() && (battery > 4 || std::fmod(battery, 0.5) > 0.2) ? 1 : 0; // al acabarse la batería, parpadean
	scene.dizziness = outside ? 0 : session.dizziness();
	scene.power = powerAt(session.flicker());
	addLooseLamps(scene, session);
	scene.exitLight = session.isExitClosed() ? 0.25 : 1.5 + 0.25 * std::sin(time * 3); // late despacio, para llamar la atención

	addExit(scene, session, time);
	addSecretExit(scene, session, time, [&](int cell) { return session.discovery().hasSeenInside(cell); });
	addCrystals(scene, session, time, showEveryCell);
	addDoors(scene, session);
	addWindows(scene, session);
	addMirrors(scene, session);
	addPlayers(scene, session, blend, outside.has_value());
	std::sort(scene.beams.begin(), scene.beams.end(), [&](const Scene::Beam& a, const Scene::Beam& b) { return length(a.from - scene.camera.eye) < length(b.from - scene.camera.eye); });
	addDownfalls(scene, session);
	addKeys(scene, session, time, showEveryCell);
	addTeleports(scene, session, time, showEveryCell);
	if (!session.hasFlashlight()) {
		addFlashlight(scene, maze.middleOf(session.blueprint().flashlight), time);
	}
	addItems(scene, session, view, time);
	addBarrels(scene, session);
	scene.time = time;
	addFigures(scene, session, blend, time);
	if (ghost && !outside) {
		addGhost(scene, session, *ghost);
	}
	addMissiles(scene, session, blend);
	addTraps(scene, session, blend);
	addCrushers(scene, session, kTrapRange, time);
	addCameras(scene, session, kTrapRange, time);
	addCables(scene, session, kTrapRange);
	addShooting(scene, session);
	addChalk(scene, session, view == WallView::Mesh ? kLadderRangeMesh : 1e6);
	addSpiderlings(scene, session, blend, time);
	sinkFigures(scene.figures, session);
	sinkFigures(scene.reflectedFigures, session);
	stoopFigures(scene.figures, session);
	if (outside) {
		std::erase_if(scene.figures, [](const Figure& figure) { return figure.isOnFace; });
	}
	if (!session.hasGravity()) {
		addThreads(scene, session, blend);
	}
	for (std::size_t i = 0; i < session.guards().size() && !session.isHorde(); ++i) { // allí no tienen nido
		if (session.isSpider(i)) {
			addWebs(scene, session, session.blueprint().guards[i].cell);
		}
	}
	// La estela: por dónde se ha pasado ya. En una foto sobra.
	for (int index = 0; index < maze.cellCount() && !outside; ++index) {
		for (const int direction : {East, Up, South}) { // las otras tres son las mismas, vistas al revés
			if (session.hasCrossed(index, direction)) {
				const Vec3 from = maze.middleOf(index) + kGuideOffset;
				const Vec3 to = maze.middleOf(maze.neighborOf(index, direction)) + kGuideOffset;
				scene.addLine(from, to, palette::kVisited, 1.5);
			}
		}
	}
	addHintPath(scene, session, hint, kGuideOffset, 4);
	if (view == WallView::Mesh) {
		for (const Guard& guard : session.guards()) {
			if (guard.isAlive() && !guard.isUnseen()) {
				addGuardMark(scene, guard, guard.stanceAt(blend).position, time); // aquí se ven a través de las paredes
			}
		}
		addOpenings(scene, session);
	}
	addWindmills(scene, session, time);
	addSnowfall(scene, session, time);
	addSparks(scene, session, time);
	addBubbles(scene, session, time);
	addCurrents(scene, session, time);
	addFountains(scene, session, time);
	addTorches(scene, session, time);
	if (session.hasGravity()) {
		const double range = view == WallView::Mesh ? kLadderRangeMesh : kLadderRange;
		addLadders(scene, session, range);
		addStairEdges(scene, session, range);
		addRaiseEdges(scene, session, range);
		addLifts(scene, session, range);
		addHoists(scene, session, range, time);
		addRafts(scene, session, kLadderRange); // a través de la malla también: solo está en el suelo
	}
	lightOutdoors(scene, session);
	if (cut) {
		addCutWalls(scene, session);
		std::erase_if(scene.panes, [](const Scene::Pane& pane) { return pane.isOutside; });
		scene.nightVision = std::max(scene.nightVision, 0.4); // que lo que está a oscuras también se vea
		scene.scope = 1.25; // y que lo que está lejos no se apague nada
		scene.fade = 0.02;
		scene.mirrorPlane = {0, 0, 0, static_cast<float>(cut->place)}; // la niebla empieza en el corte
		scene.mirrorPlane[cut->axis] = -1;
	}
	return scene;
}

void softenFlashes(Scene& scene, const Session& session) {
	constexpr double kShare = 0.2; // lo que queda de ellos
	scene.flash *= kShare;
	scene.power = softPowerAt(session.age());
	scene.goggles = session.seesInDark() ? 1 : 0; // al acabarse la batería no parpadean: se ve en su barra
	for (Scene::LooseLamp& lamp : scene.looseLamps) {
		lamp.power = softLoosePowerAt(session.age(), lamp.cell);
	}
	for (Scene::GuardLight& light : scene.guardLights) {
		light.strength *= light.strength < 0 ? kShare : 1; // las azules son las del plasma, que se dispara a ráfagas, y las de los cables rotos
	}
	for (Figure& figure : scene.figures) {
		if (figure.kind == FigureKind::Held && session.isFlashing()) {
			figure.light = 0.5;
		}
	}
}

Scene buildMapScene(const Session& session, const Look& look, double distance, MapScope scope, double time, int brightFloor) {
	const Maze& maze = session.maze();
	const Vec3 center = {maze.size[0] / 2.0, maze.size[1] / 2.0, maze.size[2] / 2.0}; // y también medio lado
	Scene scene;
	scene.camera = {center - basisOf(look).forward * distance, look};
	scene.mazeSize = maze.size;
	scene.focus = distance;
	scene.fade = 1.6 / maze.longestSide(); // lo de atrás se apaga: sin eso, es una maraña plana

	const Discovery& discovery = session.discovery();
	const bool showAll = scope != MapScope::Discovered;
	const auto isShown = [&](int cell) { return showAll || discovery.hasSeenInside(cell); };
	const auto isSideShown = [&](int cell, int direction) { return showAll || discovery.knowsSide(maze, cell, direction); };

	scene.addBox(center, center, palette::kFrame, 1.5);
	addExit(scene, session, time); // siempre: para saber hacia dónde hay que ir
	addSecretExit(scene, session, time, isShown);
	addCrystals(scene, session, time, isShown);
	if (!session.hasFlashlight() && isShown(session.blueprint().flashlight)) {
		addFlashlight(scene, maze.middleOf(session.blueprint().flashlight), time);
	}
	for (const Item& item : session.items()) {
		if ((!session.hasTaken(item) || item.kind == ItemKind::Fountain) && isShown(item.cell)) { // una fuente de la que ya ha bebido sigue ahí, apagada
			addItemMark(scene, centerOf(maze.cellOf(item.cell)), item.kind, time, session.hasTaken(item) ? 0.4 : 1);
		}
	}
	for (const Survivor& survivor : session.survivors()) {
		if (!survivor.isFollowing() && isShown(maze.indexAt(survivor.position()))) {
			addItemMark(scene, survivor.position(), ItemKind::Survivor, time);
		}
	}
	for (const Bystander& person : session.bystanders()) {
		if (person.isAlive() && isShown(person.cell())) {
			addItemMark(scene, person.position(), ItemKind::Bystander, time);
		}
	}
	for (const SecurityCamera& camera : session.cameras()) {
		if (!camera.isBroken() && isShown(camera.cell())) {
			addItemMark(scene, centerOf(maze.cellOf(camera.cell())), ItemKind::Camera, time);
		}
	}
	for (const Cable& cable : session.cables()) {
		if (isShown(cable.cell)) {
			addItemMark(scene, centerOf(maze.cellOf(cable.cell)), ItemKind::Cable, time);
		}
	}
	for (const Barrel& barrel : session.barrels()) {
		if (barrel.state != Barrel::State::Gone && isShown(barrel.cell)) {
			addItemMark(scene, centerOf(maze.cellOf(barrel.cell)), ItemKind::Barrel, time);
		}
	}
	// Las llaves y, como un cuadrado de su color con su forma dentro, las puertas cerradas.
	addKeys(scene, session, time, isShown);
	addTeleports(scene, session, time, isShown);
	for (const Lock& lock : session.locks()) {
		if (!lock.isOpen && isSideShown(lock.cell, lock.direction)) {
			addFrame(scene, session, lock.cell, lock.direction, 0.8, palette::kLocks[lock.color], 5);
			const auto at = [&](double side, double up) { return axisOf(lock.direction) == 0 ? pointOn(session, lock.cell, lock.direction, up, side) : pointOn(session, lock.cell, lock.direction, side, up); };
			constexpr double kSize = 0.4;
			addLockShape(scene, at(0, 0), at(kSize, 0) - at(0, 0), at(0, kSize) - at(0, 0), lock.color, palette::kLocks[lock.color], 5);
		}
	}
	for (const ChalkMark& mark : session.chalk()) {
		addChalkMark(scene, mark, 1.5 * kChalkSize, palette::chalkOf(mark.owner, session.playerCount()), 3);
	}
	// Las que no llevan llave, un cuadrado más pequeño.
	for (const Door& door : session.doors()) {
		if (isSideShown(door.cell, door.direction)) {
			addFrame(scene, session, door.cell, door.direction, 0.55, palette::kPlainDoor, 2.5);
		}
	}
	// Las secretas, cuando se han encontrado. Con el truco del mapa, todas. Una agrietada, en cuanto se ve.
	for (const Secret& secret : session.secrets()) {
		if (showAll || secret.isFound || (secret.isCracked && isSideShown(secret.cell, secret.direction))) {
			addFrame(scene, session, secret.cell, secret.direction, 0.55, secret.isCracked ? palette::kCrack : secret.isAmbush ? palette::kAmbush : palette::kSecret, 2.5);
		}
	}
	// Los ascensores, un cuadrado amarillo entre las dos plantas.
	for (const Lift& lift : session.lifts()) {
		if (isSideShown(lift.cell, Up)) {
			addFrame(scene, session, lift.cell, Up, 0.3, palette::kLiftEdge, 4);
		}
	}
	// Los huecos de los montacargas, más grandes y naranjas, y su plataforma.
	for (const Hoist& hoist : session.hoists()) {
		int cell = hoist.cell;
		for (int floor = 0; floor < hoist.floors; ++floor) {
			if (isSideShown(cell, Up)) {
				addFrame(scene, session, cell, Up, 0.5, palette::kHoist, 4);
			}
			cell = maze.neighborOf(cell, Up);
		}
	}
	// Las plataformas que van y vienen: por dónde pasan, y un cuadrado donde están.
	for (const Raft& raft : session.rafts()) {
		if (showAll || std::any_of(raft.row.begin(), raft.row.end(), [&](int cell) { return session.discovery().knows(cell); })) {
			const Vec3 down = {0, -0.3, 0};
			const Vec3 up = Vec3{0, 0.5, 0} + down;
			scene.addLine(centerOf(maze.cellOf(raft.row.front())) + down, centerOf(maze.cellOf(raft.row.back())) + down, palette::kRaft, 3);
			const Vec3 aside = {raft.way[2], 0, raft.way[0]};
			const Vec3 corners[] = {raft.way + aside, raft.way - aside, raft.way * -1 - aside, aside - raft.way};
			for (int corner = 0; corner < 4; ++corner) {
				scene.addLine(raft.center + up + corners[corner] * 0.3, raft.center + up + corners[(corner + 1) % 4] * 0.3, palette::kRaft, 4);
			}
		}
	}
	// Las ventanas, pequeñas y de su color: con vidrio y sin él.
	for (const Window& window : session.windows()) {
		if (isSideShown(window.cell, window.direction)) {
			addFrame(scene, session, window.cell, window.direction, 0.4, window.glass == Window::Glass::Whole ? palette::kGlass : palette::kOpenWindow, 2);
		}
	}
	// Los lanzaclavos, un cuadrado en su pared y una línea hacia donde disparan.
	for (const Trap& trap : session.traps()) {
		if (isSideShown(trap.cell, oppositeOf(trap.direction))) {
			addFrame(scene, session, trap.cell, oppositeOf(trap.direction), 0.35, palette::kTrap, 2.5);
			Vec3 wall = centerOf(maze.cellOf(trap.cell));
			wall[axisOf(trap.direction)] -= 0.5 * signOf(trap.direction);
			Vec3 tip = wall;
			tip[axisOf(trap.direction)] += 0.3 * signOf(trap.direction);
			scene.addLine(wall, tip, palette::kTrap, 2.5);
		}
	}
	// Las prensas, un cuadrado en su techo y otro en su suelo.
	for (const Crusher& crusher : session.crushers()) {
		if (showAll || discovery.knows(crusher.cell)) {
			addFrame(scene, session, crusher.cell, Up, 0.42, palette::kCrusher, 3);
			addFrame(scene, session, crusher.cell, Down, 0.42, palette::kCrusher, 1.5);
		}
	}
	// Los pasadizos bajos, unas tablas encima.
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (session.layout().isLow(cell) && (showAll || discovery.knows(cell))) {
			for (const double along : {-0.24, -0.08, 0.08, 0.24}) {
				const Vec3 board = centerOf(maze.cellOf(cell)) + Vec3{along, kLowHeight - 0.35, 0};
				scene.addLine(board - Vec3{0, 0, 0.22}, board + Vec3{0, 0, 0.22}, palette::kLow, 2.5);
			}
		}
	}
	// Los suelos elevados, un cuadro a su altura.
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (maze.raiseAt(cell) > 0 && (showAll || discovery.knows(cell))) {
			scene.addBox(centerOf(maze.cellOf(cell)) + Vec3{0, maze.raiseOf(cell) - 0.5, 0}, {0.44, 0, 0.44}, palette::kRaises[maze.raiseAt(cell) - 1], 2.5);
		}
	}
	// Y los techos que han bajado, lo mismo.
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (maze.dropAt(cell) > 0 && (showAll || discovery.knows(cell))) {
			scene.addBox(centerOf(maze.cellOf(cell)) + Vec3{0, maze.ceilingOf(cell) - 0.5, 0}, {0.4, 0, 0.4}, palette::kDrops[maze.dropAt(cell) - 1], 2.5);
		}
	}
	// Las salas altas, el borde de su hueco a la altura de cada planta.
	const Maze& plan = session.blueprint().layout;
	for (int cell = 0; cell < maze.cellCount() && !plan.halls.empty(); ++cell) {
		for (const int direction : {East, West, South, North}) {
			const int beyond = plan.neighborOf(cell, direction);
			if (plan.isHollow(cell) && (beyond < 0 || !plan.isHollow(beyond)) && (showAll || discovery.knows(cell))) {
				Vec3 middle = centerOf(maze.cellOf(cell)) - Vec3{0, 0.5, 0};
				middle[axisOf(direction)] += 0.5 * signOf(direction);
				const Vec3 along = axisOf(direction) == 0 ? Vec3{0, 0, 0.5} : Vec3{0.5, 0, 0};
				scene.addLine(maze.bent(middle - along), maze.bent(middle + along), palette::kHall, 2.5);
			}
		}
	}
	// Los vigilantes solo salen en el mapa cuando pasan por lo ya explorado o, aguantando oleadas, siempre.
	for (const Guard& guard : session.guards()) {
		if (guard.isAlive() && (showAll || session.isHorde() || (!guard.isUnseen() && session.hasVisited(maze.indexAt(guard.position()))))) {
			addGuardMark(scene, guard, guard.position(), time);
		}
	}

	const int current = session.currentCell();
	const bool hasZones = session.blueprint().hasZones();
	for (int index = 0; index < maze.cellCount(); ++index) {
		if ((!showAll && !discovery.knows(index)) || plan.isHollow(index)) {
			continue;
		}
		const Vec3 from = centerOf(maze.cellOf(index));
		const bool isBright = brightFloor < 0 || maze.cellOf(index)[1] == brightFloor;
		const Light lit = session.plannedLights()[index]; // lo que está a oscuras, también en el mapa
		const double light = lit == Light::Lit ? 1 : lit == Light::Dark ? 0.4 : 0.7;
		const auto shade = [&](const Color3& color) { return scale(color, (isBright ? 1 : 0.42) * light); };
		if (scope == MapScope::WithRest && !discovery.knows(index)) {
			// Lo que no ha visto, en gris.
			scene.addPoint(from, palette::kUnseen, 0.08);
			for (int direction = 0; direction < kDirectionCount; ++direction) {
				if (maze.hasLink(index, direction)) {
					scene.addLine(from, (from + centerOf(maze.cellOf(maze.neighborOf(index, direction)))) * 0.5, palette::kUnseen, 2);
				}
			}
			continue;
		}
		if (maze.linkCount(index) == 0) {
			scene.addPoint(from, shade(palette::kPassage), 0.07); // en el editor: aún no lleva a ningún sitio
		} else if (hasZones) {
			scene.addPoint(from, shade(palette::kMaterials[static_cast<int>(session.blueprint().materials[index])]), isBright ? 0.24 : 0.12);
		} else {
			scene.addPoint(from, shade(session.hasVisited(index) ? palette::kVisited : palette::kPassage), 0.12);
		}
		if (session.now().burning[index]) {
			scene.addPoint(from - Vec3{0, 0.3, 0}, shade(palette::kFire), 0.2);
		}
		if (const Water water = session.now().waters[index]; isShallow(water)) {
			scene.addPoint(from - Vec3{0, 0.3, 0}, shade(palette::waterColor(water)), 0.2);
		} else if (isDeep(water)) {
			scene.addPoint(from, shade(palette::waterColor(water)), 0.34);
		}
		if (const int direction = session.now().currents[index]; direction >= 0) { // una flecha, al lado de la celda
			Vec3 way = {0, 0, 0};
			way[axisOf(direction)] = signOf(direction);
			const Vec3 aside = axisOf(direction) == 1 ? Vec3{0.12, 0, 0} : Vec3{0, 0.12, 0};
			const Vec3 middle = from + aside * 2.5;
			scene.addLine(middle - way * 0.3, middle + way * 0.3, shade(palette::kBubble), 3);
			for (const double side : {-1.0, 1.0}) {
				scene.addLine(middle + way * 0.3, middle + way * 0.12 + aside * side, shade(palette::kBubble), 3);
			}
		}
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (!maze.hasLink(index, direction) || !(showAll || discovery.hasSeen(index, direction))) {
				continue;
			}
			const Vec3 to = centerOf(maze.cellOf(maze.neighborOf(index, direction)));
			// Cada celda pinta su mitad del pasillo. Así, un paso por el que no se ha mirado queda como un cabo suelto.
			const Vec3 middle = (from + to) * 0.5;
			if (session.hasCrossed(index, direction)) {
				scene.addLine(from, middle, shade(palette::kVisited), 5);
			} else if (index == current && scope != MapScope::Everything) {
				scene.addLine(from, middle, palette::kNearby, 4);
			} else {
				scene.addLine(from, middle, shade(palette::kPassage), 3);
			}
		}
	}
	if (session.isHintVisible()) {
		addHintPath(scene, session, session.hintPath(), {0, 0, 0}, 7, true);
	}
	return scene;
}

double mapPitchFor(const Maze& maze) {
	const bool isFlat = maze.size[1] * 3 <= std::min(maze.size[0], maze.size[2]);
	return isFlat ? -1.0 : -0.4;
}

} // namespace meshmaze
