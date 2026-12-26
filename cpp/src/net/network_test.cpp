#include "net/network_test.h"

#include "core/letters.h"
#include "net/datagram.h"
#include "net/finder.h"
#include "net/lockstep.h"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <random>
#include <thread>

namespace meshmaze {

namespace {

constexpr const char* kTag = "mesh-maze test 1";
enum class Kind : std::uint8_t { Hello, Ping, Pong };

constexpr double kHelloSeconds = 1; // cada cuánto dice que está
constexpr double kPingSeconds = 0.1;
constexpr double kLateSeconds = 1; // lo que tarde más se da por perdido
constexpr double kForgetSeconds = 3;
constexpr std::size_t kMostPings = 50; // se cuentan los últimos cinco segundos
constexpr std::size_t kMostComputers = 8;
constexpr auto kFirewallWait = std::chrono::seconds(2);

ByteWriter startMessage(Kind kind) {
	ByteWriter message;
	message.addText(kTag);
	message.add(static_cast<std::uint8_t>(kind));
	return message;
}

bool isSame(const ENetAddress& one, const ENetAddress& other) {
	return one.host == other.host && one.port == other.port;
}

} // namespace

struct NetworkTest::Worker {
	struct Ping {
		std::uint64_t number = 0;
		double sent = 0;
		double took = -1; // segundos; -1 si no ha vuelto
	};
	struct Known {
		std::uint32_t id = 0;
		ENetAddress address = {};
		Computer computer;
		double found = 0;
		double heard = 0; // la última vez que ha dicho algo
		std::deque<Ping> pings;
	};

	std::string name;
	std::uint32_t id = std::random_device()(); // para no contarse a sí mismo: lo que manda a todos también le llega a él
	std::uint32_t rules = digestOfRules();
	DatagramSocket line; // el puerto de jugar: por aquí manda y le contestan
	DatagramSocket door; // y el de buscar, donde le llega lo que se manda a todos
	bool arePortsFree = true;
	std::vector<ENetAddress> targets;
	std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
	double nextHello = 0;
	double nextPing = 0;
	std::uint64_t lastPing = 0;
	std::vector<Known> known;

	// Lo que se mira desde fuera.
	mutable std::mutex mutex;
	std::condition_variable_any alarm; // para despertar al que mira el cortafuegos cuando hay que acabar
	std::vector<Computer> shown;
	FirewallReport firewall;

	// Los últimos: al destruirse, paran antes que todo lo demás.
	std::jthread talking;
	std::jthread watching;

	double now() const { return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(); }

	void openPorts(const NetworkPorts& ports, bool isLocal) {
		for (const auto& [socket, port] : {std::pair{&line, ports.game}, std::pair{&door, ports.search}}) {
			if (!socket->bind(port, isLocal)) {
				arePortsFree = false;
				socket->bind(0, isLocal); // con otro también encuentra a los demás, pero ellos a él puede que no
			}
		}
	}

	void talk(std::stop_token stop) {
		while (!stop.stop_requested()) {
			DatagramSocket::wait(line, door, 10);
			for (DatagramSocket* socket : {&line, &door}) {
				while (const std::optional<Datagram> datagram = socket->receive()) {
					hear(*datagram);
				}
			}
			std::erase_if(known, [this](const Known& other) { return now() - other.heard > kForgetSeconds; });
			if (now() >= nextHello) {
				nextHello = now() + kHelloSeconds;
				greet();
			}
			if (now() >= nextPing) {
				nextPing = now() + kPingSeconds;
				measure();
			}
		}
	}

	void greet() {
		ByteWriter hello = startMessage(Kind::Hello);
		hello.addNumber(id);
		hello.addNumber(rules);
		hello.addText(name);
		for (const ENetAddress& target : targets) {
			line.send(target, hello.bytes());
		}
		for (const Known& other : known) { // también a quien no sale de `targets`
			line.send(other.address, hello.bytes());
		}
	}

	void hear(const Datagram& datagram) {
		ByteReader reader(datagram.bytes);
		if (reader.takeText() != kTag) {
			return;
		}
		const Kind kind = static_cast<Kind>(reader.take());
		const std::uint64_t number = reader.takeNumber();
		if (kind == Kind::Hello) {
			const std::uint64_t itsRules = reader.takeNumber();
			const std::string itsName = cleanName(reader.takeText());
			if (reader.isFine() && reader.isOver() && number != id) {
				meet(static_cast<std::uint32_t>(number), datagram.from, itsName, itsRules == rules);
			}
			return;
		}
		if (!reader.isFine() || !reader.isOver()) {
			return;
		}
		if (kind == Kind::Ping) {
			ByteWriter pong = startMessage(Kind::Pong);
			pong.addNumber(number);
			line.send(datagram.from, pong.bytes());
		} else if (kind == Kind::Pong) {
			for (Known& other : known) {
				const auto ping = std::find_if(other.pings.begin(), other.pings.end(), [&](const Ping& one) { return one.number == number && one.took < 0; });
				if (ping != other.pings.end() && isSame(other.address, datagram.from)) {
					ping->took = now() - ping->sent;
				}
			}
		}
	}

