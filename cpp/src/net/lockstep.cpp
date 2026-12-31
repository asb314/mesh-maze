#include "net/lockstep.h"

#include "core/arena.h"
#include "core/level.h"
#include "core/random.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <utility>

namespace meshmaze {

namespace {

constexpr int kVersion = 33;			   // hay que subirlo cuando cambien los mensajes, o las reglas entre varias personas
constexpr int kCheckSteps = 60;		   // cada cuántos pasos se hace un resumen: dos por segundo
constexpr std::size_t kKeptChecks = 16;
constexpr int kMostAhead = 1000;	   // más pasos por delante no los puede llevar nadie: algo va mal
constexpr std::size_t kMostOrders = 24; // en un paso; las demás, en el siguiente
constexpr int kMostInPacket = 200;		// pasos
constexpr std::uint8_t kGoneMark = 0xFF; // en lugar de cuántas órdenes trae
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
	if (deed.isGone) {
		bytes.add(kGoneMark);
		return;
	}
	const bool isNew = deed.step != previous;
	bytes.add(static_cast<std::uint8_t>(deed.orders.size() << 1 | (isNew ? 1 : 0)));
	if (isNew) {
		bytes.addSigned(deed.step.a);
		bytes.addSigned(deed.step.b);
		bytes.addSigned(deed.step.c);
	}
	for (const Order& order : deed.orders) {
		bytes.add(static_cast<std::uint8_t>(order.kind));
		// De las que se mandan, ninguna lleva más de dos.
		if (countNumbers(order.kind) > 0) {
			bytes.addSigned(order.a);
		}
		if (countNumbers(order.kind) > 1) {
			bytes.addSigned(order.b);
		}
	}
}

// Vacío si no se entiende.
std::optional<Deed> readDeed(ByteReader& bytes, const Order& previous) {
	const std::uint8_t head = bytes.take();
	if (head == kGoneMark) {
		return bytes.isFine() ? std::optional(Deed{.isGone = true}) : std::nullopt;
	}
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
		if (countNumbers(order.kind) > 0) {
			order.a = takeInt();
		}
		if (countNumbers(order.kind) > 1) {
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
		digest.add(player.isGone ? 1 : player.isDown ? 2 : 0);
		digest.add(player.position);
		digest.add(player.look.yaw);
		digest.add(player.look.pitch);
		digest.add(player.hearts);
		digest.add(player.heat);
		digest.add(player.air);
		digest.add(player.points);
	}
	for (const Lock& lock : session.locks()) {
		digest.add(lock.isOpen ? 1 : 0);
	}
	for (const Item& item : session.items()) {
		digest.add(static_cast<std::uint64_t>(item.takenBy));
	}
	for (const Trigger& trigger : session.triggers()) {
		digest.add(trigger.isSprung ? 1 : 0);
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
	for (const Bystander& person : session.bystanders()) {
		digest.add(person.position());
		digest.add(person.isAlive() ? 1 : 0);
	}
	for (const Lift& lift : session.lifts()) {
		digest.add(lift.height);
	}
	for (const Hoist& hoist : session.hoists()) {
		digest.add(hoist.height);
	}
	digest.add(session.seconds());
	digest.add(session.timesCaught());
	digest.add(session.takenCount());
	digest.add(session.wave());
	return digest.value();
}

std::uint32_t digestOfRules() {
	struct Trial {
		Blueprint plan;
		PartyRules rules;
	};
	std::vector<Trial> trials;
	for (std::size_t number = 0; number < campaignLevels().size(); number += 9) {
		trials.push_back({createBlueprint(campaignLevels()[number]), {}});
	}
	for (const Arena& arena : listArenas()) {
		trials.push_back({createArena(arena), {.mode = PartyMode::Versus}});
	}
	for (const Arena& arena : listArenas()) {
		trials.push_back({createArena(arena), {.mode = PartyMode::Horde}});
	}
	Digest digest;
	digest.add(kVersion);
	for (const Trial& trial : trials) {
		Session session(trial.plan, kMostPlayers, trial.rules);
		Random random("rules-" + trial.plan.seed);
		std::vector<PlayerInput> inputs(kMostPlayers);
		Look turns[kMostPlayers];
		const int seconds = trial.rules.mode == PartyMode::Horde ? 10 : 4; // los primeros vigilantes tardan en salir
		for (int step = 0; step < 120 * seconds; ++step) {
			for (int who = 0; who < kMostPlayers; ++who) {
				if (step % 30 == 0) {
					inputs[who] = {random.next() < 0.85 ? 1.0 : -1.0, 0, random.next() < 0.3, random.next() < 0.2, random.next() < 0.3};
					turns[who] = {(random.next() - 0.5) * 0.1, (random.next() - 0.5) * 0.02};
				}
				session.watch(who);
				session.turn(turns[who].yaw, turns[who].pitch);
			}
			session.watch(0);
			session.stepAll(inputs, kStepSeconds);
		}
		digest.add(static_cast<std::uint64_t>(digestOf(session)));
	}
	return digest.value();
}

Lockstep::Lockstep(int me, int players) : m_me(me), m_deeds(players), m_links(players), m_isGone(players, false) {
	for (int number = 0; number < players; ++number) {
		m_links[number].isOpen = number != me && (me == 0 || number == 0);
	}
}

// Hasta qué paso se sabe lo de todas las demás personas, sin contar a esa: ella ya sabe lo suyo.
int Lockstep::readyFor(int who) const {
	int ready = players() == 1 ? made() : m_first + (1 << 30);
	for (int number = 0; number < players(); ++number) {
		ready = number == who ? ready : std::min(ready, end(number));
	}
	return ready;
}

int Lockstep::missing() const {
	for (int number = 0; number < players(); ++number) {
		if (end(number) <= m_next) {
			const int there = m_links[0].missing;
			return m_me == 0 ? number : there >= 0 && there != m_me ? there : 0;
		}
	}
	return -1;
}

void Lockstep::advance(Session& session, const Order& step, double seconds) {
	m_pending += seconds * pace();
	prepare(step);
	while (m_pending >= kStepSeconds) {
		if (missing() >= 0) {
			// No ha llegado lo que hace alguien. El tiempo que se espera no se recupera: también esa persona va retrasada.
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
// en los demás solo anda. Quien se ha ido se queda quieto: sus pasos los pone la persona 0.
void Lockstep::prepare(const Order& step) {
	while (made() < m_next + m_lead) {
		const std::size_t count = std::min(m_orders.size(), kMostOrders);
		const auto last = m_orders.begin() + static_cast<std::ptrdiff_t>(count);
		m_deeds[m_me].push_back({{m_orders.begin(), last}, step});
		m_orders.erase(m_orders.begin(), last);
	}
	for (int number = 0; number < players() && m_me == 0; ++number) {
		while (m_isGone[number] && end(number) < made()) {
			m_deeds[number].push_back({});
		}
	}
}

void Lockstep::play(Session& session) {
	std::vector<PlayerInput> inputs;
	for (int who = 0; who < players(); ++who) { // siempre en el mismo orden, se maneje a quien se maneje
		const Deed& deed = m_deeds[who][m_next - m_first];
		session.watch(who);
		if (deed.isGone) {
			session.leave();
		}
		for (const Order& order : deed.orders) {
			giveOrder(session, order);
		}
		inputs.push_back(inputOf(deed.step));
	}
	session.watch(m_me);
	session.stepAll(inputs, kStepSeconds);
	++m_next;
	forget();
	if (m_next % kCheckSteps == 0) {
		m_checks.push_back({m_next, digestOf(session)});
		if (m_checks.size() > kKeptChecks) {
			m_checks.pop_front();
		}
		for (Link& link : m_links) {
			compare(link);
		}
	}
}

// Los pasos que ya no hacen falta ni aquí ni a nadie.
void Lockstep::forget() {
	int needed = m_next;
	for (const Link& link : m_links) {
		needed = link.isOpen ? std::min(needed, link.received) : needed;
	}
	for (; m_first < needed; ++m_first) {
		for (std::deque<Deed>& deeds : m_deeds) {
			deeds.pop_front();
		}
	}
}

void Lockstep::compare(Link& link) {
	if (!link.check) {
		return;
	}
	const auto mine = std::find_if(m_checks.begin(), m_checks.end(), [&](const Check& check) { return check.step == link.check->step; });
	if (mine != m_checks.end()) {
		link.isBroken = link.isBroken || mine->digest != link.check->digest;
		link.check.reset();
	}
}

void Lockstep::drop(int number) {
	if (m_me != 0 || number <= 0 || number >= players() || m_isGone[number]) {
		return;
	}
	m_isGone[number] = true;
	m_links[number].isOpen = false;
	m_deeds[number].push_back({.isGone = true});
}

// ---------------------------------------------------------------------------------------------
// Seguir el ritmo de la red
// ---------------------------------------------------------------------------------------------

// Una vez en cada fotograma: cuánto margen queda. No cuenta mientras los demás aún no han empezado, ni si alguien se ha quedado parado un
// rato (está moviendo la ventana, por ejemplo): eso no es la red.
void Lockstep::measure() {
	if (m_next == 0 || m_waited > kPauseSeconds) {
		m_least = kMostLead;
		return;
	}
	for (Link& link : m_links) {
		link.margin += (std::clamp(link.made - m_next, 0, kMostAhead) - link.margin) * kSmoothing;
	}
	m_least = std::min(m_least, readyFor(m_me) - m_next);
	if (++m_measures % kWindowMeasures == 0) {
		m_lastLeast = std::exchange(m_least, kMostLead);
		++m_window;
		if (m_me == 0) {
			m_worst = std::min(m_worst, m_lastLeast);
			tune();
		}
	}
}

// Lo decide la persona 0 para todas, con lo que le ha faltado o sobrado a la que peor ha ido. Así todas llevan el mismo retraso, que en un
// juego es lo justo.
void Lockstep::tune() {
	const int least = std::exchange(m_worst, kMostLead);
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

// Entre dos ordenadores, el que va por delante recibe lo del otro con menos margen que el otro lo suyo. Descontando lo que adelanta cada uno,
// la mitad de la diferencia es la ventaja que lleva. La persona 0 se compara con la que va más atrasada, y las demás, con ella.
double Lockstep::pace() const {
	double ahead = 0;
	for (const Link& link : m_links) {
		if (link.isOpen) {
			ahead = std::max(ahead, ((link.theirMargin - m_lead) - (link.margin - link.lead)) / 2);
		}
	}
	return 1 - std::min(ahead * kBrake, kMostBrake);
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
	const std::deque<Deed>& mine = m_deeds[m_me];
	for (std::size_t i = static_cast<std::size_t>(m_next - m_first); i < mine.size(); ++i) {
		add(mine[i].orders);
	}
	add(m_orders);
	return turn;
}

// ---------------------------------------------------------------------------------------------
// Los paquetes
// ---------------------------------------------------------------------------------------------

Bytes Lockstep::write(int to) const {
	const Link& link = m_links[to];
	ByteWriter bytes;
	// Hasta dónde se tiene aquí lo que manda, y cómo va la cosa.
	bytes.addNumber(static_cast<std::uint64_t>(m_me == 0 ? end(to) : readyFor(m_me)));
	bytes.addNumber(static_cast<std::uint64_t>(made()));
	bytes.addNumber(static_cast<std::uint64_t>(m_lead));
	bytes.addSigned(std::lround(link.margin * kTenth));
	bytes.addNumber(static_cast<std::uint64_t>(m_window));
	bytes.addSigned(m_lastLeast);
	bytes.addSigned(missing());
	const Check check = m_checks.empty() ? Check{} : m_checks.back();
	bytes.addNumber(static_cast<std::uint64_t>(check.step));
	bytes.addNumber(check.digest);
	// Y los pasos, desde el primero que no tiene. La persona 0 manda los de todas menos los de quien los recibe; las demás, los suyos.
	const int last = m_me == 0 ? readyFor(to) : made();
	const int first = std::clamp(link.received, m_first, last);
	bytes.addNumber(static_cast<std::uint64_t>(first));
	std::vector<Order> previous(m_deeds.size()); // los primeros van enteros: el paquete anterior puede no haber llegado
	for (int step = first; step < std::min(last, first + kMostInPacket) && bytes.bytes().size() < kPacketSize; ++step) {
		for (int number = 0; number < players(); ++number) {
			if (m_me == 0 ? number != to : number == m_me) {
				const Deed& deed = m_deeds[number][step - m_first];
				writeDeed(bytes, deed, previous[number]);
				previous[number] = deed.step;
			}
		}
	}
	return bytes.bytes();
}

bool Lockstep::read(int from, const Bytes& packet) {
	Link& link = m_links[from];
	if (!link.isOpen) {
		return true; // de alguien que se acaba de ir
	}
	ByteReader bytes(packet);
	const std::uint64_t received = bytes.takeNumber();
	const std::uint64_t made = bytes.takeNumber();
	const std::uint64_t lead = bytes.takeNumber();
	const double margin = static_cast<double>(bytes.takeSigned()) / kTenth;
	const std::uint64_t window = bytes.takeNumber();
	const std::int64_t least = bytes.takeSigned();
	const std::int64_t missing = bytes.takeSigned();
	const std::uint64_t checkStep = bytes.takeNumber();
	const std::uint64_t digest = bytes.takeNumber();
	const std::uint64_t first = bytes.takeNumber();
	const auto have = static_cast<std::uint64_t>(m_me == 0 ? end(from) : readyFor(m_me));
	const auto sent = static_cast<std::uint64_t>(m_me == 0 ? readyFor(from) : this->made());
	const std::uint64_t most = have + kMostAhead;
	const bool isPossible = received <= sent && made <= most && lead >= kLeastLead && lead <= kMostLead && std::abs(margin) <= kMostAhead && first <= have &&
							window <= 1'000'000'000 && missing >= -1 && missing < players() && checkStep <= most && digest <= 0xFFFFFFFF;
	if (!bytes.isFine() || !isPossible) {
		return false;
	}
	std::vector<int> senders; // de quiénes son los pasos que vienen
	for (int number = 0; number < players(); ++number) {
		if (m_me == 0 ? number == from : number != m_me) {
			senders.push_back(number);
		}
	}
	std::vector<std::vector<Deed>> deeds;
	std::vector<Order> previous(senders.size());
	while (!bytes.isOver()) {
		std::vector<Deed>& step = deeds.emplace_back();
		for (std::size_t i = 0; i < senders.size(); ++i) {
			const std::optional<Deed> deed = readDeed(bytes, previous[i]);
			const bool isWrong = !deed || (deed->isGone && (m_me == 0 || senders[i] == 0)); // que alguien se ha ido solo lo dice la 0
			if (isWrong || deeds.size() > kMostInPacket) {
				return false;
			}
			previous[i] = deed->step;
			step.push_back(*deed);
		}
	}
	if (static_cast<int>(received) < link.received) {
		return true; // uno viejo, que llega tarde: ya se sabe todo
	}
	link.received = static_cast<int>(received);
	link.made = std::max(link.made, static_cast<int>(made));
	link.lead = static_cast<int>(lead);
	link.theirMargin = margin;
	link.missing = static_cast<int>(missing);
	if (static_cast<int>(window) > link.window) {
		link.window = static_cast<int>(window);
		m_worst = std::min(m_worst, static_cast<int>(std::clamp<std::int64_t>(least, -kMostAhead, kMostAhead)));
	}
	m_lead = m_me == 0 ? m_lead : link.lead;
	if (checkStep > 0 && static_cast<int>(checkStep) > m_next - kCheckSteps * static_cast<int>(kKeptChecks)) {
		link.check = Check{static_cast<int>(checkStep), static_cast<std::uint32_t>(digest)};
		compare(link);
	}
	for (std::size_t i = static_cast<std::size_t>(have - first); i < deeds.size() && static_cast<int>(first + i) < m_next + kMostAhead; ++i) {
		for (std::size_t j = 0; j < senders.size(); ++j) {
			m_deeds[senders[j]].push_back(std::move(deeds[i][j]));
		}
	}
	return true;
}

} // namespace meshmaze
