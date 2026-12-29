#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/fog.h"
#include "core/gas.h"
#include "core/hearing.h"
#include "core/recording.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr int kLength = 12;

// Un pasillo recto de doce celdas, con gas en las que se digan.
Blueprint createCorridor(const std::vector<int>& gassy, std::vector<ItemPlan> items = {}) {
	Blueprint plan = createEmptyBlueprint({kLength, 1, 2}); // la otra fila no se usa: es lo más estrecho que puede ser un nivel
	plan.layout.exit = kLength - 1;
	for (int x = 0; x < kLength - 1; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	plan.items = std::move(items);
	for (const int cell : gassy) {
		plan.gases[cell] = Gas::Green;
	}
	return plan;
}

int countEvents(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

void wait(Session& session, double seconds) {
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
}

bool hasProblem(const Blueprint& plan, const std::string& text) {
	const std::vector<Problem> problems = checkBlueprint(plan);
	return std::any_of(problems.begin(), problems.end(), [&](const Problem& problem) { return problem.text.find(text) != std::string::npos; });
}

} // namespace

TEST_CASE("El gas quita corazones a quien lo respira, y nada con la careta puesta") {
	const Blueprint plan = createCorridor({2, 3, 4, 5, 6}, {});
	Session bare(plan);
	CHECK(bare.hasHearts());
	REQUIRE(bare.hasMask()); // hay gas y ninguna careta: la lleva desde el principio, quitada
	CHECK_FALSE(bare.isMaskOn());
	Bot walker(bare);
	walker.usesMask = false;
	REQUIRE(walker.goTo(3)); // dos celdas se cruzan sin perder nada
	std::vector<GameEvent> events = bare.takeEvents();
	CHECK(countEvents(events, GameEvent::GasBreathed) == 1);
	CHECK(countEvents(events, GameEvent::Gassed) == 0);
	CHECK(bare.isChoking());
	CHECK_FALSE(bare.isPoisoned());
	CHECK_FALSE(bare.isBurning());
	wait(bare, 2 * kGasSeconds);
	events = bare.takeEvents();
	CHECK(countEvents(events, GameEvent::Gassed) == 2);
	CHECK(bare.hearts() == bare.fullHearts() - 2);
	wait(bare, kGasSeconds);
	CHECK(countEvents(bare.takeEvents(), GameEvent::Suffocated) == 1);
	CHECK(bare.currentCell() == plan.layout.start);

	Session masked(plan);
	masked.toggleMask();
	CHECK(masked.isMaskOn());
	CHECK(countEvents(masked.takeEvents(), GameEvent::MaskMoved) == 1);
	wait(masked, 2 * kMaskSeconds);
	CHECK(masked.maskShare() == 1);
	REQUIRE(Bot(masked).goTo(4));
	wait(masked, 10);
	CHECK(masked.hearts() == masked.fullHearts());
	CHECK(masked.heat() == 0);
	REQUIRE(Bot(masked).goTo(kLength - 1));
	CHECK((masked.medals() & MedalUnhurt) != 0);
	masked.takeEvents();
	masked.toggleMask(); // al acabar ya no se toca nada
	CHECK(masked.takeEvents().empty());

	// Quitársela dentro es volver a respirarlo.
	Session hasty(plan);
	hasty.toggleMask();
	REQUIRE(Bot(hasty).goTo(4));
	hasty.toggleMask();
	wait(hasty, 1.2 * kGasSeconds);
	CHECK(hasty.hearts() == hasty.fullHearts() - 1);
}

TEST_CASE("El gas marea, y se pasa al salir") {
	const Blueprint plan = createCorridor({2, 3, 4});
	Session session(plan);
	Bot bot(session);
	bot.usesMask = false;
	REQUIRE(bot.goTo(1));
	CHECK(session.dizziness() == 0);
	REQUIRE(bot.goTo(2));
	wait(session, kGasSeconds / 4);
	const double little = session.dizziness();
	CHECK(little > 0);
	CHECK(little < 1);
	wait(session, kGasSeconds);
	CHECK(session.dizziness() == 1); // de ahí no pasa
	session.toggleMask();			 // con la careta puesta ya no se respira
	wait(session, kDizzySeconds / 2);
	CHECK(session.dizziness() == doctest::Approx(0.5).epsilon(0.02));
	wait(session, kDizzySeconds);
	CHECK(session.dizziness() == 0);

	session.toggleMask();
	wait(session, 5 * kGasSeconds); // al caer vuelve al principio, y despejado
	CHECK(session.timesCaught() == 1);
	CHECK(session.dizziness() == 0);

	Session safe(plan);
	Cheats cheats;
	cheats.set(Cheat::God, true);
	safe.setCheats(cheats);
	Bot other(safe);
	other.usesMask = false;
	REQUIRE(other.goTo(3));
	wait(safe, kGasSeconds);
	CHECK(safe.dizziness() == 0);
}

TEST_CASE("La careta se coge del suelo, y con una basta") {
	const Blueprint plan = createCorridor({4, 5, 6}, {{ItemKind::Mask, 1}, {ItemKind::Mask, 2}});
	CHECK_FALSE(startsWithMask(plan));
	Session session(plan);
	CHECK_FALSE(session.hasMask());
	session.toggleMask(); // sin ella no pasa nada
	CHECK_FALSE(session.isMaskOn());
	CHECK(session.takeEvents().empty());
	REQUIRE(Bot(session).goTo(1));
	CHECK(session.hasMask());
	CHECK_FALSE(session.isMaskOn());
	CHECK(countEvents(session.takeEvents(), GameEvent::MaskTaken) == 1);
	CHECK_FALSE(session.isByGas());
	REQUIRE(Bot(session).goTo(2));
	CHECK(countEvents(session.takeEvents(), GameEvent::ItemLeft) == 1);
	CHECK_FALSE(session.hasTaken(session.items()[1]));
	REQUIRE(Bot(session).goTo(3));
	CHECK(session.isByGas());
	CHECK_FALSE(session.isInGas());

	Session clean(createCorridor({}));
	CHECK_FALSE(clean.hasMask()); // donde no hay gas, no hace falta
}

TEST_CASE("El traje, los trucos y el inicio también libran del gas; bajo el agua no lo hay") {
	Blueprint plan = createCorridor({0, 2, 3, 4}, {{ItemKind::Suit, 1}});
	Session suited(plan);
	wait(suited, 5);
	CHECK(suited.heat() == 0); // en el inicio
	REQUIRE(Bot(suited).goTo(1));
	Bot walker(suited);
	walker.usesMask = false;
	REQUIRE(walker.goTo(3));
	wait(suited, 5);
	CHECK(suited.hearts() == suited.fullHearts());

	plan.items.clear();
	Session god(plan);
	Cheats cheats;
	cheats.set(Cheat::God, true);
	god.setCheats(cheats);
	Bot other(god);
	other.usesMask = false;
	REQUIRE(other.goTo(3));
	wait(god, 5);
	CHECK(god.hearts() == god.fullHearts());

	plan.waters[3] = Water::Deep;
	Session diver(plan);
	Bot third(diver);
	third.usesMask = false;
	REQUIRE(third.goTo(3));
	CHECK_FALSE(diver.isInGas());
	wait(diver, 3); // se le pasa lo de la celda de antes
	CHECK_FALSE(diver.isChoking());
}

TEST_CASE("El gas tapa la vista como la niebla, y a los vigilantes no les hace nada") {
	Blueprint plan = createCorridor({4, 5, 6});
	CHECK(isFogBetween(plan, 1, 8));
	CHECK(isFogBetween(plan, 4, 4));
	CHECK_FALSE(isFogBetween(plan, 0, 3));
	const std::vector<Mist> mist = thickenFog(plan);
	CHECK(mist[4].thickness == 1);
	CHECK(mist[4].gas == Gas::Green);
	CHECK((mist[3].thickness > 0 && mist[3].thickness < 1)); // queda algo en la celda de al lado
	CHECK(mist[3].gas == Gas::Green);
	CHECK(mist[2].thickness == 0);

	plan.guards = {{10, Patrol::Still}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(5));
	CHECK(session.isInFog());
	CHECK(session.isInGas());
	CHECK(session.isHidden());
	CHECK_FALSE(session.isChased());
	CHECK(session.guards()[0].isAlive());
	CHECK_FALSE(isSilent(hearGas(session)));
	CHECK(isSilent(hearGas(Session(createCorridor({})))));
}

TEST_CASE("Las comprobaciones avisan de demasiado gas y de una careta que no sirve") {
	std::vector<int> long_ = {2, 3, 4, 5, 6, 7, 8, 9, 10};
	CHECK(checkBlueprint(createCorridor(long_)).empty()); // la lleva puesta desde el principio, si quiere
	CHECK(hasProblem(createCorridor(long_, {{ItemKind::Mask, kLength - 2}}), "too much gas"));
	CHECK_FALSE(hasProblem(createCorridor(long_, {{ItemKind::Mask, 1}}), "too much gas"));
	CHECK_FALSE(hasProblem(createCorridor(long_, {{ItemKind::Mask, kLength - 2}, {ItemKind::Suit, 1}}), "too much gas"));
	CHECK_FALSE(hasProblem(createCorridor({4, 5}, {{ItemKind::Mask, 8}}), "too much gas")); // poco: se cruza sin ella
	CHECK(hasProblem(createCorridor({}, {{ItemKind::Mask, 1}}), "but no gas"));
	Blueprint shut = createCorridor({4}, {{ItemKind::Mask, kLength - 1}});
	shut.layout.exit = 6;
	setLink(shut.layout, 8, East, false);
	CHECK(hasProblem(shut, "gas mask that can't be reached"));
	CHECK(createCorridor({4}, {{ItemKind::Medikit, 1}}).takesHearts());
}

TEST_CASE("El gas y la careta se guardan en el fichero del nivel, y en los que no los llevan no cambia nada") {
	Blueprint plan = createCorridor({3, 4, 5}, {{ItemKind::Mask, 1}});
	plan.gases[4] = Gas::Yellow;
	plan.gases[5] = Gas::Violet;
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("\ngas 1\n...gyv......\n............\n") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->gases == plan.gases);
	CHECK(read->items == plan.items);
	CHECK(writeBlueprint(*read) == text);
	const std::string clean = writeBlueprint(createCorridor({}));
	CHECK(clean.find("gas") == std::string::npos);
	CHECK(clean.find("mask") == std::string::npos);
}

