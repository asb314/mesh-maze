// El descenso, en App: empezarlo o seguir con el que está a medias, elegir la mejora entre un piso y el siguiente, y cómo ha quedado. Las reglas
// están en core/descent.h.
#include "game/app.h"

#include "core/difficulty.h"
#include "core/language.h"
#include "game/hud.h"
#include "view/icons.h"
#include "view/palette.h"

#include <algorithm>

namespace meshmaze {

namespace {

ItemKind iconOf(const Offer& offer) {
	switch (offer.boon) {
	case Boon::Heart:
		return ItemKind::Heart;
	case Boon::Cure:
		return ItemKind::Medikit;
	case Boon::Armor:
		return ItemKind::Armor;
	case Boon::Weapon:
		return itemOf(offer.weapon);
	case Boon::Ammo:
		return ItemKind::Ammo;
	case Boon::Grenades:
		return ItemKind::Grenades;
	case Boon::Swiftness:
		return ItemKind::Strength;
	case Boon::Map:
		return ItemKind::Plan;
	case Boon::Friend:
		return ItemKind::Friend;
	case Boon::Mask:
		return ItemKind::Mask;
	case Boon::Treasure:
		return ItemKind::Idol;
	}
	return ItemKind::Heart;
}

// Un corazón por cada uno que puede tener, encendidos los que le quedan.
std::string drawnHearts(const Kit& kit, Skill skill) {
	std::string text;
	for (int i = 0; i < std::max(kit.hearts, kit.fullHearts(skill)); ++i) {
		text += i < kit.hearts ? "♥" : "♡";
	}
	return text;
}

} // namespace

// Lo que se lleva y por dónde va, en una línea.
std::string App::describeDescent(const Descent& descent) const {
	return tr("Depth {}", descent.kit.floor) + " · " + tr("{} points", descent.kit.points) + " · " + formatTime(descent.kit.seconds) + " · " + nameSkill(descent.skill);
}

// Empieza uno nuevo. Si había otro a medias, se pierde.
void App::startDescent() {
	const Skill skill = hordeSkill(); // de paseo no habría nadie de quien defenderse
	m_progress.descent = Descent{.seed = createSeed(), .skill = skill, .kit = startingKit(skill)};
	enterFloor();
}

// Sigue por donde iba: a elegir la mejora, o al principio del piso.
void App::enterFloor() {
	save();
	const Descent& descent = *m_progress.descent;
	m_origin = Origin::Descent;
	m_levelIndex = -1;
	if (descent.isChoosing) {
		openScreen(Screen::Boons);
		return;
	}
	Blueprint floor = createBlueprint(createDescentLevel(descent));
	floor.skill = descent.skill;
	startSession(floor);
}

// Ha salido de un piso, ha caído o lo ha dejado. Sin salida no hay siguiente.
void App::finishFloor() {
	if (m_session->isFinished() && !m_session->hasLost()) {
		m_progress.descent->kit = kitAfter(*m_session);
		m_progress.descent->isChoosing = true;
		save();
		openScreen(Screen::Boons);
		return;
	}
	m_progress.descent.reset();
	save();
	openResult();
}

void App::buildDescentMenu() {
	std::vector<MenuItem> items;
	if (m_progress.descent) {
		items.push_back({tr("Go on"), [this] { enterFloor(); }});
	}
	items.push_back({!m_progress.descent ? tr("Begin") : m_isRemoving ? tr("Press again: the other one will be lost") : tr("Begin a new one"), [this] {
						 if (m_progress.descent && !m_isRemoving) {
							 m_isRemoving = true;
							 buildMenu();
						 } else {
							 startDescent();
						 }
					 }});
	items.push_back(hordeSkillItem());
	if (!m_scores.scoresOf(kDescentTable).empty()) {
		items.push_back({tr("Best scores"), [this] { openScores(kDescentTable); }});
	}
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items);
}

void App::drawDescent() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText(tr("Descent"), 44, middle, 54, palette::kText, Align::Center);
	const char* lines[] = {
		tr("Random mazes, one below another, each harder than the last. How deep can you go?"),
		tr("You have only one life. Your hearts and weapons go down with you."),
		tr("After each maze you choose one improvement out of three."),
	};
	float y = 122;
	for (const char* line : lines) {
		m_canvas.drawText(line, 19, middle, y, palette::kTextDim, Align::Center);
		y += 28;
	}
	if (m_progress.descent) {
		m_canvas.drawText(tr("You have one half-way:") + std::string(" ") + describeDescent(*m_progress.descent), 21, middle, y + 24, palette::kGold, Align::Center);
	}
	m_menu.placeRows(middle, 300, 440);
	m_menu.drawRows(m_canvas);
}

// ---------------------------------------------------------------------------------------------
// Entre un piso y el siguiente
// ---------------------------------------------------------------------------------------------

void App::buildBoonsMenu() {
	std::vector<MenuItem> items;
	const Descent& descent = *m_progress.descent;
	for (const Offer& offer : listOffers(descent.kit, descent.skill, descent.seed)) {
		items.push_back({nameOffer(offer), [this, offer] {
							 Descent& chosen = *m_progress.descent;
							 accept(offer, chosen.kit, chosen.skill);
							 chosen.isChoosing = false;
							 enterFloor();
						 }});
	}
	items.push_back({tr("Main menu"), [this] { openScreen(Screen::Title); }});
	m_menu.setItems(items, static_cast<int>(kOffers));
}

