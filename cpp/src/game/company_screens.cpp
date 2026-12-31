// Jugar con otras personas en red, en App: juntarse, y lo que cambia en la partida y en los menús cuando son varias. De la red en sí se
// ocupa net/company.h.
#include "game/app.h"

#include "core/language.h"
#include "core/letters.h"
#include "game/hud.h"
#include "view/palette.h"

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

// Hay alguien más conectado, jugando o eligiendo laberinto.
bool App::isTogether() const {
	return m_company && m_company->state() == Company::State::Together;
}

// Y además se está dentro de un laberinto.
bool App::isInCompany() const {
	return isTogether() && m_company->game() && m_session;
}

// Las demás se han ido, y sigue a solas.
bool App::isLeftAlone() const {
	for (int number = 0; number < m_session->playerCount(); ++number) {
		if (number != m_session->watched() && !m_session->player(number).isGone) {
			return false;
		}
	}
	return true;
}

// Quien no ha dicho cómo se llama sale con un número.
std::string App::namePerson(const std::string& name, int number) const {
	return name.empty() ? tr("Player {}", number + 1) : name;
}

std::string App::nameInGame(int number) const {
	return namePerson(m_company->nameInGame(number), number);
}

std::vector<std::string> App::namesInGame() const {
	std::vector<std::string> names;
	for (int number = 0; number < m_session->playerCount(); ++number) {
		names.push_back(nameInGame(number));
	}
	return names;
}

// Las demás: las que juegan o, fuera de un laberinto, las que están conectadas.
std::string App::listOthers() const {
	std::string names;
	const auto add = [&](const std::string& name) { names += (names.empty() ? "" : ", ") + name; };
	if (isInCompany()) {
		for (int number = 0; number < m_session->playerCount(); ++number) {
			if (number != m_session->watched() && !m_session->player(number).isGone) {
				add(nameInGame(number));
			}
		}
		return names;
	}
	for (int number = 0; number < static_cast<int>(m_company->people().size()); ++number) {
		if (number != m_company->place()) {
			add(namePerson(m_company->people()[number], number));
		}
	}
	return names;
}

void App::hostCompany() {
	m_ownAddresses = m_isLocal ? kThisComputer : describeAddresses();
	m_offered.clear();
	m_company = Company::host(namePerson(m_progress.player, 0), {.isLocal = m_isLocal});
	openScreen(Screen::Lobby);
}

void App::joinCompany(const std::string& address, int port) {
	m_offered.clear();
	m_company = Company::join(m_progress.player, address, port);
	openScreen(Screen::Lobby);
}

void App::startNetworkTest() {
	m_ownAddresses = m_isLocal ? kThisComputer : describeAddresses();
	m_networkTest = std::make_unique<NetworkTest>(m_progress.player, splitAddress(m_progress.partnerAddress).first, m_isLocal);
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
	const std::size_t count = m_company->people().size();
	m_company->update(seconds);
	const Company::State now = m_company->state();
	const std::size_t newCount = m_company->people().size();
	if (newCount > count) {
		m_sounds.play(Sound::Friend);
		if (isInCompany()) {
			const int newest = static_cast<int>(newCount) - 1;
			m_notices.showNews(tr("{} has joined, and will play in the next maze", namePerson(m_company->people()[newest], newest)));
		}
	}
	if (const auto maze = m_company->takeMaze()) {
		beginTogether(*maze);
	} else if (m_company->takeStop()) {
		openScreen(Screen::Lobby);
	}
	const bool hasOffers = m_company->takeOfferNews();
	if ((m_screen == Screen::Lobby && (now != before || newCount != count || hasOffers)) || (m_screen == Screen::Exchange && hasOffers)) {
		buildMenu(); // cambia lo que se puede elegir
	}
	// Se ha cortado, o ya no queda nadie más. Quien esté con un nivel suyo, o mirando si se queda con uno, se entera al salir de él.
	const bool isWithSomeone = now == Company::State::Together || now == Company::State::Joining;
	if (!isWithSomeone && m_screen != Screen::Lobby && m_screen != Screen::Received) {
		openScreen(Screen::Lobby);
	}
}