	void meet(std::uint32_t itsId, const ENetAddress& from, const std::string& itsName, bool isSameVersion) {
		auto other = std::find_if(known.begin(), known.end(), [&](const Known& one) { return one.id == itsId; });
		if (other == known.end()) {
			if (known.size() >= kMostComputers) {
				return;
			}
			other = known.insert(known.end(), Known{.id = itsId, .address = from, .computer = {}, .found = now(), .heard = 0, .pings = {}});
			nextHello = 0; // que él también lo sepa enseguida
		}
		// Con dos redes a la vez se le oye por las dos. Se queda la que conteste.
		if (other->computer.ping < 0) {
			other->address = from;
		}
		other->heard = now();
		other->computer.name = itsName;
		other->computer.address = nameOf(other->address);
		other->computer.isSameVersion = isSameVersion;
	}

	void measure() {
		std::vector<Computer> all;
		for (Known& other : known) {
			ByteWriter ping = startMessage(Kind::Ping);
			ping.addNumber(++lastPing);
			other.pings.push_back({.number = lastPing, .sent = now()});
			if (other.pings.size() > kMostPings) {
				other.pings.pop_front();
			}
			line.send(other.address, ping.bytes());
			summarize(other);
			all.push_back(other.computer);
		}
		const std::lock_guard lock(mutex);
		shown = std::move(all);
	}

	void summarize(Known& other) const {
		std::vector<double> times;
		std::size_t late = 0;
		for (const Ping& ping : other.pings) {
			if (ping.took >= 0) {
				times.push_back(ping.took);
			} else if (now() - ping.sent > kLateSeconds) {
				++late;
			}
		}
		Computer& computer = other.computer;
		computer.isMeasuring = times.size() + late < 5 && now() - other.found < 2;
		computer.lost = times.empty() && late == 0 ? 0 : static_cast<int>((late * 100 + times.size() + late - 1) / (times.size() + late));
		computer.ping = computer.slowest = -1;
		if (!times.empty()) {
			std::sort(times.begin(), times.end());
			const auto inMilliseconds = [](double seconds) { return static_cast<int>(seconds * 1000 + 0.5); };
			computer.ping = inMilliseconds(times[times.size() / 2]);
			computer.slowest = inMilliseconds(times[(times.size() - 1) * 19 / 20]);
		}
	}

	void watchFirewall(std::stop_token stop) {
		while (!stop.stop_requested()) {
			const FirewallReport report = checkFirewall();
			std::unique_lock lock(mutex);
			firewall = report;
			alarm.wait_for(lock, stop, kFirewallWait, [] { return false; });
		}
	}
};

NetworkTest::NetworkTest(const std::string& name, const std::string& address, bool isLocal, const NetworkPorts& ports) : m_worker(std::make_unique<Worker>()) {
	Worker& worker = *m_worker;
	worker.name = name;
	worker.openPorts(ports, isLocal);
	std::vector<std::string> places;
	if (isLocal) {
		places.push_back("127.0.0.1");
	} else {
		for (const LocalNetwork& network : listNetworks()) {
			places.push_back(network.broadcast);
		}
		places.push_back(address);
	}
	for (const std::string& place : places) {
		for (const int port : {ports.search, ports.game}) { // en un router puede estar abierto solo el de jugar
			if (const std::optional<ENetAddress> target = addressOf(place, port)) {
				worker.targets.push_back(*target);
			}
		}
	}
	worker.talking = std::jthread([&worker](std::stop_token stop) { worker.talk(stop); });
	worker.watching = std::jthread([&worker](std::stop_token stop) { worker.watchFirewall(stop); });
}

NetworkTest::~NetworkTest() = default;

std::vector<NetworkTest::Computer> NetworkTest::computers() const {
	const std::lock_guard lock(m_worker->mutex);
	return m_worker->shown;
}

FirewallReport NetworkTest::firewall() const {
	const std::lock_guard lock(m_worker->mutex);
	return m_worker->firewall;
}

bool NetworkTest::arePortsFree() const {
	return m_worker->arePortsFree;
}

NetworkPorts NetworkTest::ports() const {
	return {m_worker->line.port(), m_worker->door.port()};
}

NetworkQuality rateNetwork(const NetworkTest::Computer& computer) {
	if (!computer.isSameVersion) {
		return NetworkQuality::OtherVersion;
	}
	if (computer.ping < 0) {
		return computer.isMeasuring ? NetworkQuality::Measuring : NetworkQuality::Silent;
	}
	if (computer.isMeasuring) {
		return NetworkQuality::Measuring;
	}
	// Alguno suelto que se pierde no se nota: el siguiente lleva lo mismo (lockstep.h).
	if (computer.lost <= 3 && computer.slowest <= 60) {
		return NetworkQuality::Good;
	}
	return computer.lost <= 10 && computer.slowest <= 200 ? NetworkQuality::Fair : NetworkQuality::Poor;
}

} // namespace meshmaze
