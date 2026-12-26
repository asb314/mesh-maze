// Jugar con otra persona en red, en App: juntarse, y lo que cambia en la partida y en los menús cuando son dos. De la red en sí se ocupa
// net/company.h.
#include "app/app.h"

#include "app/hud.h"
#include "app/palette.h"
#include "core/language.h"
#include "core/letters.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>

namespace meshmaze {

namespace {

constexpr const char* kThisComputer = "127.0.0.1";
constexpr std::size_t kLongestAddress = 60;

// «192.168.1.20» o, si no es el puerto de siempre, «192.168.1.20:5100».
std::pair<std::string, int> splitAddress(const std::string& text) {
	const std::size_t colon = text.find(':');
	int port = kGamePort;
	if (colon != std::string::npos) {
		const auto [end, error] = std::from_chars(text.data() + colon + 1, text.data() + text.size(), port);
		if (error != std::errc() || end != text.data() + text.size() || port < 1 || port > 65535) {
			return {"", kGamePort}; // Company dirá que no vale
		}
	}
	return {text.substr(0, colon), port};
}

// Las de este ordenador: con más de una red, no se sabe cuál es la buena. Las que no salen a ninguna parte solo cuentan si no hay otra
// (dos ordenadores unidos por un cable).
std::string describeAddresses() {
	constexpr std::size_t kMost = 3;
	std::string text;
	const std::vector<LocalNetwork> networks = listNetworks();
	for (std::size_t i = 0; i < std::min(networks.size(), kMost) && networks[i].isIsolated == networks[0].isIsolated; ++i) {
		text += (i == 0 ? "" : " · ") + networks[i].address;
	}
	return text;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// Juntarse
// ---------------------------------------------------------------------------------------------

// Hay otra persona conectada, jugando o eligiendo laberinto.
bool App::isTogether() const {
	return m_company && m_company->state() == Company::State::Together;
}

// Y están las dos dentro de un laberinto.
bool App::isInCompany() const {
	return isTogether() && m_company->game() && m_session;
}

std::string App::ownName(int number) const {
	return m_progress.player.empty() ? tr("Player {}", number) : m_progress.player;
}

void App::hostCompany() {
	m_ownAddresses = m_isLocal ? kThisComputer : describeAddresses();
	m_company = Company::host(ownName(1), {.isLocal = m_isLocal});
	openScreen(Screen::Lobby);
}

void App::joinCompany(const std::string& address, int port) {
	m_company = Company::join(ownName(2), address, port);
	openScreen(Screen::Lobby);
}

void App::leaveCompany() {
	const bool isGuest = !m_company->isHost();
	m_company.reset(); // al irse se despide
	openScreen(isGuest ? Screen::Join : Screen::Company);
}

// En cada fotograma, en cualquier pantalla: recibe lo que haya llegado y mira si hay que cambiar de pantalla.
void App::updateCompany(double seconds) {
	if (m_finder && m_finder->update(seconds)) {
		buildMenu();
	}
	if (!m_company) {
		return;
	}
	const Company::State before = m_company->state();
	m_company->update(seconds);
	const Company::State now = m_company->state();
	if (now == Company::State::Together && before != now) {
		m_partner = m_company->partner().empty() ? tr("the other person") : m_company->partner();
		m_sounds.play(Sound::Friend);
		openScreen(m_company->isHost() ? Screen::Title : Screen::Lobby); // quien ha creado la partida elige
	}
	if (const auto maze = m_company->takeMaze()) {
		beginTogether(*maze);
	} else if (m_company->takeStop()) {
		openScreen(Screen::Lobby);
	}
	if (now == Company::State::Over && before != now) {
		buildMenu(); // si ya estaba en esta pantalla, cambia lo que se puede elegir
	}
	if (now == Company::State::Over && m_screen != Screen::Lobby && !m_editor) { // quien esté con un nivel suyo se entera al salir de él
		openScreen(Screen::Lobby);
	}
}

// ---------------------------------------------------------------------------------------------
// Jugar
// ---------------------------------------------------------------------------------------------

// Empieza en los dos ordenadores el mismo laberinto. No se graba, ni hay fantasma, ni valen los trucos.
void App::beginTogether(const Company::SharedMaze& maze) {
	if (!m_company->isHost()) {
		m_origin = maze.level >= 0 ? Origin::Campaign : Origin::Own;
		m_levelIndex = maze.level;
	}
	m_ghost.reset();
	m_track = {};
	m_recording = {};
	prepareSession(maze.blueprint, 2, m_company->me());
}

// Lo que en una partida de una sola persona hace play(). Los pasos los da Lockstep, cuando sabe lo que hacen las dos.
void App::playTogether(double seconds) {
	Lockstep& game = *m_company->game();
	const bool wasFinished = m_session->isFinished();
	const int made = game.made();
	game.advance(*m_session, stepOrder(isInControl() ? readInput() : PlayerInput{}), seconds);
	m_isFirePending = m_isFirePending && game.made() == made; // el clic ya va en algún paso
	m_pending = game.blend() * kStepSeconds;
	playEvents(seconds);
	if (m_session->isFinished() && !wasFinished) {
		finishSession();
	}
}

// ---------------------------------------------------------------------------------------------
// La dirección
// ---------------------------------------------------------------------------------------------

void App::typeAddress(const std::string& text) {
	std::string typed = m_isNameFresh ? "" : m_typedAddress; // lo primero que se escribe sustituye a la de antes
	for (const char letter : text) {
		const auto code = static_cast<unsigned char>(letter);
		if (code < 128 && (std::isalnum(code) != 0 || letter == '.' || letter == '-' || letter == ':') && typed.size() < kLongestAddress) {
			typed += letter;
		}
	}
	m_typedAddress = typed;
	m_isNameFresh = false;
}

// Devuelve false con las teclas de cualquier menú: aceptar y volver.
bool App::handleAddressKey(SDL_Scancode key) {
	if (!m_canType) {
		return true;
	}
	if (key == SDL_SCANCODE_BACKSPACE) {
		if (m_isNameFresh) {
			m_typedAddress.clear();
		}
		removeLastLetter(m_typedAddress);
		m_isNameFresh = false;
	}
	return key != SDL_SCANCODE_RETURN && key != SDL_SCANCODE_KP_ENTER && key != SDL_SCANCODE_ESCAPE;
}

void App::acceptAddress() {
	m_progress.partnerAddress = m_typedAddress;
	save();
	const auto [address, port] = splitAddress(m_typedAddress);
	joinCompany(address, port);
}

// ---------------------------------------------------------------------------------------------
// Los menús
// ---------------------------------------------------------------------------------------------

MenuItem App::partItem() {
	return {tr("Stop playing with {}", m_partner), [this] {
				m_company.reset();
				openScreen(Screen::Title);
			}};
}

void App::buildCompanyMenu() {
	m_menu.setItems({
		{tr("Create a game"), [this] { hostCompany(); }},
		{tr("Join a game"), [this] { openScreen(Screen::Join); }},
		{tr("Name: {}", m_progress.player.empty() ? "—" : m_progress.player), [this] { openAside(Screen::PlayerName); }},
		{tr("Back"), [this] { goBack(); }},
	});
}

void App::buildJoinMenu() {
	std::vector<MenuItem> items;
	for (const Finder::Game& game : m_finder->games()) {
		items.push_back({tr("Game of {}", game.name.empty() ? game.address : game.name), [this, address = game.address, port = game.port] { joinCompany(address, port); }});
	}
	items.push_back({tr("Type the address"), [this] { openScreen(Screen::Address); }});
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items);
}

void App::buildAddressMenu() {
	m_menu.setItems({
		{tr("Join"), [this] { acceptAddress(); }},
		{tr("Back"), [this] { goBack(); }},
	});
}

void App::buildLobbyMenu() {
	std::vector<MenuItem> items;
	if (isTogether()) {
		items.push_back({tr("Options"), [this] { openAside(Screen::Options); }});
		items.push_back({tr("How to play"), [this] { openAside(Screen::Help); }});
		items.push_back(partItem());
	} else {
		const bool isOver = m_company->state() == Company::State::Over;
		items.push_back({isOver ? tr("Back") : tr("Cancel"), [this] { goBack(); }});
	}
	m_menu.setItems(items);
}

// El menú principal de quien elige los laberintos: sin lo que es de una persona sola.
void App::buildTogetherTitleMenu() {
	const int next = m_progress.nextLevel();
	m_menu.setItems({
		{tr("Play {}", numberOf(next)), [this, next] { startLevel(next); }},
		{tr("Choose level"), [this] { openScreen(Screen::Levels); }},
		skillItem(),
		{tr("Random maze"), [this] { openScreen(Screen::FreeMaze); }},
		{tr("Maze of the day"), [this] { startDailyMaze(); }},
		ownLevelsItem(),
		{tr("Options"), [this] { openAside(Screen::Options); }},
		{tr("How to play"), [this] { openAside(Screen::Help); }},
		partItem(),
		nameItem(),
		scoresItem(),
	});
}

// La partida no se para: la otra persona sigue.
void App::buildTogetherPausedMenu() {
	std::vector<MenuItem> items = {{tr("Continue"), [this] { openScreen(Screen::Playing); }}};
	if (m_company->isHost()) {
		items.push_back({tr("Restart"), [this] { restartSession(); }});
		items.push_back({tr("Choose another maze"), [this] { openScreen(Screen::Title); }});
	}
	items.push_back({tr("Options"), [this] { openAside(Screen::Options); }});
	items.push_back({tr("How to play"), [this] { openAside(Screen::Help); }});
	items.push_back(partItem());
	m_menu.setItems(items);
}

void App::buildTogetherWonMenu() {
	std::vector<MenuItem> items;
	if (m_company->isHost()) {
		const int next = m_origin == Origin::Campaign ? levelAfter(m_levelIndex, m_session->hasTakenSecretExit()) : -1;
		if (next >= 0) {
			items.push_back({campaignLevels()[next].isHidden() ? tr("Go to the hidden maze") : tr("Next maze"), [this, next] { startLevel(next); }});
		} else if (m_origin == Origin::Random) {
			items.push_back({tr("Another maze"), [this] { startFreeMaze(); }});
		}
		items.push_back({tr("Play again"), [this] { restartSession(); }});
		items.push_back({tr("Choose another maze"), [this] { openScreen(Screen::Title); }});
	}
	items.push_back({tr("See your route"), [this] { openScreen(Screen::Review); }});
	items.push_back(partItem());
	m_menu.setItems(items);
}

// ---------------------------------------------------------------------------------------------
// Dibujar
// ---------------------------------------------------------------------------------------------

// Un título y, debajo, unas líneas.
void App::drawHeading(const std::string& title, const std::vector<std::string>& lines) {
	const float middle = m_canvas.width() / 2;
	const float room = m_canvas.width() - 40;
	m_canvas.drawText(m_canvas.shorten(title, 44, room), 44, middle, 90, palette::kText, Align::Center);
	constexpr float kSize = 19;
	constexpr float kRow = 28;
	float width = 0;
	for (const std::string& line : lines) {
		width = std::max(width, m_canvas.textWidth(line, kSize) + 40);
	}
	const float shrink = std::min(1.0f, room / std::max(1.0f, width)); // en una ventana estrecha, letra más pequeña
	width *= shrink;
	float y = 166;
	if (!lines.empty()) {
		m_canvas.fillRect({middle - width / 2, y - 8, width, kRow * static_cast<float>(lines.size()) + 14}, palette::kPanel, 10); // el laberinto de detrás no deja leer
	}
	for (const std::string& line : lines) {
		m_canvas.drawText(line, kSize * shrink, middle, y, palette::kText, Align::Center);
		y += kRow;
	}
}

void App::drawCompany() {
	drawHeading(
		tr("Play together"),
		{
			tr("Two people in the same maze, each on their own computer, on the same network."),
			tr("Keys, doors and crystals are for both. The maze ends when you are both at the exit."),
		}
	);
	m_menu.placeRows(m_canvas.width() / 2, 290, 360);
	m_menu.drawRows(m_canvas);
}

void App::drawJoin() {
	const std::string dots(1 + static_cast<std::size_t>(std::fmod(m_time * 2, 3.0)), '.');
	const bool isEmpty = m_finder->games().empty();
	drawHeading(
		tr("Join a game"),
		{
			isEmpty ? tr("Looking for games on your network") + dots : tr("Choose which one"),
			tr("The other person has to choose Play together and then Create a game."),
		}
	);
	m_menu.placeRows(m_canvas.width() / 2, 290, 420);
	m_menu.drawRows(m_canvas);
}

void App::drawAddress() {
	drawHeading(tr("What is the address?"), {tr("It appears on the screen of the person who has created the game")});
	const float middle = m_canvas.width() / 2;
	const Rect box = {middle - 260, 280, 520, 64};
	m_canvas.fillRect(box, palette::kButtonSelected, 9);
	const std::string caret = std::fmod(m_time, 1.0) < 0.6 ? "|" : " ";
	m_canvas.drawTextIn(box, m_canvas.shorten(m_typedAddress, 28, box.w - 40) + caret, 28, palette::kText);
	m_menu.placeRows(middle, 400, 360);
	m_menu.drawRows(m_canvas);
}

// Por qué se ha cortado.
std::string App::describeEnd() const {
	switch (m_company->end()) {
	case Company::End::PortBusy:
		return tr("Another program is using the port. Is there another Mesh Maze open?");
	case Company::End::BadAddress:
		return tr("That address doesn't exist.");
	case Company::End::NobodyThere:
		return tr("Nobody answers there. The game has to be created, and the firewall has to let it through.");
	case Company::End::Full:
		return tr("There are already two people in that game.");
	case Company::End::OtherVersion:
		return tr("The two computers have to have the same version of Mesh Maze, and these don't.");
	case Company::End::Left:
		return tr("{} has left.", m_partner);
	case Company::End::Lost:
		return tr("The connection with {} has been lost.", m_partner);
	case Company::End::Nonsense:
		return tr("What the other computer sends can't be understood.");
	case Company::End::OutOfSync:
		return tr("The game was no longer the same on the two computers, and has been stopped.");
	case Company::End::None:
		break;
	}
	return "";
}

void App::drawLobby() {
	const std::string dots(1 + static_cast<std::size_t>(std::fmod(m_time * 2, 3.0)), '.');
	switch (m_company->state()) {
	case Company::State::Waiting:
		drawHeading(
			tr("Waiting for someone to join") + dots,
			{
				tr("On the other computer: Play together, Join a game. It appears as: Game of {}", ownName(1)),
				m_ownAddresses.empty() ? tr("This computer isn't connected to any network.") : tr("If it doesn't appear, type this address there: {}", m_ownAddresses),
			}
		);
		break;
	case Company::State::Joining:
		drawHeading(tr("Connecting") + dots, {});
		break;
	case Company::State::Together:
		drawHeading(tr("You are playing with {}", m_partner), {tr("{} is choosing the maze", m_partner) + dots});
		break;
	case Company::State::Over: // sin nombre, es que no llegaron a juntarse
		drawHeading(m_company->partner().empty() ? tr("There is no connection") : tr("The game is over"), {describeEnd()});
		break;
	}
	m_menu.placeRows(m_canvas.width() / 2, 290, 420);
	m_menu.drawRows(m_canvas);
}

} // namespace meshmaze
