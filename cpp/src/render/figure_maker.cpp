#include "render/figure_maker.h"

#include "render/shape.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace meshmaze {

namespace {

constexpr double kPi = std::numbers::pi;

// En los ejes de una figura, x es su derecha, y es arriba y z, hacia delante.

// Dónde se une cada pieza al tronco, y la altura del tronco sobre el suelo.
constexpr double kHipHeight = 0.25;
constexpr Vec3 kExplorerNeck = {0, 0.2, 0};
constexpr Vec3 kExplorerShoulder = {0.078, 0.15, 0}; // la derecha; la izquierda, con la x cambiada
constexpr Vec3 kExplorerHip = {0.032, 0, 0};
constexpr double kArmLength = 0.155;
constexpr Vec3 kRobotNeck = {0, 0.215, 0};
constexpr Vec3 kRobotShoulder = {0.106, 0.16, 0};
constexpr double kCatHeight = 0.12;
constexpr Vec3 kCatNeck = {0, 0.045, 0.095};
constexpr Vec3 kCatFront = {0.026, -0.01, 0.07};
constexpr Vec3 kCatHind = {0.026, -0.01, -0.07};
constexpr Vec3 kCatTail = {0, 0.02, -0.092};
constexpr Vec3 kGuardNeck = {0, 0.135, 0};
constexpr Vec3 kGuardShoulder = {0.125, 0.07, 0};
constexpr Vec3 kGuardRing = {0, -0.1, 0};

constexpr Color kDark = {0.05, 0.05, 0.07};
constexpr Color kSteel = {0.55, 0.58, 0.63};
constexpr Color kLeather = {0.36, 0.22, 0.12};

// ---------------------------------------------------------------------------------------------
// Formas
// ---------------------------------------------------------------------------------------------

// Añade piezas a la lista de vértices de una figura.
class FigureBuilder {
public:
	explicit FigureBuilder(std::vector<float>& values) : m_values(values) {}

