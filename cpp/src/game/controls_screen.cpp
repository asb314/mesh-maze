// Con qué se maneja el juego: una fila por cada cosa que se puede hacer, con su tecla y su botón del mando. Al elegir uno, lo
// siguiente que se pulse es lo que queda. Las reglas están en core/controls.h.
#include "core/language.h"
#include "game/app.h"
#include "view/palette.h"

namespace meshmaze {

void App::buildControlsMenu() {
	const auto cell = [this](Action action, Device device) {
		const std::string& control = m_progress.settings.controls.nameOf(action, device);
		const bool isAsked = m_rebinding && m_rebinding->action == action && m_rebinding->device == device;
		MenuItem item;
		item.enabled = !control.empty(); // con el mando se anda con una palanca
		item.label = isAsked ? "…" : control.empty() ? m_gamepad.nameMoveStick() : device == Device::Keyboard ? nameKey(control) : m_gamepad.nameOf(control);
		item.pick = [this, action, device] {
			m_rebinding = {action, device};
			buildMenu();
		};
		return item;
	};
	std::vector<MenuItem> items;
	for (int i = 0; i < kActionCount; ++i) {
		items.push_back(cell(static_cast<Action>(i), Device::Keyboard));
		items.push_back(cell(static_cast<Action>(i), Device::Gamepad));
	}
	const auto change = [this](auto apply) {
		return [this, apply] {
			apply(m_progress.settings);
			standUp();
			applySettings();
			save();
			buildMenu();
		};
	};
	const Settings& now = m_progress.settings;
	items.push_back({now.crouchToggle ? tr("Crouch: one press") : tr("Crouch: hold"), change([](Settings& settings) { settings.crouchToggle = !settings.crouchToggle; })});
	items.push_back({now.aimToggle ? tr("Look closer: one press") : tr("Look closer: hold"), change([](Settings& settings) { settings.aimToggle = !settings.aimToggle; })});
	items.push_back({now.rumble ? tr("Vibration: yes") : tr("Vibration: no"), [this, turn = change([](Settings& settings) { settings.rumble = !settings.rumble; })] {
						 turn();
						 shake({0.6, 0.6, 0.25}); // para notar cómo es
					 }});
	items.push_back({tr("Usual controls"), change([](Settings& settings) {
						 settings.controls = {};
						 settings.swapSticks = settings.crouchToggle = settings.aimToggle = false;
						 settings.rumble = true;
					 })});
	items.push_back({now.swapSticks ? tr("Swapped sticks: yes") : tr("Swapped sticks: no"), change([](Settings& settings) { settings.swapSticks = !settings.swapSticks; })});
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items, 2);
}

// Lo que se ha pulsado para la acción elegida. Con Esc, con Start o si es del otro aparato, se queda la que había.
void App::finishRebinding(const std::string& control) {
	const Rebinding asked = *std::exchange(m_rebinding, std::nullopt);
	const bool isDone = m_progress.settings.controls.assign(asked.action, asked.device, control);
	m_sounds.play(isDone ? Sound::MenuPick : Sound::MenuMove);
	if (isDone) {
		save();
	}
	buildMenu();
}

void App::drawControls() {
	constexpr float kCell = 200;
	constexpr float kGap = 10;
	constexpr float kTop = 126;
	constexpr float kStep = 27.4f;
	constexpr float kSize = 18;
	const float middle = m_canvas.width() / 2;
	const float keys = middle - 55;
	const float buttons = keys + kCell + kGap;
	m_canvas.drawText(tr("Controls"), 40, middle, 14, palette::kText, Align::Center);
	std::string help = tr("Choose one to change it. If it is taken, the two are swapped");
	if (m_rebinding) {
		const bool isKey = m_rebinding->device == Device::Keyboard;
		help = nameAction(m_rebinding->action) + (": " + nameControls(isKey ? tr("press its new key or mouse button · {pause}: leave it as it was") : tr("press its new button on the gamepad · {pause}: leave it as it was")));
	}
	m_canvas.drawText(help, 17, middle, 68, m_rebinding ? palette::kGold : palette::kTextDim, Align::Center);
	m_canvas.drawText(tr("Keyboard and mouse"), 16, keys + kCell / 2, kTop - 26, palette::kTextDim, Align::Center);
	m_canvas.drawText(tr("Gamepad"), 16, buttons + kCell / 2, kTop - 26, palette::kTextDim, Align::Center);
	for (int i = 0; i < kActionCount; ++i) {
		const float y = kTop + kStep * static_cast<float>(i);
		m_menu.place(2 * i, {keys, y, kCell, kStep - 5});
		m_menu.place(2 * i + 1, {buttons, y, kCell, kStep - 5});
		const bool isHere = m_menu.selected() / 2 == i;
		m_canvas.drawText(nameAction(static_cast<Action>(i)), kSize, keys - 18, y + 1, isHere ? palette::kGold : palette::kText, Align::Right);
	}
	const float bottom = kTop + kStep * kActionCount + 8;
	constexpr float kThird = 270;
	for (int i = 0; i < 6; ++i) { // en dos filas de tres
		m_menu.place(2 * kActionCount + i, {middle - 1.5f * kThird - kGap + static_cast<float>(i % 3) * (kThird + kGap), bottom + 42 * static_cast<float>(i / 3), kThird, 34});
	}
	m_menu.drawRows(m_canvas);
}

} // namespace meshmaze