// ---------------------------------------------------------------------------------------------
// Jugar
// ---------------------------------------------------------------------------------------------

// Empieza en todos los ordenadores el mismo laberinto. No se graba, ni hay fantasma, ni valen los trucos.
void App::beginTogether(const Company::SharedMaze& maze) {
	if (!m_company->isHost()) {
		m_origin = maze.rules.mode == PartyMode::Versus ? Origin::Arena : maze.rules.mode == PartyMode::Horde ? Origin::Horde : maze.level >= 0 ? Origin::Campaign : maze.isRandom ? Origin::Random : Origin::Own;
		m_levelIndex = maze.level;
		m_packIndex = -1;
	}
	m_ghost.reset();
	m_track = {};
	m_recording = {};
	prepareSession(maze.blueprint, m_company->game()->players(), m_company->game()->me(), maze.rules);
}

// Lo que en una partida de una sola persona hace play(). Los pasos los da Lockstep, cuando sabe lo que hacen todas.
void App::playTogether(double seconds, bool wasOver) {
	Lockstep& game = *m_company->game();
	m_session->watch(game.me());
	const int made = game.made();
	game.advance(*m_session, stepOrder(isInControl() && !m_downfall.isActive() ? readInput() : PlayerInput{}), seconds);
	m_isFirePending = m_isFirePending && game.made() == made; // el clic ya va en algún paso
	m_pending = game.blend() * kStepSeconds;
	playEvents(seconds);
	if (isOver() && !wasOver) {
		finishSession();
	} else if (!m_session->isFinished()) {
		watchPartner();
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
	return {m_company->isHost() ? tr("End the game") : tr("Leave the game"), [this] {
				m_company.reset();
				openScreen(Screen::Title);
			}};
}

void App::buildCompanyMenu() {
	m_menu.setItems({
		{tr("Create a game"), [this] { hostCompany(); }},
		{tr("Join a game"), [this] { openScreen(Screen::Join); }},
		{tr("Test the network"), [this] { openScreen(Screen::NetworkTest); }},
		{tr("Name: {}", m_progress.player.empty() ? "—" : m_progress.player), [this] { openAside(Screen::PlayerName); }},
		{tr("Back"), [this] { goBack(); }},
	});
}

void App::buildJoinMenu() {
	std::vector<MenuItem> items;
	for (const Finder::Game& game : m_finder->games()) {
		const std::string owner = game.name.empty() ? game.address : game.name;
		items.push_back({tr("Game of {} · {} of {}", owner, game.people, kMostPlayers), [this, address = game.address, port = game.port] { joinCompany(address, port); }});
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
		if (m_company->isHost()) {
			const PartyRules& rules = m_progress.party;
			if (rules.mode != PartyMode::Cooperative) {
				items.push_back({tr("Choose the arena"), [this] { openArenas(); }});
			} else {
				items.push_back({tr("Choose the maze"), [this] { openScreen(Screen::Title); }});
			}
			const char* modes[] = {tr("Cooperative"), tr("Deathmatch"), tr("Horde")};
			static_assert(std::size(modes) == kPartyModeCount);
			items.push_back({tr("Mode"), {}, modes[static_cast<int>(rules.mode)], [this](int step) {
								 PartyMode& mode = m_progress.party.mode;
								 mode = static_cast<PartyMode>((static_cast<int>(mode) + step + kPartyModeCount) % kPartyModeCount);
								 save();
								 buildMenu();
							 }});
			if (rules.mode != PartyMode::Versus) {
				items.push_back({tr("Friendly fire"), {}, rules.hasFriendlyFire ? tr("Yes") : tr("No"), [this](int) {
									 m_progress.party.hasFriendlyFire = !m_progress.party.hasFriendlyFire;
									 save();
									 buildMenu();
								 }});
			}
		}
		items.push_back(exchangeItem());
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
	std::vector<MenuItem> items = {
		{tr("Play {}", numberOf(next)), [this, next] { startLevel(next); }},
		{tr("Choose level"), [this] { openScreen(Screen::Levels); }},
	};
	addHotelItem(items);
	items.insert(items.end(), {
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
	m_menu.setItems(items);
}

// La partida no se para: las demás siguen.
void App::buildTogetherPausedMenu() {
	if (m_session->isArena()) {
		buildVersusPausedMenu();
		return;
	}
	std::vector<MenuItem> items = {{tr("Continue"), [this] { openScreen(Screen::Playing); }}};
	if (m_company->isHost()) {
		items.push_back({tr("Restart"), [this] { restartSession(); }});
		items.push_back({tr("Choose another maze"), [this] { openScreen(Screen::Title); }});
	}
	if (canKeepMaze()) {
		items.push_back(keepItem());
	}
	items.push_back({tr("Options"), [this] { openAside(Screen::Options); }});
	items.push_back({tr("How to play"), [this] { openAside(Screen::Help); }});
	items.push_back(partItem());
	m_menu.setItems(items);
}

void App::buildTogetherWonMenu() {
	if (m_session->isArena()) {
		buildVersusWonMenu();
		return;
	}
	std::vector<MenuItem> items;
	if (m_company->isHost()) {
		const int next = m_origin == Origin::Campaign ? levelAfter(m_levelIndex, m_session->hasTakenSecretExit()) : -1;
		if (next >= 0) {
			items.push_back({campaignLevels()[next].isHidden() ? tr("Go to the hidden maze") : tr("Next maze"), [this, next] { startLevel(next); }});
		} else if (m_origin == Origin::Random) {
			items.push_back({tr("Another maze"), [this] { startFreeMaze(); }});
		}
		addNextInPack(items);
		items.push_back({tr("Play again"), [this] { restartSession(); }});
		items.push_back({tr("Choose another maze"), [this] { openScreen(Screen::Title); }});
	}
	items.push_back({tr("See your route"), [this] { openScreen(Screen::Review); }});
	if (canKeepMaze()) {
		items.push_back(keepItem());
	}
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
			tr("Up to four people in the same maze, each on their own computer, on the same network."),
			tr("Keys, doors and crystals are for everybody. The maze ends when everybody is at the exit."),
			tr("Mind where you shoot: you can hurt each other, too."),
			tr("Or everybody against everybody, or together against a horde: whoever creates the game chooses the mode."),
		}
	);
	m_menu.placeRows(m_canvas.width() / 2, 312, 360);
	m_menu.drawRows(m_canvas);
}

void App::drawJoin() {
	const std::string dots(1 + static_cast<std::size_t>(std::fmod(m_time * 2, 3.0)), '.');
	const bool isEmpty = m_finder->games().empty();
	drawHeading(
		tr("Join a game"),
		{
			isEmpty ? tr("Looking for games on your network") + dots : tr("Choose which one"),
			tr("One person has to choose Play together and then Create a game."),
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

// Cómo está este ordenador y, debajo, los demás que están en esta misma pantalla.
void App::drawNetworkTest() {
	constexpr float kSize = 19;
	constexpr float kSmall = 16;
	constexpr float kDot = 13;
	const float width = std::min(940.0f, m_canvas.width() - 40);
	const float left = (m_canvas.width() - width) / 2;
	const float column = left + 0.38f * width;
	const float right = left + width - 20;
	float y = 0;
	const auto drawPanel = [&](float top, float height) {
		m_canvas.fillRect({left, top, width, height}, palette::kPanel, 10);
		y = top + 14;
	};
	// Un punto de color, de qué se habla y cómo está.
	const auto drawCheck = [&](const Rgba& color, const std::string& what, const std::string& state) {
		m_canvas.fillRect({left + 20, y + 7, kDot, kDot}, color, kDot / 2);
		m_canvas.drawText(m_canvas.shorten(what, kSize, column - left - 60), kSize, left + 44, y, palette::kText);
		m_canvas.drawText(m_canvas.shorten(state, kSize, right - column), kSize, column, y, palette::kText);
		y += 32;
	};
	const auto drawNote = [&](const std::string& text) {
		m_canvas.drawText(m_canvas.shorten(text, kSmall, right - left - 44), kSmall, left + 44, y, palette::kTextDim);
		y += 26;
	};

	m_canvas.drawText(tr("Test the network"), 44, m_canvas.width() / 2, 40, palette::kText, Align::Center);

	drawPanel(112, 182);
	const bool isConnected = !m_ownAddresses.empty();
	drawCheck(isConnected ? palette::kGreen : palette::kRed, tr("This computer"), isConnected ? m_ownAddresses : tr("It isn't connected to any network"));
	const bool arePortsFree = m_networkTest->arePortsFree();
	drawCheck(
		arePortsFree ? palette::kGreen : palette::kGold,
		tr("UDP ports {} and {}", kGamePort, kSearchPort),
		arePortsFree ? tr("Free") : tr("Another program is using them. Another Mesh Maze?")
	);
	const FirewallReport firewall = m_networkTest->firewall();
	using State = FirewallReport::State;
	switch (firewall.state) {
	case State::Unknown:
		break;
	case State::Open:
		drawCheck(palette::kGreen, tr("Windows firewall"), tr("It lets the game through"));
		break;
	case State::Unasked:
		drawCheck(palette::kGold, tr("Windows firewall"), tr("Nobody has allowed the game yet"));
		drawNote(tr("If Windows asks, say yes. It is only needed to create games, not to join them."));
		break;
	case State::Blocked:
		drawCheck(palette::kRed, tr("Windows firewall"), tr("It lets nobody in"));
		drawNote(tr("You can join games, but not create them. Allow Mesh Maze in the Windows firewall."));
		break;
	}
	if (firewall.isPublic && firewall.state != State::Open) {
		drawNote(tr("Windows treats this network as public. If it is the one at home, make it private in the Windows settings."));
	}

	const std::vector<NetworkTest::Computer> others = m_networkTest->computers();
	drawPanel(308, 306);
	m_canvas.drawText(tr("Other computers"), 23, left + 20, y, palette::kText);
	y += 36;
	m_canvas.drawText(tr("Open this same screen on them. If all goes well, each one appears on the others."), kSmall, left + 20, y, palette::kTextDim);
	y += 34;
	for (const NetworkTest::Computer& other : others) {
		const std::string who = other.name.empty() ? other.address : other.name + " · " + other.address;
		const std::string numbers = tr("{} ms, at times {} · {} % lost", other.ping, other.slowest, other.lost);
		switch (rateNetwork(other)) {
		case NetworkQuality::Measuring:
			drawCheck(palette::kTextOff, who, tr("Measuring..."));
			break;
		case NetworkQuality::OtherVersion:
			drawCheck(palette::kRed, who, tr("It has another version of the game"));
			break;
		case NetworkQuality::Silent:
			drawCheck(palette::kRed, who, tr("It can be heard, but it doesn't answer: its firewall?"));
			break;
		case NetworkQuality::Good:
			drawCheck(palette::kGreen, who, tr("Very good") + (" · " + numbers));
			break;
		case NetworkQuality::Fair:
			drawCheck(palette::kGold, who, tr("With some delay") + (" · " + numbers));
			break;
		case NetworkQuality::Poor:
			drawCheck(palette::kRed, who, tr("Too slow") + (" · " + numbers));
			break;
		}
	}
	if (others.empty()) {
		constexpr double kPatience = 6; // segundos
		if (m_screenTime < kPatience) {
			drawCheck(palette::kTextOff, tr("Looking for them..."), "");
		} else {
			drawCheck(palette::kGold, tr("Nobody answers yet"), "");
			drawNote(tr("Are they on the same network? On guest ones, computers can't see each other."));
			drawNote(tr("If they have to be reached by address, write it once in Join a game: it is also tried here."));
		}
	}

	m_menu.placeRows(m_canvas.width() / 2, 636, 360);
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
		return tr("There are already four people in that game.");
	case Company::End::OtherVersion:
		return tr("The two computers have to have the same version of Mesh Maze, and these don't.");
	case Company::End::Left:
		return tr("{} created the game, and has left.", namePerson(m_company->people()[0], 0));
	case Company::End::Lost:
		return tr("The connection with {} has been lost.", namePerson(m_company->people()[0], 0));
	case Company::End::Nonsense:
		return tr("What the other computer sends can't be understood.");
	case Company::End::OutOfSync:
		return tr("The game was no longer the same on this computer as on the others, and has been stopped here.");
	case Company::End::None:
		break;
	}
	return "";
}

// Quiénes están, cada una con su color: el que tendrá en el próximo laberinto.
void App::drawPeople(float top) {
	constexpr float kSize = 22;
	constexpr float kDot = 14;
	constexpr float kGap = 34;
	std::vector<std::string> names;
	float width = -kGap;
	for (int number = 0; number < static_cast<int>(m_company->people().size()); ++number) {
		names.push_back(m_canvas.shorten(namePerson(m_company->people()[number], number), kSize, 200));
		width += kDot + 8 + m_canvas.textWidth(names.back(), kSize) + kGap;
	}
	float x = (m_canvas.width() - width) / 2;
	for (std::size_t number = 0; number < names.size(); ++number) {
		const Color3& color = palette::kPlayers[number];
		m_canvas.fillRect({x, top + 7, kDot, kDot}, {color[0], color[1], color[2]}, kDot / 2);
		x += kDot + 8;
		m_canvas.drawText(names[number], kSize, x, top, palette::kText);
		x += m_canvas.textWidth(names[number], kSize) + kGap;
	}
}

void App::drawLobby() {
	const std::string dots(1 + static_cast<std::size_t>(std::fmod(m_time * 2, 3.0)), '.');
	const std::vector<std::string> howToJoin = {
		tr("On the other computers: Play together, Join a game. It appears as: Game of {}", namePerson(m_progress.player, 0)),
		m_ownAddresses.empty() ? tr("This computer isn't connected to any network.") : tr("If it doesn't appear, type this address there: {}", m_ownAddresses),
	};
	const bool isFull = m_company->people().size() >= kMostPlayers;
	float top = 290;
	switch (m_company->state()) {
	case Company::State::Waiting:
		drawHeading(tr("Waiting for someone to join") + dots, howToJoin);
		break;
	case Company::State::Joining:
		drawHeading(tr("Connecting") + dots, {});
		break;
	case Company::State::Together:
		if (m_company->isHost()) {
			drawHeading(isFull ? tr("You are all here") : tr("Someone else can still join") + dots, isFull ? std::vector<std::string>{} : howToJoin);
		} else {
			const std::string chooser = namePerson(m_company->people()[0], 0);
			drawHeading(tr("You are in"), {m_company->isPlaying() ? tr("They are in a maze. You will enter the next one") + dots : tr("{} is choosing the maze", chooser) + dots});
		}
		drawPeople(256);
		top = 316;
		break;
	case Company::State::Over: // sin nadie más, es que no llegaron a juntarse
		drawHeading(m_company->people().size() < 2 ? tr("There is no connection") : tr("The game is over"), {describeEnd()});
		break;
	}
	m_menu.placeRows(m_canvas.width() / 2, top, 500);
	m_menu.drawRows(m_canvas);
}

} // namespace meshmaze