	Shape part(FigurePart part, const Frame& frame = {}) { return Shape(m_values, frame, {static_cast<float>(part), 0}); }
	Shape glow(FigurePart part) { return Shape(m_values, {}, {static_cast<float>(part), 1}); } // con luz propia

private:
	std::vector<float>& m_values;
};

// Una mochila de dos cohetes, para moverse sin gravedad. `y` es la altura de sus toberas.
void addJetpack(FigureBuilder& figure, double y, double z, double size) {
	for (const double x : {-0.45 * size, 0.45 * size}) {
		figure.part(Trunk).lathe({x, y, z}, {
			{{0.28 * size, 0}, {0.36 * size, 0.2 * size}, shade(kSteel, 0.6)},
			{{0.36 * size, 0.2 * size}, {0.36 * size, 1.4 * size}, kSteel},
			{{0.36 * size, 1.4 * size}, {0, 1.8 * size}, {0.85, 0.3, 0.15}},
		}, false, 10);
		figure.glow(Trunk).lathe({x, y, z}, {{{0, -0.9 * size}, {0.24 * size, 0}, {0.4, 0.75, 1}}}, false, 8);
	}
}

void buildExplorer(FigureBuilder& figure, int variant, bool isFloating) {
	constexpr Color kCoats[] = {{0.2, 0.44, 0.75}, {0.24, 0.52, 0.3}, {0.82, 0.58, 0.16}};
	constexpr Color kScarves[] = {{0.95, 0.75, 0.25}, {0.9, 0.5, 0.2}, {0.2, 0.55, 0.6}};
	constexpr Color kSkins[] = {{0.9, 0.7, 0.55}, {0.55, 0.36, 0.25}, {0.78, 0.56, 0.4}};
	constexpr Color kTrousers = {0.38, 0.33, 0.27};
	constexpr Color kHat = {0.55, 0.4, 0.24};
	const Color coat = kCoats[variant];
	const Color scarf = kScarves[variant];
	const Color skin = kSkins[variant];

	figure.part(Trunk).lathe({0, 0, 0}, {
		{{0.03, -0.03}, {0.058, -0.01}, kTrousers},
		{{0.058, -0.01}, {0.06, 0.02}, kTrousers},
		{{0.063, 0.02}, {0.063, 0.036}, kLeather},
		{{0.06, 0.036}, {0.068, 0.12}, coat},
		{{0.068, 0.12}, {0.056, 0.17}, coat},
		{{0.05, 0.168}, {0.05, 0.195}, scarf},
		{{0.05, 0.195}, {0.02, 0.2}, shade(scarf, 0.8)},
	});
	figure.part(Trunk).box({0, 0.028, 0.063}, {0.012, 0.01, 0.004}, 0, {0.85, 0.7, 0.3}); // la hebilla
	if (isFloating) {
		addJetpack(figure, 0.03, -0.085, 0.07);
	} else {
		figure.part(Trunk).box({0, 0.095, -0.088}, {0.05, 0.06, 0.03}, 0, kLeather);
		figure.part(Trunk).box({0, 0.075, -0.122}, {0.03, 0.025, 0.008}, 0, shade(kLeather, 1.3));
		figure.part(Trunk).box({0, 0.172, -0.085}, {0.058, 0.018, 0.02}, 0, scarf); // la manta enrollada
	}

	// La cara mira hacia +z.
	const Vec3 face = {0, 0.055, isFloating ? 0.026 : 0.0};
	Shape head = figure.part(Head);
	head.ball(face, {0.05, 0.056, 0.05}, skin);
	for (const double x : {-0.019, 0.019}) {
		head.box(face + Vec3{x, 0.004, 0.047}, {0.006, 0.01, 0.004}, 0, kDark);
	}
	head.box(face + Vec3{0, -0.012, 0.052}, {0.006, 0.006, 0.006}, 0, shade(skin, 0.85));
	if (isFloating) {
		head.ball({0, 0.06, -0.006}, {0.07, 0.07, 0.064}, {0.88, 0.9, 0.93}); // un casco abierto por delante
		head.box({0, 0.128, -0.004}, {0.008, 0.006, 0.05}, 0, coat);
	} else {
		head.lathe({0, 0, 0}, {
			{{0.05, 0.082}, {0.098, 0.08}, shade(kHat, 0.7)},
			{{0.098, 0.08}, {0.098, 0.086}, kHat},
			{{0.098, 0.086}, {0.056, 0.092}, kHat},
			{{0.056, 0.092}, {0.054, 0.106}, coat},
			{{0.054, 0.106}, {0.044, 0.138}, kHat},
			{{0.044, 0.138}, {0, 0.142}, shade(kHat, 1.1)},
		});
	}

	for (const FigurePart arm : {ArmLeft, ArmRight}) {
		Shape shape = figure.part(arm);
		shape.ball({0, 0, 0}, {0.025, 0.025, 0.025}, coat);
		shape.lathe({0, 0, 0}, {{{0.016, -0.135}, {0.022, 0}, coat}}, false, 8);
		shape.ball({0, -kArmLength + 0.005, 0}, {0.019, 0.022, 0.019}, skin);
		shape.box({0, -kArmLength - 0.022, 0}, {0.006, 0.016, 0.006}, 0, skin); // el dedo con el que señala
	}
	for (const FigurePart leg : {LegLeft, LegRight}) {
		Shape shape = figure.part(leg);
		shape.lathe({0, 0, 0}, {{{0.021, -0.2}, {0.029, 0}, kTrousers}, {{0.026, -0.21}, {0.026, -0.17}, kLeather}}, false, 8);
		shape.box({0, -0.23, 0.014}, {0.023, 0.02, 0.04}, 0, shade(kLeather, 0.75));
	}

	// El farol, que cuelga de la mano: a oscuras se le ve venir.
	figure.part(Spinner).lathe({0, 0, 0}, {
		{{0.002, -0.02}, {0.002, 0}, kSteel},
		{{0.02, -0.026}, {0, -0.016}, kSteel},
		{{0, -0.075}, {0.02, -0.07}, kSteel},
	}, false, 8);
	figure.glow(Spinner).lathe({0, 0, 0}, {{{0.015, -0.07}, {0.015, -0.026}, {1, 0.8, 0.4}}}, false, 8);
}

void buildRobot(FigureBuilder& figure, int variant, bool isFloating) {
	constexpr Color kStripes[] = {{0.12, 0.65, 0.65}, {0.95, 0.7, 0.15}, {0.55, 0.4, 0.85}};
	constexpr Color kWhite = {0.86, 0.88, 0.9};
	const Color stripe = kStripes[variant];
	figure.part(Trunk).lathe({0, 0, 0}, {
		{{0, 0.016}, {0.088, 0.016}, kDark},
		{{0.088, 0.016}, {0.104, 0.045}, {0.2, 0.21, 0.24}},
		{{0.104, 0.045}, {0.11, 0.1}, kWhite},
		{{0.11, 0.1}, {0.11, 0.125}, stripe},
		{{0.11, 0.125}, {0.096, 0.2}, kWhite},
		{{0.096, 0.2}, {0.05, 0.216}, kSteel},
		{{0.05, 0.216}, {0, 0.216}, kDark},
	}, false, 18);
	figure.part(Trunk).box({0, 0.162, 0.096}, {0.034, 0.018, 0.012}, 0, kDark);
	for (const int i : {-1, 0, 1}) {
		figure.glow(Trunk).box({i * 0.018, 0.162, 0.109}, {0.005, 0.005, 0.002}, 0, i == 0 ? Color{0.4, 1, 0.5} : stripe);
	}

	Shape head = figure.part(Head);
	head.lathe({0, 0, 0}, {{{0.035, 0}, {0.035, 0.025}, shade(kSteel, 0.6)}}, false, 10);
	head.ball({0, 0.065, 0}, {0.078, 0.058, 0.07}, kWhite);
	head.ball({0, 0.066, 0.014}, {0.068, 0.032, 0.064}, kDark); // la pantalla de la cara
	for (const double x : {-0.026, 0.026}) {
		figure.glow(Head).box({x, 0.068, 0.07}, {0.011, 0.014, 0.006}, 0, {0.45, 0.95, 1});
	}
	head.lathe({0, 0, 0}, {{{0.004, 0.115}, {0.003, 0.165}, kSteel}}, false, 6);
	figure.glow(Head).ball({0, 0.172, 0}, {0.01, 0.01, 0.01}, stripe);

	for (const FigurePart arm : {ArmLeft, ArmRight}) {
		Shape shape = figure.part(arm);
		shape.ball({0, 0, 0}, {0.02, 0.02, 0.02}, kSteel);
		shape.lathe({0, 0, 0}, {{{0.01, -0.075}, {0.012, 0}, kSteel}}, false, 8);
		shape.ball({0, -0.085, 0}, {0.017, 0.017, 0.017}, stripe);
	}
	// Las escobillas con las que barre o, flotando, la hélice.
	Shape blades = figure.part(Spinner);
	for (const double angle : {0.0, kPi / 2}) {
		if (isFloating) {
			blades.box({0, 0, 0}, {0.13, 0.002, 0.013}, angle, stripe);
		} else {
			blades.box({0, 0.01, 0}, {0.128, 0.008, 0.012}, angle, {0.8, 0.68, 0.35});
		}
	}
}

void buildCat(FigureBuilder& figure, int variant, bool isFloating) {
	constexpr Color kFurs[] = {{0.88, 0.52, 0.2}, {0.5, 0.52, 0.56}, {0.13, 0.13, 0.15}};
	constexpr Color kPaws[] = {{0.97, 0.92, 0.84}, {0.92, 0.92, 0.92}, {0.95, 0.95, 0.95}};
	const Color fur = kFurs[variant];
	const Color band = shade(fur, variant == 2 ? 1.0 : 0.68); // atigrado, menos el negro
	const Color paw = kPaws[variant];
	// El cuerpo es una figura de torno tumbada: su eje va de la cola al cuello.
	figure.part(Trunk, {{0, 0, 0}, {1, 0, 0}, {0, 0, 1}, {0, 1, 0}}).lathe({0, 0, 0}, {
		{{0, -0.105}, {0.032, -0.092}, fur},
		{{0.032, -0.092}, {0.043, -0.06}, band},
		{{0.043, -0.06}, {0.044, -0.03}, fur},
		{{0.044, -0.03}, {0.042, -0.005}, band},
		{{0.042, -0.005}, {0.041, 0.025}, fur},
		{{0.041, 0.025}, {0.042, 0.045}, band},
		{{0.042, 0.045}, {0.038, 0.08}, fur},
		{{0.038, 0.08}, {0, 0.105}, paw},
	}, false, 12);

	Shape head = figure.part(Head);
	const Vec3 skull = {0, 0.022, 0.022};
	head.ball(skull, {0.043, 0.038, 0.038}, fur);
	head.ball(skull + Vec3{0, -0.013, 0.03}, {0.019, 0.013, 0.014}, paw);
	head.box(skull + Vec3{0, -0.004, 0.043}, {0.005, 0.004, 0.003}, 0, {0.9, 0.5, 0.5});
	for (const double side : {-1.0, 1.0}) {
		const Vec3 tip = skull + Vec3{side * 0.032, 0.066, -0.004};
		const Vec3 inner = skull + Vec3{side * 0.008, 0.032, 0};
		const Vec3 outer = skull + Vec3{side * 0.04, 0.016, 0};
		const Vec3 back = skull + Vec3{side * 0.024, 0.022, -0.02};
		head.quad(inner, outer, tip, tip, {0.8, 0.5, 0.48}, fur);
		head.quad(inner, back, tip, tip, fur);
		head.quad(outer, back, tip, tip, fur);
		// Los ojos brillan: a oscuras es lo único que se ve de un gato.
		figure.glow(Head).box(skull + Vec3{side * 0.017, 0.008, 0.0345}, {0.007, 0.008, 0.003}, 0, {0.55, 0.95, 0.35});
		head.box(skull + Vec3{side * 0.017, 0.008, 0.0375}, {0.002, 0.007, 0.0015}, 0, kDark);
	}
	for (const FigurePart leg : {ArmLeft, ArmRight, LegLeft, LegRight}) {
		Shape shape = figure.part(leg == LegLeft ? HindLeft : leg == LegRight ? HindRight : leg);
		shape.lathe({0, 0, 0}, {{{0.011, -0.1}, {0.016, 0.012}, fur}}, false, 8);
		shape.ball({0, -0.1, 0.006}, {0.013, 0.01, 0.018}, paw);
	}
	// La cola: sube y se dobla en la punta.
	const auto at = [](double t) { return Vec3{0, 0.17 * t - 0.02 * std::sin(kPi * t), -0.06 * std::sin(1.4 * kPi * t)}; };
	constexpr int kPieces = 6;
	for (int i = 0; i < kPieces; ++i) {
		const Vec3 from = at(static_cast<double>(i) / kPieces);
		const Vec3 way = at(static_cast<double>(i + 1) / kPieces) - from;
		const double size = length(way);
		const Vec3 up = way * (1 / size);
		const Color tone = i + 1 == kPieces ? paw : i % 2 == 0 ? fur : band;
		figure.part(Tail, {from, {1, 0, 0}, up, {0, -up[2], up[1]}}).lathe({0, 0, 0}, {{{0.011, 0}, {0.0105, size * 1.05}, tone}}, false, 8);
	}
	if (isFloating) {
		addJetpack(figure, 0.045, -0.02, 0.042);
	}
}

void buildGuard(FigureBuilder& figure) {
	constexpr Color kPlate = {0.3, 0.31, 0.36};
	constexpr Color kJoint = {0.13, 0.13, 0.16};
	constexpr Color kRed = {1, 0.16, 0.1};
	figure.part(Trunk).lathe({0, 0, 0}, {
		{{0.034, -0.2}, {0.05, -0.17}, kPlate},
		{{0.044, -0.17}, {0.05, -0.09}, kJoint},
		{{0.06, -0.09}, {0.098, 0.03}, kPlate},
		{{0.098, 0.03}, {0.104, 0.085}, kPlate},
		{{0.104, 0.085}, {0.05, 0.125}, shade(kPlate, 1.25)},
		{{0.034, 0.125}, {0.034, 0.145}, kJoint},
	}, false, 12);
	figure.glow(Trunk).lathe({0, 0, 0}, {{{0, -0.27}, {0.03, -0.2}, kRed}}, false, 10); // sobre lo que flota
	figure.glow(Trunk).ball({0, 0.035, 0.088}, {0.026, 0.026, 0.02}, kRed);

	Shape head = figure.part(Head);
	head.lathe({0, 0, 0}, {
		{{0.044, 0.004}, {0.06, 0.035}, kPlate},
		{{0.052, 0.035}, {0.052, 0.074}, kDark},
		{{0.062, 0.074}, {0.056, 0.094}, kPlate},
		{{0.056, 0.09}, {0, 0.118}, shade(kPlate, 1.25)},
	}, false, 12);
	for (const double side : {-1.0, 1.0}) { // los ojos, rasgados
		const Vec3 inner = {side * 0.008, 0.043, 0.058};
		const Vec3 outer = {side * 0.042, 0.06, 0.044};
		const Vec3 high = {0, 0.013, 0};
		figure.glow(Head).quad(inner, outer, outer + high, inner + high, kRed);
	}
	head.box({0, 0.112, -0.006}, {0.007, 0.022, 0.048}, 0, {0.5, 0.08, 0.06});

	for (const FigurePart arm : {ArmLeft, ArmRight}) {
		Shape shape = figure.part(arm);
		shape.ball({0, 0.005, 0}, {0.038, 0.034, 0.038}, shade(kPlate, 1.15));
		shape.lathe({0, 0, 0}, {
			{{0.015, -0.1}, {0.018, 0}, kJoint},
			{{0.024, -0.175}, {0.03, -0.095}, kPlate},
			{{0, -0.18}, {0.024, -0.175}, kJoint},
		}, false, 8);
		for (int i = 0; i < 3; ++i) { // las garras
			const double angle = 2 * kPi * i / 3 + kPi / 2;
			const Vec3 root = {0.015 * std::cos(angle), -0.175, 0.015 * std::sin(angle)};
			const Vec3 tip = {0.012 * std::cos(angle), -0.225, 0.012 * std::sin(angle)};
			const Vec3 wide = {-0.006 * std::sin(angle), 0, 0.006 * std::cos(angle)};
			shape.quad(root - wide, root + wide, tip, tip, kSteel);
		}
	}
	// El aro que gira a su alrededor.
	figure.glow(Spinner).lathe({0, 0, 0}, {{{0.15, -0.004}, {0.15, 0.004}, shade(kRed, 0.8)}}, false, 24);
	for (int i = 0; i < 3; ++i) {
		const double angle = 2 * kPi * i / 3;
		figure.part(Spinner).box({0.15 * std::cos(angle), 0, 0.15 * std::sin(angle)}, {0.018, 0.016, 0.01}, angle, kPlate);
	}
}

// ---------------------------------------------------------------------------------------------
// Posturas
// ---------------------------------------------------------------------------------------------

// Giran unos ejes sobre sí mismos. Con `pitch` positivo se inclina hacia delante; con `yaw`, se vuelve a la derecha.
Frame pitch(Frame frame, double angle) {
	const Vec3 up = frame.up * std::cos(angle) + frame.out * std::sin(angle);
	frame.out = frame.out * std::cos(angle) - frame.up * std::sin(angle);
	frame.up = up;
	return frame;
}

Frame yaw(Frame frame, double angle) {
	const Vec3 out = frame.out * std::cos(angle) + frame.along * std::sin(angle);
	frame.along = frame.along * std::cos(angle) - frame.out * std::sin(angle);
	frame.out = out;
	return frame;
}

Frame roll(Frame frame, double angle) {
	const Vec3 up = frame.up * std::cos(angle) + frame.along * std::sin(angle);
	frame.along = frame.along * std::cos(angle) - frame.up * std::sin(angle);
	frame.up = up;
	return frame;
}

// Los mismos ejes, con el origen en ese punto de la pieza.
Frame joint(const Frame& parent, const Vec3& point, bool isLeft = false) {
	Frame frame = parent;
	frame.origin = parent.place({isLeft ? -point[0] : point[0], point[1], point[2]});
	return frame;
}

using Pose = std::array<Frame, kFigurePartCount>;

// `beat` es por dónde va el paso, en radianes, y `stride`, de 0 a 1, cuánto se mueve.
void poseExplorer(Pose& pose, const Frame& root, const Figure& figure, double time) {
	constexpr double kStep = 0.5; // lo que avanza con dos pasos
	const double stride = figure.stance.stride;
	const double beat = 2 * kPi * figure.stance.walked / kStep;
	const double breath = std::sin(time * 2);
	Frame trunk = root;
	if (figure.isFloating) {
		// Se tumba hacia delante, como quien nada.
		trunk = pitch(root, 0.15 + 0.75 * stride);
		trunk.origin = trunk.origin + trunk.up * -0.1;
	} else {
		trunk.origin = root.origin + root.up * (kHipHeight - 0.012 * stride * std::abs(std::sin(beat)));
		trunk = pitch(trunk, 0.06 * stride);
	}
	// Si señala, se pone de lado, con ese brazo hacia allí, y sigue mirando al jugador. De frente, el brazo no se vería.
	Vec3 aim = {0, 0, 0};
	double turn = 0;
	if (figure.pointing) {
		aim = *figure.pointing * (1 / length(*figure.pointing));
		const double side = std::atan2(dot(aim, root.along), dot(aim, root.out));
		turn = std::hypot(aim[0], aim[2]) < 0.1 ? 0 : (side - std::copysign(std::clamp(std::abs(side), 0.35, 1.9), side)) * (1 - stride);
		trunk = yaw(trunk, turn);
	}
	pose[Trunk] = trunk;
	pose[Head] = yaw(pitch(joint(trunk, kExplorerNeck), figure.isFloating ? -0.6 * stride : 0.03 * breath), -turn);
	for (const bool isLeft : {true, false}) {
		const double side = isLeft ? 1 : -1;
		Frame arm = joint(trunk, kExplorerShoulder, isLeft);
		Frame leg = joint(trunk, kExplorerHip, isLeft);
		if (figure.isFloating) {
			arm = roll(pitch(arm, 0.3 + 0.2 * breath * side), side * (0.5 + 0.1 * breath));
			leg = pitch(leg, 0.25 + 0.25 * std::sin(time * 3) * side);
		} else {
			arm = roll(pitch(arm, -0.55 * stride * side * std::sin(beat)), side * 0.12);
			leg = pitch(leg, 0.52 * stride * side * std::sin(beat));
		}
		pose[isLeft ? ArmLeft : ArmRight] = arm;
		pose[isLeft ? LegLeft : LegRight] = leg;
	}
	const FigurePart pointer = dot(aim, root.along) < 0 ? ArmLeft : ArmRight;
	if (figure.pointing) {
		// El brazo de ese lado, recto hacia allí. Va subiendo a la vez que se para.
		Frame& arm = pose[pointer];
		const Vec3 way = arm.up * -stride + aim * (1 - stride) + arm.along * 0.001;
		arm.up = way * (-1 / length(way));
		const Vec3 aside = std::abs(arm.up[1]) > 0.9 ? root.along : Vec3{0, 1, 0};
		const Vec3 across = aside - arm.up * dot(aside, arm.up);
		arm.out = across * (1 / length(across));
		arm.along = {arm.up[1] * arm.out[2] - arm.up[2] * arm.out[1], arm.up[2] * arm.out[0] - arm.up[0] * arm.out[2], arm.up[0] * arm.out[1] - arm.up[1] * arm.out[0]};
	}
	// El farol cuelga siempre recto, de la otra mano, y se balancea un poco.
	Frame lamp = root;
	lamp.origin = pose[figure.pointing && pointer == ArmLeft ? ArmRight : ArmLeft].place({0, -kArmLength - 0.015, 0});
	pose[Spinner] = pitch(lamp, 0.15 * stride * std::sin(beat) + 0.05 * breath);
}

void poseRobot(Pose& pose, const Frame& root, const Figure& figure, double time) {
	const double stride = figure.stance.stride;
	Frame trunk = root;
	if (figure.isFloating) {
		trunk = pitch(root, 0.3 * stride);
		trunk.origin = trunk.origin + trunk.up * -0.16;
	}
	pose[Trunk] = trunk;
	// Parado, mira a un lado y a otro.
	pose[Head] = yaw(joint(trunk, kRobotNeck), figure.isAlert ? 0 : 0.5 * (1 - stride) * std::sin(time * 1.3));
	for (const bool isLeft : {true, false}) {
		const double side = isLeft ? 1 : -1;
		const double swing = figure.isAlert ? -0.3 : 0.25 * stride * std::sin(time * 5) * side;
		pose[isLeft ? ArmLeft : ArmRight] = roll(pitch(joint(trunk, kRobotShoulder, isLeft), swing), side * 0.3);
	}
	if (figure.isFloating) {
		pose[Spinner] = yaw(joint(pose[Head], {0, 0.155, 0}), time * 22);
	} else {
		pose[Spinner] = yaw(trunk, time * 2 + figure.stance.walked * 14);
	}
}

void poseCat(Pose& pose, const Frame& root, const Figure& figure, double time) {
	const double stride = figure.stance.stride;
	const double beat = 2 * kPi * figure.stance.walked / (figure.isAlert ? 0.4 : 0.21); // al correr, zancadas más largas
	const double reach = (figure.isAlert ? 0.85 : 0.55) * stride;
	const double sit = figure.isFloating ? 0 : 1 - stride; // parado, se sienta
	Frame trunk = root;
	if (figure.isFloating) {
		trunk = pitch(root, 0.15 * std::sin(time * 1.1));
	} else {
		// Al sentarse gira sobre las patas de atrás, que se quedan abajo.
		const double hind = kCatHeight - 0.062 * sit * sit;
		trunk = pitch(root, -0.42 * sit);
		trunk.origin = root.origin + root.up * (hind + 0.008 * stride * std::sin(2 * beat)) + root.out * kCatHind[2] - trunk.out * kCatHind[2];
	}
	pose[Trunk] = trunk;
	pose[Head] = pitch(joint(trunk, kCatNeck), 0.42 * sit);
	for (const bool isLeft : {true, false}) {
		const double side = isLeft ? 1 : -1;
		const double swim = figure.isFloating ? 0.5 * std::sin(time * 3 + side) : 0;
		// Al trote se mueven a la vez la de delante de un lado y la de atrás del otro.
		pose[isLeft ? ArmLeft : ArmRight] = pitch(joint(trunk, kCatFront, isLeft), 0.42 * sit + reach * side * std::sin(beat) + swim);
		pose[isLeft ? HindLeft : HindRight] = pitch(joint(trunk, kCatHind, isLeft), -1.15 * sit - reach * side * std::sin(beat) - swim);
	}
	const double wag = std::sin(time * (figure.isAlert ? 9 : 1.7));
	pose[Tail] = roll(pitch(joint(trunk, kCatTail), -0.7 * stride - 0.5 * sit), 0.35 * wag);
}

void poseGuard(Pose& pose, const Frame& root, const Figure& figure, double time) {
	const double stride = figure.stance.stride;
	Frame trunk = root;
	trunk.origin = root.origin + root.up * (0.02 + 0.014 * std::sin(time * (figure.isAlert ? 7 : 2)));
	trunk = pitch(trunk, (figure.isAlert ? 0.32 : 0.14) * stride);
	pose[Trunk] = trunk;
	// De ronda, mira a los lados; si persigue, solo al jugador.
	pose[Head] = yaw(joint(trunk, kGuardNeck), figure.isAlert ? 0 : 0.6 * std::sin(time * 0.9));
	for (const bool isLeft : {true, false}) {
		const double side = isLeft ? 1 : -1;
		const double lift = figure.isAlert ? -1.35 + 0.12 * std::sin(time * 9 + side) : 0.15 + 0.08 * std::sin(time * 2 + side);
		pose[isLeft ? ArmLeft : ArmRight] = roll(pitch(joint(trunk, kGuardShoulder, isLeft), lift), side * (figure.isAlert ? 0.05 : 0.16));
	}
	pose[Spinner] = yaw(pitch(joint(trunk, kGuardRing), 0.12), time * (figure.isAlert ? 7 : 1.6));
}

} // namespace

