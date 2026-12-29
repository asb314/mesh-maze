#include "base/menu.h"

#include "base/theme.h"

#include <algorithm>
#include <utility>

namespace meshmaze {

namespace {

constexpr float kRowHeight = 46;
constexpr float kGap = 10;

} // namespace

void Menu::setItems(std::vector<MenuItem> items, int columns) {
	m_items = std::move(items);
	m_columns = columns;
	m_selected = std::clamp(m_selected, 0, std::max(0, static_cast<int>(m_items.size()) - 1));
}

bool Menu::move(int columns, int rows) {
	if (m_items.empty()) {
		return false;
	}
	if (columns != 0 && m_columns == 1) {
		// Copia a propósito: al cambiar un valor se rehace el menú, y con él esta misma función.
		const auto change = m_items[m_selected].change;
		if (!change) {
			return false;
		}
		change(columns);
		return true;
	}
	const auto count = static_cast<int>(m_items.size());
	int target = m_selected + columns + rows * m_columns;
	if (m_columns == 1) { // una lista da la vuelta, y se salta las que no se pueden elegir
		for (target = (target + count) % count; !m_items[target].enabled && target != m_selected;) {
			target = (target + rows + count) % count;
		}
	}
	if (m_columns > 1 && rows > 0 && target >= count && m_selected / m_columns < (count - 1) / m_columns) {
		target = count - 1; // debajo no hay nada, pero sí en esa fila
	}
	if (target < 0 || target >= count || target == m_selected || !m_items[target].enabled) {
		return false;
	}
	m_selected = target;
	return true;
}

bool Menu::pick() {
	if (m_items.empty() || !m_items[m_selected].enabled) {
		return false;
	}
	const auto pick = m_items[m_selected].pick; // copia, por lo mismo que en move()
	if (!pick) {
		return move(1, 0);
	}
	pick();
	return true;
}

bool Menu::hover(float x, float y) {
	for (int i = 0; i < static_cast<int>(m_items.size()); ++i) {
		if (m_items[i].enabled && m_items[i].rect.contains(x, y)) {
			return std::exchange(m_selected, i) != i;
		}
	}
	return false;
}

bool Menu::click(float x, float y) {
	for (int i = 0; i < static_cast<int>(m_items.size()); ++i) {
		const MenuItem& item = m_items[i];
		if (!item.enabled || !item.rect.contains(x, y)) {
			continue;
		}
		m_selected = i;
		if (item.change) {
			// El valor ocupa la mitad derecha: pinchar en su izquierda lo baja y en su derecha lo sube.
			const float place = (x - item.rect.x) / item.rect.w;
			return place > 0.5f && move(place < 0.75f ? -1 : 1, 0);
		}
		return pick();
	}
	return false;
}

void Menu::placeRows(float centerX, float top, float width, float bottom, int loose) {
	// Si son tantas que no caben hasta `bottom`, un poco más bajas.
	const int rows = static_cast<int>(m_items.size()) - loose;
	const float room = (bottom - top) / static_cast<float>(std::max(rows, 1));
	const float step = std::min(kRowHeight + kGap, room);
	for (int i = 0; i < rows; ++i) {
		m_items[i].rect = {centerX - width / 2, top, width, step - kGap};
		top += step;
	}
}

void Menu::placeTwoColumns(float centerX, float top, float width, float bottom, int loose) {
	const int count = static_cast<int>(m_items.size()) - loose;
	const int rows = (count + 1) / 2;
	const float step = std::min(kRowHeight + kGap, (bottom - top) / static_cast<float>(std::max(rows, 1)));
	const float height = std::max(step - kGap, 0.86f * step); // si están apretadas, también con menos hueco entre ellas
	for (int i = 0; i < count; ++i) {
		const float left = i < rows ? centerX - width - kGap / 2 : centerX + kGap / 2;
		m_items[i].rect = {left, top + step * static_cast<float>(i % rows), width, height};
	}
}

void Menu::placeCards(float centerX, float top, float cardWidth, float cardHeight) {
	const auto columns = static_cast<float>(m_columns);
	const float left = centerX - (columns * cardWidth + (columns - 1) * kGap) / 2;
	for (int i = 0; i < static_cast<int>(m_items.size()); ++i) {
		const auto column = static_cast<float>(i % m_columns);
		const auto row = static_cast<float>(i / m_columns);
		m_items[i].rect = {left + column * (cardWidth + kGap), top + row * (cardHeight + kGap), cardWidth, cardHeight};
	}
}

void Menu::drawRows(Canvas& canvas) const {
	for (int i = 0; i < static_cast<int>(m_items.size()); ++i) {
		const MenuItem& item = m_items[i];
		const Rect& rect = item.rect;
		const bool isSelected = i == m_selected;
		const float size = std::min(20.0f, 0.74f * rect.h);
		canvas.fillRect(rect, isSelected ? palette::kButtonSelected : palette::kButton, std::min(9.0f, 0.3f * rect.h));
		const Rgba& color = item.enabled ? palette::kText : palette::kTextOff;
		if (!item.change) {
			canvas.drawTextIn(rect, item.label, size + 1, color);
			continue;
		}
		canvas.drawText(item.label, size, rect.x + 18, rect.y + (rect.h - 1.35f * size) / 2, color);
		const Rect right = {rect.x + rect.w / 2, rect.y, rect.w / 2, rect.h};
		canvas.drawTextIn(right, item.value, size, palette::kGold);
		const Rgba& arrows = isSelected ? palette::kText : palette::kTextOff;
		canvas.drawTextIn({right.x, right.y, 34, right.h}, "‹", 1.3f * size, arrows);
		canvas.drawTextIn({right.x + right.w - 34, right.y, 34, right.h}, "›", 1.3f * size, arrows);
	}
}

} // namespace meshmaze