void App::drawBoons() {
	const float middle = m_canvas.width() / 2;
	const Descent& descent = *m_progress.descent;
	const Kit& kit = descent.kit;
	m_canvas.drawText(tr("Depth {} cleared!", kit.floor - 1), 48, middle, 70, palette::kGold, Align::Center);
	m_canvas.drawText(drawnHearts(kit, descent.skill), 34, middle, 142, palette::kRed, Align::Center);
	m_canvas.drawText(tr("{} points", kit.points) + " · " + formatTime(kit.seconds), 21, middle, 196, palette::kText, Align::Center);
	m_canvas.drawText(tr("Choose what you take down to depth {}", kit.floor), 21, middle, 254, palette::kTextDim, Align::Center);

	const std::vector<Offer> offers = listOffers(kit, descent.skill, descent.seed);
	constexpr float kGap = 18;
	const float width = std::min(360.0f, (m_canvas.width() - 4 * kGap) / static_cast<float>(kOffers));
	const float left = middle - (width * static_cast<float>(offers.size()) + kGap * static_cast<float>(offers.size() - 1)) / 2;
	const auto count = static_cast<int>(offers.size());
	for (int i = 0; i < count; ++i) {
		const Rect card = {left + static_cast<float>(i) * (width + kGap), 300, width, 190};
		m_menu.place(i, card);
		m_canvas.fillRect(card, i == m_menu.selected() ? palette::kButtonSelected : palette::kButton, 12);
		const ItemKind kind = iconOf(offers[i]);
		constexpr float kIcon = 2;
		drawItemIcon(m_canvas, card.x + card.w / 2 - 15 * kIcon, card.y + 54, kind, palette::kItems[static_cast<int>(kind)], kIcon);
		m_canvas.drawText(nameOffer(offers[i]), 24, card.x + card.w / 2, card.y + 98, palette::kText, Align::Center);
		const std::string text = describeOffer(offers[i], kit);
		const float size = std::min(16.0f, 16 * (card.w - 24) / m_canvas.textWidth(text, 16)); // en una ventana estrecha, letra más pequeña
		m_canvas.drawText(text, size, card.x + card.w / 2, card.y + 142, palette::kTextDim, Align::Center);
	}
	const Rect button = {middle - 150, 540, 300, 46};
	m_menu.place(count, button);
	m_canvas.fillRect(button, m_menu.selected() == count ? palette::kButtonSelected : palette::kButton, 9);
	m_canvas.drawTextIn(button, m_menu.items()[count].label, 20, palette::kText);
	m_canvas.drawText(tr("You can leave it here and go on another day"), 16, middle, 598, palette::kTextDim, Align::Center);
}

// ---------------------------------------------------------------------------------------------
// La pausa y el final
// ---------------------------------------------------------------------------------------------

void App::buildDescentPausedMenu() {
	m_menu.setItems({
		{tr("Continue"), [this] { openScreen(Screen::Playing); }},
		{m_isRemoving ? tr("Press again to finish here") : tr("Finish here"), [this] {
			 if (m_isRemoving) {
				 finishFloor();
			 } else {
				 m_isRemoving = true;
				 buildMenu();
			 }
		 }},
		recordingItem(),
		photoItem(),
		{tr("Options"), [this] { openAside(Screen::Options); }},
		{tr("How to play"), [this] { openAside(Screen::Help); }},
		{tr("Leave: this maze will start again"), [this] { openScreen(Screen::Title); }},
	});
}

void App::buildDescentWonMenu() {
	std::vector<MenuItem> items = {{tr("Begin a new one"), [this] { startDescent(); }}};
	if (!m_scores.scoresOf(kDescentTable).empty()) {
		items.push_back({tr("Best scores"), [this] { openScores(kDescentTable); }});
	}
	items.push_back({tr("See your route"), [this] { openScreen(Screen::Review); }});
	if (!m_recording.isTooLong()) {
		items.push_back({tr("Watch the replay"), [this] { watch(m_recording); }});
	}
	items.push_back(recordingItem());
	items.push_back({tr("Main menu"), [this] { openScreen(Screen::Title); }});
	m_menu.setItems(items);
}

void App::drawDescentResult() {
	const float middle = m_canvas.width() / 2;
	const Kit& kit = *m_session->rules().kit;
	m_canvas.drawText(tr("You got down to depth {}", kit.floor), 48, middle, 74, palette::kText, Align::Center);
	m_canvas.drawText(tr("Descent") + skillSuffix(m_session->blueprint().skill) + " · " + formatTime(kit.seconds + m_session->seconds()), 19, middle, 142, palette::kTextDim, Align::Center);
	m_canvas.drawText(std::to_string(pointsOf(*m_session, 0)), 64, middle, 176, palette::kGold, Align::Center);
	m_canvas.drawText(tr("points"), 17, middle, 262, palette::kTextDim, Align::Center);
	if (m_session->hasCheated()) {
		m_canvas.drawText(tr("With cheats, it does not go to the table"), 19, middle, 298, palette::kTextDim, Align::Center);
	}
	m_menu.placeRows(middle, 354, 360);
	m_menu.drawRows(m_canvas);
}

} // namespace meshmaze