std::vector<float> buildFigure(FigureKind kind, int variant, bool isFloating) {
	std::vector<float> values;
	FigureBuilder figure(values);
	switch (kind) {
	case FigureKind::Guard:
		buildGuard(figure);
		break;
	case FigureKind::Explorer:
		buildExplorer(figure, variant, isFloating);
		break;
	case FigureKind::Robot:
		buildRobot(figure, variant, isFloating);
		break;
	case FigureKind::Cat:
		buildCat(figure, variant, isFloating);
		break;
	}
	return values;
}

std::array<float, 16 * kFigurePartCount> poseFigure(const Figure& figure, double time) {
	// En los pies, si anda; en medio del cuerpo, si flota.
	const bool isInAir = figure.isFloating || figure.kind == FigureKind::Guard;
	Frame root;
	root.origin = figure.stance.position + Vec3{0, isInAir ? 0.0 : -0.5, 0};
	const double turn = figure.stance.yaw;
	root.along = {std::cos(turn), 0, std::sin(turn)};
	root.out = {std::sin(turn), 0, -std::cos(turn)};
	if (figure.isFloating && figure.kind != FigureKind::Guard) {
		root.origin[1] += 0.02 * std::sin(time * 1.7 + 2 * figure.variant);
	}

	Pose pose;
	pose.fill(root); // las piezas que no tiene, en cualquier sitio
	switch (figure.kind) {
	case FigureKind::Guard:
		poseGuard(pose, root, figure, time);
		break;
	case FigureKind::Explorer:
		poseExplorer(pose, root, figure, time);
		break;
	case FigureKind::Robot:
		poseRobot(pose, root, figure, time);
		break;
	case FigureKind::Cat:
		poseCat(pose, root, figure, time);
		break;
	}

	std::array<float, 16 * kFigurePartCount> matrices;
	for (int part = 0; part < kFigurePartCount; ++part) {
		const Vec3* columns[] = {&pose[part].along, &pose[part].up, &pose[part].out, &pose[part].origin};
		for (int column = 0; column < 4; ++column) {
			for (int row = 0; row < 3; ++row) {
				matrices[16 * part + 4 * column + row] = static_cast<float>((*columns[column])[row]);
			}
			matrices[16 * part + 4 * column + 3] = column == 3 ? 1.0f : 0.0f;
		}
	}
	return matrices;
}

} // namespace meshmaze