TEST_CASE("En el editor se pinta gas de cada color, y quita la niebla de esa celda") {
	Editor editor(createCorridor({}));
	editor.tool = Tool::Light;
	const auto paint = [&](LightOption option, int cell, bool isErasing = false) {
		editor.light = option;
		editor.press({cell, -1}, isErasing);
		editor.release();
	};
	paint(LightOption::Fog, 3);
	paint(LightOption::VioletGas, 3);
	paint(LightOption::GreenGas, 4);
	CHECK(editor.blueprint().gases[3] == Gas::Violet);
	CHECK_FALSE(editor.blueprint().foggy[3]);
	CHECK(editor.blueprint().gases[4] == Gas::Green);
	paint(LightOption::Fog, 4);
	CHECK(editor.blueprint().gases[4] == Gas::None);
	CHECK(editor.blueprint().foggy[4]);
	paint(LightOption::YellowGas, 3, true); // se quita con cualquiera de los tres
	CHECK(editor.blueprint().gases[3] == Gas::None);
	paint(LightOption::YellowGas, 4, true); // y así no se toca la niebla
	CHECK(editor.blueprint().foggy[4]);
	paint(LightOption::YellowGas, 5);
	editor.resize({kLength + 2, 1, 2});
	CHECK(editor.blueprint().gases[5] == Gas::Yellow);
	CHECK(editor.blueprint().gases.size() == 2 * (kLength + 2));
	editor.undo();
	editor.undo();
	CHECK_FALSE(editor.blueprint().hasGas());
}

