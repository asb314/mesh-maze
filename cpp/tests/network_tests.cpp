// La prueba de la red, entre varias partes de este mismo programa. Todo por 127.0.0.1, que no sale del ordenador.
#include "net/network_test.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <chrono>
#include <functional>
#include <memory>
#include <thread>

using namespace meshmaze;

namespace {

bool waitUntil(const std::function<bool()>& isDone, double limit = 6) {
	const auto start = std::chrono::steady_clock::now();
	while (std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() < limit) {
		if (isDone()) {
			return true;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	return false;
}

bool isAnswering(const NetworkTest& test, std::size_t count) {
	const std::vector<NetworkTest::Computer> others = test.computers();
	return others.size() == count && std::all_of(others.begin(), others.end(), [](const auto& other) { return other.ping >= 0 && !other.isMeasuring; });
}

} // namespace

TEST_CASE("Los ordenadores que prueban la red se encuentran, se miden y se olvidan") {
	const NetworkTest first("Ana", "", true, {.game = 0, .search = 0});
	CHECK(first.arePortsFree());
	auto second = std::make_unique<NetworkTest>("Leo", "", true, first.ports());
	CHECK_FALSE(second->arePortsFree()); // los tiene la primera
	REQUIRE(waitUntil([&] { return isAnswering(first, 1) && isAnswering(*second, 1); }));
	CHECK(first.computers()[0].name == "Leo");
	CHECK(second->computers()[0].name == "Ana");
	const NetworkTest::Computer leo = first.computers()[0];
	CHECK(leo.address == "127.0.0.1");
	CHECK(leo.isSameVersion);
	CHECK(leo.ping <= leo.slowest);
	CHECK(leo.lost <= 20); // con el ordenador muy ocupado, alguno puede llegar tarde

	second.reset();
	CHECK(waitUntil([&] { return first.computers().empty(); }));
}

TEST_CASE("Qué tal se jugará, según lo que se ha medido") {
	const auto rate = [](int ping, int slowest, int lost) { return rateNetwork({.isMeasuring = false, .ping = ping, .slowest = slowest, .lost = lost}); };
	CHECK(rate(2, 9, 0) == NetworkQuality::Good);
	CHECK(rate(2, 9, 2) == NetworkQuality::Good); // uno de cincuenta
	CHECK(rate(5, 120, 0) == NetworkQuality::Fair); // normalmente bien, pero a ratos no
	CHECK(rate(80, 110, 0) == NetworkQuality::Fair);
	CHECK(rate(5, 9, 30) == NetworkQuality::Poor);
	CHECK(rate(300, 400, 0) == NetworkQuality::Poor);
	CHECK(rate(-1, -1, 100) == NetworkQuality::Silent);
	CHECK(rateNetwork({}) == NetworkQuality::Measuring);
	CHECK(rateNetwork({.isSameVersion = false, .isMeasuring = false, .ping = 2, .slowest = 3}) == NetworkQuality::OtherVersion);
}
