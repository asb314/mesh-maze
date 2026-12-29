// Intercambiar niveles con quienes están en la partida, mientras se espera: cada persona elige cuáles ofrece, y se queda con los que
// quiera de las demás. Todo esto es de App; los niveles los lleva y los trae Company.
#include "game/app.h"

#include "core/language.h"
#include "core/level_code.h"
#include "view/palette.h"

#include <algorithm>

namespace meshmaze {

// Lo que ofrecen las demás, seguido.
std::vector<App::OfferedCard> App::listOffered() const {
	std::vector<OfferedCard> cards;
	for (const Company::Offer& offer : m_company->offers()) {
		for (std::size_t i = 0; i < offer.levels.size(); ++i) {
			cards.push_back({std::to_string(offer.from) + "/" + std::to_string(i), &offer, &offer.levels[i]});
		}
	}
	return cards;
}

MenuItem App::exchangeItem() {
	const std::size_t count = listOffered().size();
	return {count > 0 ? tr("Exchange levels · {}", count) : tr("Exchange levels"), [this] {
				m_page = 0;
				openScreen(Screen::Exchange);
			}};
}

// Manda los que se han elegido, tal como están ahora: alguno puede haber cambiado, o ya no estar.
void App::offerLevels() {
	std::vector<Company::OfferedLevel> levels;
	for (const std::string& path : m_offered) {
		if (const LevelFile* file = m_library.find(path); file && file->isPlayable()) {
			levels.push_back({file->blueprint.name, file->blueprint.author, writeLevelCode(file->blueprint)});
		}
	}
	m_company->offer(levels);
}

void App::buildExchangeMenu() {
	const std::vector<OfferedCard> cards = listOffered();
	std::vector<std::string> keys;
	m_ownedCards.clear();
	for (const OfferedCard& card : cards) {
		keys.push_back(card.key);
		std::string error;
		const std::optional<Blueprint> blueprint = readLevelCode(card.level->code, error);
		if (blueprint && m_library.findSame(*blueprint)) {
			m_ownedCards.insert(card.key);
		}
	}
	std::vector<MenuItem> items = {{m_offered.empty() ? tr("Offer yours") : trCount(static_cast<long long>(m_offered.size()), "You offer 1", "You offer {}"), [this] {
										m_library.refresh();
										m_page = 0;
										openScreen(Screen::Offering);
									}}};
	addFileCards(items, keys, "", [this](const std::string& key) {
		for (const OfferedCard& card : listOffered()) {
			if (card.key == key) {
				receiveLevel(std::string(card.level->code)); // se enseña igual que uno pegado, y ahí se comprueba
				return;
			}
		}
	});
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items, kFileColumns);
}

void App::buildOfferingMenu() {
	std::vector<std::string> paths;
	for (const LevelFile& file : m_library.files()) {
		if (file.isPlayable()) {
			paths.push_back(file.path);
		}
	}
	std::vector<MenuItem> items;
	addFileCards(items, paths, "", [this](const std::string& path) {
		if (m_offered.erase(path) == 0 && m_offered.size() < Company::kMostOffered) {
			m_offered.insert(path);
		}
		offerLevels();
	});
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items, kFileColumns);
}

void App::drawExchange() {
	const float middle = m_canvas.width() / 2;
	const std::vector<OfferedCard> cards = listOffered();
	m_canvas.drawText(tr("Exchange levels"), 44, middle, 40, palette::kText, Align::Center);
	drawFileCards([&](const std::string& key, const Rect& rect) {
		const auto card = std::find_if(cards.begin(), cards.end(), [&](const OfferedCard& other) { return other.key == key; });
		if (card == cards.end()) {
			return false;
		}
		const float cardMiddle = rect.x + rect.w / 2;
		const float width = rect.w - 20;
		const auto& [name, author, code] = *card->level;
		m_canvas.drawText(m_canvas.shorten(name, 18, width), 18, cardMiddle, rect.y + 10, palette::kText, Align::Center);
		if (!author.empty()) {
			m_canvas.drawText(m_canvas.shorten(tr("By {}", author), 14, width), 14, cardMiddle, rect.y + 36, palette::kTextDim, Align::Center);
		}
		if (!card->offer->person.empty()) {
			m_canvas.drawText(m_canvas.shorten(tr("Offered by {}", card->offer->person), 14, width), 14, cardMiddle, rect.y + 58, palette::kTextDim, Align::Center);
		}
		if (m_ownedCards.contains(key)) {
			m_canvas.drawText(tr("You have it"), 14, cardMiddle, rect.y + 82, palette::kGreen, Align::Center);
		}
		return true;
	});
	const char* text = cards.empty() ? tr("Nobody else has offered a level yet. The ones you offer will appear on their screens") : tr("Choose a level to look at it before you keep it");
	m_canvas.drawText(text, 17, middle, 630, palette::kTextDim, Align::Center);
}

void App::drawOffering() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText(tr("Offer your levels"), 44, middle, 40, palette::kText, Align::Center);
	drawFileCards([this](const std::string& path, const Rect& rect) {
		const LevelFile* file = m_library.find(path);
		if (!file) {
			return false;
		}
		const float cardMiddle = rect.x + rect.w / 2;
		const bool isOffered = m_offered.contains(path);
		m_canvas.drawText(m_canvas.shorten(file->blueprint.name, 18, rect.w - 20), 18, cardMiddle, rect.y + 10, palette::kText, Align::Center);
		if (!file->blueprint.author.empty()) {
			m_canvas.drawText(m_canvas.shorten(tr("By {}", file->blueprint.author), 14, rect.w - 20), 14, cardMiddle, rect.y + 36, palette::kTextDim, Align::Center);
		}
		m_canvas.drawText(isOffered ? tr("Offered") : tr("Not offered"), 16, cardMiddle, rect.y + 72, isOffered ? palette::kGreen : palette::kTextOff, Align::Center);
		return true;
	});
	m_canvas.drawText(tr("Choose the ones that the others can keep: up to {}", Company::kMostOffered), 17, middle, 630, palette::kTextDim, Align::Center);
}

} // namespace meshmaze