TEST_CASE("Ponerse la careta se graba con la partida") {
	const Blueprint plan = createCorridor({2, 3});
	Session session(plan);
	Recording recording;
	recording.blueprint = plan;
	const auto give = [&](const Order& order) {
		giveOrder(session, order);
		recording.add(order);
	};
	give({Order::Kind::Mask});
	give(stepOrder({1, 0, false, false}));
	CHECK(session.isMaskOn());
	const std::optional<Recording> read = Recording::fromText(recording.toText());
	REQUIRE(read);
	CHECK(read->orders == recording.orders);
	Session again(read->blueprint);
	for (const Order& order : read->orders) {
		giveOrder(again, order);
	}
	CHECK(again.isMaskOn());
	CHECK(again.maskShare() == session.maskShare());
}

TEST_CASE("En la campaña hay gas en el laboratorio, la ventilación, el reactor, el silo, el hospital y la estación espacial. En el primero, sin la careta no se sale con la llave, y con ella no cuesta nada") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		const Blueprint plan = createBlueprint(level);
		CHECK(plan.hasGas() == (level.id == "h43" || level.id == "n22" || level.id == "h48" || level.id == "h67" || level.id == "h76" || level.id == "h77"));
		CHECK((!plan.hasItem(ItemKind::Mask) || plan.hasGas()));
		if (level.id != "h43") {
			continue;
		}
		Blueprint empty = plan;
		empty.guards.clear();
		for (const bool usesMask : {false, true}) {
			CAPTURE(usesMask);
			Session session(empty);
			Bot bot(session);
			bot.usesMask = usesMask;
			const bool hasArrived = bot.goTo(session.locks()[0].keyCell) && bot.goTo(session.maze().exit);
			CHECK(hasArrived == usesMask);
			CHECK((session.hearts() == session.fullHearts() && session.timesCaught() == 0) == usesMask);
		}
	}
}

