#include "core/recording.h"

#include "core/blueprint_check.h"
#include "core/blueprint_text.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <sstream>

namespace meshmaze {

namespace {

constexpr const char* kHeader = "mesh-maze-recording 1";
constexpr char kLetters[] = {'s', 't', 'h', 'p', 'f', 'w', 'c', 'k', 'b', 'm', 'g', 'n', 'x', 'r', 'i'}; // en el orden de Order::Kind
static_assert(std::size(kLetters) == kOrderKindCount);
constexpr int kNumbers[] = {4, 2, 0, 0, 0, 1, 1, 3, 0, 0, 0, 0, 1, 0, 0}; // cuántos números lleva cada una; ver isPlainChange
static_assert(std::size(kNumbers) == kOrderKindCount);

enum Button { ButtonUp = 1, ButtonDown = 2, ButtonFire = 4, ButtonAim = 8 };
constexpr double kInputPrecision = 100;
constexpr double kTurnPrecision = 100'000;
constexpr double kPlacePrecision = 1000;
constexpr int kPlaceMargin = 20;	   // lo que se le perdona a una comprobación, en milésimas de celda
constexpr int kCheckSteps = 600;	   // una cada cinco segundos
constexpr int kMostSteps = 120 * 3600; // una hora
constexpr std::size_t kMostOrders = 600'000;

int roundTo(double value, double precision) {
	return static_cast<int>(std::lround(value * precision));
}

Order checkOrder(const Session& session) {
	const Vec3& place = session.position();
	return {Order::Kind::Check, roundTo(place[0], kPlacePrecision), roundTo(place[1], kPlacePrecision), roundTo(place[2], kPlacePrecision)};
}

// Coger la siguiente arma se escribe sin número: cuando solo había dos, no hacía falta decir cuál.
bool isPlainChange(const Order& order) {
	return order.kind == Order::Kind::Weapon && order.a == 0;
}

// Lee las primeras líneas, hasta la de las órdenes.
std::optional<Recording> readTop(std::istream& lines) {
	std::string line;
	std::getline(lines, line);
	if (line != kHeader) {
		return std::nullopt;
	}
	Recording recording;
	while (std::getline(lines, line) && line != "orders") {
		const std::size_t colon = line.find(": ");
		const std::string name = line.substr(0, colon);
		const std::string value = colon == std::string::npos ? "" : line.substr(colon + 2);
		std::istringstream number(value);
		if (name == "title") {
			recording.title = value;
		} else if (name == "date") {
			recording.date = value;
		} else if (name == "seconds") {
			number >> recording.seconds;
		} else if (name == "stars") {
			number >> recording.stars;
		} else if (name == "player") {
			recording.player = value;
		} else if (name == "source") {
			recording.source = value;
		} else if (name == "horde") {
			recording.rules.mode = PartyMode::Horde;
			number >> recording.rules.waves >> recording.rules.round;
		} else if (name == "descent") {
			recording.rules.kit = Kit::fromText(value);
		}
	}
	return recording;
}

} // namespace

int countNumbers(Order::Kind kind) {
	return kNumbers[static_cast<int>(kind)];
}

bool isSound(const Order& order) {
	const auto isWithin = [](int value, int most) { return value >= -most && value <= most; };
	switch (order.kind) {
	case Order::Kind::Step:
		return isWithin(order.a, 100) && isWithin(order.b, 100) && order.c >= 0 && order.c < 16 && order.times > 0 && order.times <= kMostSteps;
	case Order::Kind::Pick:
		return order.a == 1 || order.a == -1;
	case Order::Kind::Weapon:
		return order.a >= -1 && order.a <= kWeaponCount;
	case Order::Kind::Turn:
		return isWithin(order.a, 100'000'000) && isWithin(order.b, 100'000'000);
	default:
		return true;
	}
}

Order stepOrder(const PlayerInput& input) {
	const int buttons = (input.up ? ButtonUp : 0) | (input.down ? ButtonDown : 0) | (input.fire ? ButtonFire : 0) | (input.aim ? ButtonAim : 0);
	return {Order::Kind::Step, roundTo(input.forward, kInputPrecision), roundTo(input.right, kInputPrecision), buttons};
}

PlayerInput inputOf(const Order& step) {
	return {step.a / kInputPrecision, step.b / kInputPrecision, (step.c & ButtonUp) != 0, (step.c & ButtonDown) != 0, (step.c & ButtonFire) != 0, (step.c & ButtonAim) != 0};
}

Order turnOrder(Look& turn) {
	const Order order = {Order::Kind::Turn, roundTo(turn.yaw, kTurnPrecision), roundTo(turn.pitch, kTurnPrecision)};
	turn.yaw -= order.a / kTurnPrecision;
	turn.pitch -= order.b / kTurnPrecision;
	return order;
}

Look turnOf(const Order& turn) {
	return {turn.a / kTurnPrecision, turn.b / kTurnPrecision};
}

Order cheatsOrder(const Cheats& cheats) {
	Order order = {Order::Kind::Cheats};
	for (int i = 0; i < kCheatCount; ++i) {
		order.a |= cheats.has(static_cast<Cheat>(i)) ? 1 << i : 0;
	}
	return order;
}

bool giveOrder(Session& session, const Order& order) {
	if (session.isDown() && order.kind != Order::Kind::Step && order.kind != Order::Kind::Cheats && order.kind != Order::Kind::Check) {
		return true; // quien ha caído no puede hacer nada
	}
	switch (order.kind) {
	case Order::Kind::Step:
		session.step(inputOf(order), kStepSeconds);
		break;
	case Order::Kind::Turn:
		session.turn(turnOf(order).yaw, turnOf(order).pitch);
		break;
	case Order::Kind::Hint:
		session.showHint();
		break;
	case Order::Kind::Push:
		session.push();
		break;
	case Order::Kind::Flashlight:
		session.toggleFlashlight();
		break;
	case Order::Kind::Weapon:
		if (order.a > 0) {
			session.takeOut(static_cast<Weapon>(order.a - 1));
		} else {
			session.changeWeapon(order.a < 0 ? -1 : 1);
		}
		break;
	case Order::Kind::Cheats: {
		Cheats cheats;
		for (int i = 0; i < kCheatCount; ++i) {
			cheats.set(static_cast<Cheat>(i), (order.a >> i & 1) != 0);
		}
		session.setCheats(cheats);
		break;
	}
	case Order::Kind::Throw:
		session.throwHeld();
		break;
	case Order::Kind::Map:
		session.noteMap();
		break;
	case Order::Kind::Mask:
		session.toggleMask();
		break;
	case Order::Kind::Goggles:
		session.toggleGoggles();
		break;
	case Order::Kind::Pick:
		session.pickThrowable(order.a);
		break;
	case Order::Kind::Return:
		session.returnToStart();
		break;
	case Order::Kind::Mark:
		session.markWall();
		break;
	case Order::Kind::Check: {
		const Order now = checkOrder(session);
		return std::max({std::abs(now.a - order.a), std::abs(now.b - order.b), std::abs(now.c - order.c)}) <= kPlaceMargin;
	}
	}
	return true;
}

void Recording::add(const Order& order) {
	if (isTooLong()) {
		return;
	}
	if (order.kind == Order::Kind::Step) {
		steps += order.times;
		if (!orders.empty()) {
			Order& last = orders.back();
			if (last.kind == order.kind && last.a == order.a && last.b == order.b && last.c == order.c) {
				last.times += order.times;
				return;
			}
		}
	}
	orders.push_back(order);
}

void Recording::check(const Session& session) {
	if (steps % kCheckSteps == 0) {
		seal(session);
	}
}

void Recording::seal(const Session& session) {
	add(checkOrder(session));
}

bool Recording::isTooLong() const {
	return steps >= kMostSteps || orders.size() >= kMostOrders;
}

std::string Recording::toText() const {
	std::ostringstream text;
	text << kHeader << "\ntitle: " << title << "\ndate: " << date << "\nseconds: " << seconds << "\nstars: " << stars << '\n' << (player.empty() ? "" : "player: " + player + "\n") << (source.empty() ? "" : "source: " + source + "\n");
	if (rules.mode == PartyMode::Horde) {
		text << "horde: " << rules.waves << ' ' << rules.round << '\n';
	}
	if (rules.kit) {
		text << "descent: " << rules.kit->toText() << '\n';
	}
	text << "orders\n";
	for (const Order& order : orders) {
		const auto kind = static_cast<int>(order.kind);
		text << kLetters[kind];
		const int numbers[] = {order.a, order.b, order.c, order.times};
		for (int i = 0; i < (isPlainChange(order) ? 0 : kNumbers[kind]); ++i) {
			text << ' ' << numbers[i];
		}
		text << '\n';
	}
	text << "level\n" << writeBlueprint(blueprint);
	return text.str();
}

std::optional<Recording> Recording::readHeader(const std::string& text) {
	std::istringstream lines(text.substr(0, 1000));
	return readTop(lines);
}

std::optional<Recording> Recording::fromText(const std::string& text) {
	std::istringstream lines(text);
	std::optional<Recording> recording = readTop(lines);
	std::string word;
	while (recording && lines >> word && word != "level") {
		const auto letter = std::find(std::begin(kLetters), std::end(kLetters), word[0]);
		if (word.size() != 1 || letter == std::end(kLetters) || recording->isTooLong()) {
			return std::nullopt;
		}
		const auto kind = static_cast<int>(letter - std::begin(kLetters));
		Order order = {static_cast<Order::Kind>(kind)};
		int* const numbers[] = {&order.a, &order.b, &order.c, &order.times};
		const bool hasNone = order.kind == Order::Kind::Weapon && lines.peek() != ' ';
		for (int i = 0; i < (hasNone ? 0 : kNumbers[kind]); ++i) {
			lines >> *numbers[i];
		}
		if (!lines || !isSound(order)) {
			return std::nullopt;
		}
		recording->add(order);
	}
	if (!recording || word != "level") {
		return std::nullopt;
	}
	std::getline(lines, word); // lo que queda de esa línea
	const std::string plan(std::istreambuf_iterator<char>(lines), {});
	std::string error;
	const std::optional<Blueprint> blueprint = readBlueprint(plan, error);
	if (!blueprint || !isPlayable(*blueprint)) {
		return std::nullopt;
	}
	recording->blueprint = *blueprint;
	return recording;
}

const Order* Playback::next() {
	if (isOver()) {
		return nullptr;
	}
	const Order& order = m_recording.orders[m_index];
	if (order.kind == Order::Kind::Step) {
		++m_steps;
		if (++m_repeated < order.times) {
			return &order;
		}
		m_repeated = 0;
	}
	++m_index;
	return &order;
}

void Playback::restart() {
	m_index = 0;
	m_repeated = 0;
	m_steps = 0;
}

} // namespace meshmaze
