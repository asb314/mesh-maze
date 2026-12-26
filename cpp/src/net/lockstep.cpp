#include "net/lockstep.h"

#include "core/level.h"
#include "core/random.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <utility>

namespace meshmaze {

namespace {

constexpr int kCheckSteps = 60;		   // cada cuántos pasos se hace un resumen: dos por segundo
constexpr std::size_t kKeptChecks = 16;
constexpr int kMostAhead = 1000;	   // más pasos por delante no los puede llevar nadie: algo va mal
constexpr std::size_t kMostOrders = 24; // en un paso; las demás, en el siguiente
constexpr int kMostInPacket = 200;		// pasos
constexpr std::size_t kPacketSize = 1100; // bytes: uno más grande iría en dos trozos, con el doble de ocasiones de perderse
constexpr int kWindowMeasures = 60;	   // un rato: los fotogramas de un segundo
constexpr int kLeastMargin = 1;		   // con menos de esto se para a la mínima
constexpr int kRoomyMargin = 3;		   // y con más, sobra
constexpr int kCalmWindows = 4;		   // ratos seguidos sobrando, antes de recortar
constexpr double kPauseSeconds = 0.5;
constexpr double kSmoothing = 0.05;
constexpr double kBrake = 0.01;		   // lo que frena por cada paso que va por delante
constexpr double kMostBrake = 0.1;
constexpr double kTenth = 10;

// FNV-1a: un resumen sencillo y rápido.
class Digest {
public:
	void add(std::uint64_t bits) {
		for (int i = 0; i < 8; ++i) {
			m_value = (m_value ^ (bits >> 8 * i & 0xFF)) * 16777619u;
		}
	}
	void add(double value) { add(std::bit_cast<std::uint64_t>(value)); }
	void add(int value) { add(static_cast<std::uint64_t>(static_cast<std::int64_t>(value))); }
	void add(const Vec3& point) {
		for (int axis = 0; axis < 3; ++axis) {
			add(point[axis]);
		}
	}
	std::uint32_t value() const { return m_value; }

private:
	std::uint32_t m_value = 2166136261u;
};

// ¿Puede ir en un paso? Los trucos no: en red no valen.
bool isAllowed(const Order& order) {
	return order.kind != Order::Kind::Step && order.kind != Order::Kind::Cheats && order.kind != Order::Kind::Check && isSound(order);
}

// Cada paso es un byte, con cuántas órdenes trae y si anda de otra manera que en el anterior, y luego solo eso. Casi siempre es un
// único byte.
void writeDeed(ByteWriter& bytes, const Deed& deed, const Order& previous) {
	const bool isNew = deed.step != previous;
	bytes.add(static_cast<std::uint8_t>(deed.orders.size() << 1 | (isNew ? 1 : 0)));
	if (isNew) {
		bytes.addSigned(deed.step.a);
		bytes.addSigned(deed.step.b);
		bytes.addSigned(deed.step.c);
	}
	for (const Order& order : deed.orders) {
		bytes.add(static_cast<std::uint8_t>(order.kind));
		if (order.kind == Order::Kind::Turn || order.kind == Order::Kind::Weapon) {
			bytes.addSigned(order.a);
			bytes.addSigned(order.b);
		}
	}
}

// Vacío si no se entiende.
std::optional<Deed> readDeed(ByteReader& bytes, const Order& previous) {
	const std::uint8_t head = bytes.take();
	Deed deed = {{}, previous};
	const auto takeInt = [&] { return static_cast<int>(std::clamp<std::int64_t>(bytes.takeSigned(), -1'000'000'000, 1'000'000'000)); };
	if ((head & 1) != 0) {
		deed.step.a = takeInt();
		deed.step.b = takeInt();
		deed.step.c = takeInt();
	}
	if (static_cast<std::size_t>(head >> 1) > kMostOrders) {
		return std::nullopt;
	}
	for (int i = 0; i < head >> 1; ++i) {
		const int kind = bytes.take();
		if (kind >= kOrderKindCount) {
			return std::nullopt;
		}
		Order order = {static_cast<Order::Kind>(kind)};
		if (order.kind == Order::Kind::Turn || order.kind == Order::Kind::Weapon) {
			order.a = takeInt();
			order.b = takeInt();
		}
		if (!isAllowed(order)) {
			return std::nullopt;
		}
		deed.orders.push_back(order);
	}
	return bytes.isFine() && isSound(deed.step) ? std::optional(deed) : std::nullopt;
}

} // namespace

std::uint32_t digestOf(const Session& session) {
	Digest digest;
	for (int number = 0; number < session.playerCount(); ++number) {
		const Player& player = session.player(number);
		digest.add(player.position);
		digest.add(player.look.yaw);
		digest.add(player.look.pitch);
		digest.add(player.hearts);
		digest.add(player.heat);
		digest.add(player.air);
	}
	for (const Guard& guard : session.guards()) {
		digest.add(guard.position());
		digest.add(guard.isAlive() ? 1 : 0);
	}
	for (const Spiderling& spiderling : session.spiderlings()) {
		digest.add(spiderling.position());
	}
	for (const Survivor& survivor : session.survivors()) {
		digest.add(survivor.position());
	}
	for (const Lift& lift : session.lifts()) {
		digest.add(lift.height);
	}
	digest.add(session.seconds());
	digest.add(session.timesCaught());
	digest.add(session.takenCount());
	return digest.value();
}

std::uint32_t digestOfRules() {
	Digest digest;
	const std::vector<Level>& levels = campaignLevels();
	for (std::size_t number = 0; number < levels.size(); number += 9) {
		const Blueprint plan = createBlueprint(levels[number]);
		Session session(plan, 2);
		Random random("rules-" + levels[number].id);
		std::vector<PlayerInput> inputs(2);
		double turns[2] = {};
		for (int step = 0; step < 120 * 6; ++step) {
			for (int who = 0; who < 2; ++who) {
				if (step % 30 == 0) {
					inputs[who] = {random.next() < 0.85 ? 1.0 : -1.0, 0, random.next() < 0.3, random.next() < 0.2, random.next() < 0.3};
					turns[who] = (random.next() - 0.5) * 0.1;
				}
				session.watch(who);
				session.turn(turns[who], turns[1 - who] / 4);
			}
			session.watch(0);
			session.stepAll(inputs, kStepSeconds);
		}
		digest.add(static_cast<std::uint64_t>(digestOf(session)));
	}
	return digest.value();
}

void Lockstep::advance(Session& session, const Order& step, double seconds) {
	m_pending += seconds * pace();
	prepare(step);
	while (m_pending >= kStepSeconds) {
		if (m_theirs.empty()) {
			// No ha llegado lo que hace la otra persona. El tiempo que se espera no se recupera: también ella va retrasada.
			m_pending = kStepSeconds;
			m_waited += seconds;
			++m_stalls;
			--m_least;
			break;
		}
		m_waited = 0;
		play(session);
		prepare(step);
		m_pending -= kStepSeconds;
	}
	measure();
}

// Deja listos sus pasos hasta donde llega el margen. Lo que ha mandado va en el primero; al ampliar el margen salen varios seguidos, y
// en los demás solo anda.
void Lockstep::prepare(const Order& step) {
	while (made() < m_next + m_lead) {
		const std::size_t count = std::min(m_orders.size(), kMostOrders);
		const auto end = m_orders.begin() + static_cast<std::ptrdiff_t>(count);
		m_mine.push_back({{m_orders.begin(), end}, step});
		m_orders.erase(m_orders.begin(), end);
	}
}

void Lockstep::play(Session& session) {
	const Deed& mine = m_mine[m_next - m_firstMine];
	const Deed& theirs = m_theirs.front();
	const Deed* const deeds[] = {m_me == 0 ? &mine : &theirs, m_me == 0 ? &theirs : &mine};
	PlayerInput inputs[2];
	for (int who = 0; who < 2; ++who) { // siempre en el mismo orden, se maneje a quien se maneje
		session.watch(who);
		for (const Order& order : deeds[who]->orders) {
			giveOrder(session, order);
		}
		inputs[who] = inputOf(deeds[who]->step);
	}
	session.watch(m_me);
	session.stepAll(inputs, kStepSeconds);
	m_theirs.pop_front();
	++m_next;
	while (m_firstMine < std::min(m_next, m_received)) { // ya no hace falta ni aquí ni allí
		m_mine.pop_front();
		++m_firstMine;
	}
	if (m_next % kCheckSteps == 0) {
		m_checks.push_back({m_next, digestOf(session)});
		if (m_checks.size() > kKeptChecks) {
			m_checks.pop_front();
		}
		compare();
	}
}

void Lockstep::compare() {
	if (!m_theirCheck) {
		return;
	}
	const auto mine = std::find_if(m_checks.begin(), m_checks.end(), [&](const Check& check) { return check.step == m_theirCheck->step; });
	if (mine != m_checks.end()) {
		m_isBroken = m_isBroken || mine->digest != m_theirCheck->digest;
		m_theirCheck.reset();
	}
}

// ---------------------------------------------------------------------------------------------
// Seguir el ritmo de la red
// ---------------------------------------------------------------------------------------------

// Una vez en cada fotograma: cuánto margen queda. No cuenta mientras la otra persona aún no ha empezado, ni si se ha quedado parada un
// rato (está moviendo la ventana, por ejemplo): eso no es la red.
void Lockstep::measure() {
	if (m_next == 0 || m_waited > kPauseSeconds) {
		m_least = kMostLead;
		return;
	}
	const int margin = static_cast<int>(m_theirs.size());
	m_margin += (margin - m_margin) * kSmoothing;
	m_least = std::min(m_least, margin);
	if (++m_measures % kWindowMeasures == 0) {
		m_lastLeast = std::exchange(m_least, kMostLead);
		++m_window;
	}
}

// Lo que a ella le ha faltado o le ha sobrado depende de lo pronto que salga lo de aquí.
void Lockstep::tune(int least) {
	if (least < kLeastMargin) {
		m_lead = std::min(kMostLead, m_lead + std::min(kLeastMargin - least, 4)); // poco a poco: puede haber sido un tropiezo
		m_calm = 0;
	} else if (least <= kRoomyMargin) {
		m_calm = 0;
	} else if (++m_calm >= kCalmWindows) {
		m_lead = std::max(kLeastLead, m_lead - 1);
		m_calm = 0;
	}
}

// Quien va por delante recibe lo de la otra persona con menos margen que ella lo de aquí. Descontando lo que adelanta cada una lo suyo, la
// mitad de la diferencia es lo que lleva de ventaja.
double Lockstep::pace() const {
	const double ahead = ((m_theirMargin - m_lead) - (m_margin - m_theirLead)) / 2;
	return 1 - std::clamp(ahead * kBrake, 0.0, kMostBrake);
}

Look Lockstep::pendingTurn() const {
	Look turn;
	const auto add = [&](const std::vector<Order>& orders) {
		for (const Order& order : orders) {
			if (order.kind == Order::Kind::Turn) {
				const Look part = turnOf(order);
				turn.yaw += part.yaw;
				turn.pitch += part.pitch;
			}
		}
	};
	for (std::size_t i = static_cast<std::size_t>(m_next - m_firstMine); i < m_mine.size(); ++i) {
		add(m_mine[i].orders);
	}
	add(m_orders);
	return turn;
}

// ---------------------------------------------------------------------------------------------
// Los paquetes
// ---------------------------------------------------------------------------------------------

Bytes Lockstep::write() {
	ByteWriter bytes;
	// Hasta dónde tiene lo de ella, y cómo le va.
	bytes.addNumber(static_cast<std::uint64_t>(m_next) + m_theirs.size());
	bytes.addNumber(static_cast<std::uint64_t>(m_lead));
	bytes.addSigned(std::lround(m_margin * kTenth));
	bytes.addNumber(static_cast<std::uint64_t>(m_window));
	bytes.addSigned(m_lastLeast);
	const Check check = m_checks.empty() ? Check{} : m_checks.back();
	bytes.addNumber(static_cast<std::uint64_t>(check.step));
	bytes.addNumber(check.digest);
	// Y sus pasos, desde el primero que ella no tiene.
	const int first = std::clamp(m_received, m_firstMine, made());
	bytes.addNumber(static_cast<std::uint64_t>(first));
	Order previous; // el primero va entero: el paquete anterior puede no haber llegado
	for (int step = first; step < std::min(made(), first + kMostInPacket) && bytes.bytes().size() < kPacketSize; ++step) {
		const Deed& deed = m_mine[step - m_firstMine];
		writeDeed(bytes, deed, previous);
		previous = deed.step;
	}
	return bytes.bytes();
}

bool Lockstep::read(const Bytes& packet) {
	ByteReader bytes(packet);
	const std::uint64_t received = bytes.takeNumber();
	const std::uint64_t lead = bytes.takeNumber();
	const double margin = static_cast<double>(bytes.takeSigned()) / kTenth;
	const std::uint64_t window = bytes.takeNumber();
	const std::int64_t least = bytes.takeSigned();
	const std::uint64_t checkStep = bytes.takeNumber();
	const std::uint64_t digest = bytes.takeNumber();
	const std::uint64_t first = bytes.takeNumber();
	const auto have = static_cast<std::uint64_t>(m_next) + m_theirs.size();
	const bool isPossible = received <= static_cast<std::uint64_t>(made()) && lead >= kLeastLead && lead <= kMostLead && std::abs(margin) <= kMostAhead && first <= have &&
							window <= 1'000'000'000 && checkStep <= have + kMostAhead && digest <= 0xFFFFFFFF;
	if (!bytes.isFine() || !isPossible) {
		return false;
	}
	std::vector<Deed> deeds;
	Order previous;
	while (!bytes.isOver()) {
		const std::optional<Deed> deed = readDeed(bytes, previous);
		if (!deed || deeds.size() >= kMostInPacket) {
			return false;
		}
		previous = deed->step;
		deeds.push_back(*deed);
	}
	if (static_cast<int>(received) < m_received) {
		return true; // uno viejo, que llega tarde: ya se sabe todo
	}
	m_received = static_cast<int>(received);
	m_theirLead = static_cast<int>(lead);
	m_theirMargin = margin;
	if (static_cast<int>(window) > m_theirWindow) {
		m_theirWindow = static_cast<int>(window);
		tune(static_cast<int>(std::clamp<std::int64_t>(least, -kMostAhead, kMostAhead)));
	}
	if (checkStep > 0 && static_cast<int>(checkStep) > m_next - kCheckSteps * static_cast<int>(kKeptChecks)) {
		m_theirCheck = Check{static_cast<int>(checkStep), static_cast<std::uint32_t>(digest)};
		compare();
	}
	for (std::size_t i = static_cast<std::size_t>(have - first); i < deeds.size() && m_theirs.size() < kMostAhead; ++i) {
		m_theirs.push_back(std::move(deeds[i]));
	}
	return true;
}

} // namespace meshmaze