TEST_CASE("El gas de los laberintos al azar deja llegar a la careta y a la salida") {
	int lying = 0;
	int worn = 0;
	for (int number = 0; number < 160; ++number) {
		Level level = createRandomLevel(static_cast<Difficulty>(1 + number % 4), "gas" + std::to_string(number));
		level.gases = number % (kMaxGases + 1);
		level.cables = level.grenades = level.bystanders = 0; // van detrás, donde no hay gas
		level.lows = level.hoists = 0; // y estos, donde no hay careta
		const Blueprint plan = createBlueprint(level);
		CAPTURE(number);
		CHECK(createBlueprint(level).gases == plan.gases);
		if (level.gases == 0) {
			CHECK_FALSE(plan.hasGas());
			CHECK_FALSE(plan.hasItem(ItemKind::Mask));
			continue;
		}
		REQUIRE(plan.hasGas());
		lying += plan.hasItem(ItemKind::Mask);
		worn += startsWithMask(plan);
		const std::vector<int> steps = stepsFrom(plan.layout, plan.layout.start);
		for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
			CHECK((plan.gases[cell] == Gas::None || (steps[cell] > 2 && !plan.foggy[cell] && !isDeep(plan.waters[cell]))));
		}
		CHECK_FALSE(hasProblem(plan, "too much gas"));
		CHECK_FALSE(hasProblem(plan, "gas mask"));
		// Sin nada más, el mismo laberinto: el gas va detrás de todo.
		level.gases = 0;
		Blueprint without = plan;
		without.gases.assign(without.gases.size(), Gas::None);
		std::erase_if(without.items, [](const ItemPlan& item) { return item.kind == ItemKind::Mask; });
		CHECK(writeBlueprint(createBlueprint(level)) == writeBlueprint(without));
	}
	CHECK(lying > 30);
	CHECK(worn > 30);
}
