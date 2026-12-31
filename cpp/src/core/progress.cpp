#include "core/progress.h"

#include "core/horde.h"

#include "core/daily.h"
#include "core/letters.h"
#include "core/session.h"

#include <algorithm>
#include <bit>
#include <cstdlib>
#include <iomanip>
#include <iterator>
#include <sstream>

namespace meshmaze {

std::string recordIdOf(const std::string& levelId, Skill skill) {
	return skill == Skill::Normal ? levelId : levelId + '-' + fileNameOf(skill);
}

LevelRecord Progress::recordOf(const std::string& levelId) const {
	const auto found = levels.find(levelId);
	return found == levels.end() ? LevelRecord{} : found->second;
}

LevelRecord Progress::campaignRecordOf(int levelIndex) const {
	return recordOf(recordIdOf(campaignLevels()[levelIndex].id, skill));
}

namespace {

bool addTo(LevelRecord& record, unsigned stars, double seconds, unsigned medals) {
	record.stars |= stars;
	record.medals |= medals;
	const bool isBest = record.bestSeconds == 0 || seconds < record.bestSeconds;
	if (isBest) {
		record.bestSeconds = seconds;
	}
	return isBest;
}

} // namespace

bool Progress::addResult(const std::string& levelId, unsigned stars, double seconds, unsigned medals) {
	return addTo(levels[levelId], stars, seconds, medals);
}

bool Progress::addDailyResult(const std::string& day, unsigned stars, double seconds, unsigned medals) {
	if (day < daily.day) {
		return false; // uno de otro día que se quedó a medias, y ya se ha terminado otro posterior
	}
	if (daily.day != day) {
		daily.streak = isNextDay(daily.day, day) ? daily.streak + 1 : 1;
		daily.bestStreak = std::max(daily.bestStreak, daily.streak);
		daily.day = day;
		daily.record = {};
	}
	return addTo(daily.record, stars, seconds, medals);
}

LevelRecord Progress::dailyRecordOf(const std::string& day) const {
	return daily.day == day ? daily.record : LevelRecord{};
}

int Progress::streakOn(const std::string& day) const {
	return daily.day == day || isNextDay(daily.day, day) ? daily.streak : 0;
}

void Progress::markFinished(const std::string& levelId) {
	levels[levelId].stars |= StarExit;
}

void Progress::markFound(const std::string& levelId) {
	levels.try_emplace(levelId); // con todo a cero: encontrado, pero sin terminar
}

bool Progress::isListed(int levelIndex) const {
	const Level& level = campaignLevels()[levelIndex];
	return !level.isHidden() || levels.contains(level.id);
}

bool Progress::isUnlocked(int levelIndex) const {
	const std::vector<Level>& all = campaignLevels();
	if (all[levelIndex].isHidden()) {
		return isListed(levelIndex);
	}
	int previous = levelIndex - 1;
	while (previous >= 0 && all[previous].drawing) {
		--previous;
	}
	return previous < 0 || std::any_of(all.begin() + previous, all.end(), [this](const Level& level) { return !level.isHidden() && isFinished(level.id); });
}

bool Progress::isFinished(const std::string& levelId) const {
	unsigned stars = 0;
	for (int skill = 0; skill < kSkillCount; ++skill) {
		stars |= recordOf(recordIdOf(levelId, static_cast<Skill>(skill))).stars;
	}
	return (stars & StarExit) != 0;
}

int Progress::lastOpenOf(const std::vector<std::string>& mazeIds) const {
	const int last = static_cast<int>(mazeIds.size()) - 1;
	for (int i = last; i >= 0; --i) {
		if (isFinished(mazeIds[i])) {
			return std::min(i + 1, last);
		}
	}
	return 0;
}

int Progress::nextLevel() const {
	int level = 0;
	for (int next = level; next >= 0; next = levelAfter(level, false)) {
		level = next;
		if (campaignRecordOf(level).stars == 0) {
			break;
		}
	}
	return level;
}

int Progress::starTotal() const {
	int total = 0;
	for (int i = 0; i < static_cast<int>(campaignLevels().size()); ++i) {
		total += std::popcount(campaignRecordOf(i).stars);
	}
	return total;
}

int Progress::medalTotal() const {
	int total = 0;
	for (int i = 0; i < static_cast<int>(campaignLevels().size()); ++i) {
		total += std::popcount(campaignRecordOf(i).medals);
	}
	return total;
}

int Progress::mostStars() const {
	int total = 0;
	for (int i = 0; i < static_cast<int>(campaignLevels().size()); ++i) {
		total += isListed(i) ? 3 : 0;
	}
	return total;
}

double scaleOf(TextSize size) {
	constexpr double kScales[] = {1, 1.15, 1.3};
	static_assert(std::size(kScales) == kTextSizeCount);
	return kScales[static_cast<int>(size)];
}

double scaleOf(SightSize size) {
	constexpr double kScales[] = {0.7, 1, 1.5, 2.2};
	static_assert(std::size(kScales) == kSightSizeCount);
	return kScales[static_cast<int>(size)];
}

int stepIn(std::span<const int> choices, int value, int step) {
	const auto nearest = std::min_element(choices.begin(), choices.end(), [value](int one, int other) { return std::abs(one - value) < std::abs(other - value); });
	const auto place = nearest - choices.begin() + step;
	return choices[static_cast<std::size_t>(std::clamp<std::ptrdiff_t>(place, 0, std::ssize(choices) - 1))];
}

namespace {

struct QualityTraits {
	const char* name;
	int resolution;
	int smoothing;
	bool reflections;
	bool fullFog;
	bool glow;
};
constexpr QualityTraits kQualities[] = {
	{"Low", 70, 2, false, false, false},
	{"Medium", 100, 2, true, false, true},
	{"High", 100, 4, true, true, true},
};
static_assert(std::size(kQualities) == kQualityCount);

} // namespace

const char* nameQuality(Quality quality) {
	return quality == Quality::Custom ? "Custom" : kQualities[static_cast<int>(quality)].name;
}

Quality qualityOf(const Settings& settings) {
	for (int i = 0; i < kQualityCount; ++i) {
		const QualityTraits& traits = kQualities[i];
		if (settings.resolution == traits.resolution && settings.smoothing == traits.smoothing && settings.reflections == traits.reflections &&
			settings.fullFog == traits.fullFog && settings.glow == traits.glow) {
			return static_cast<Quality>(i);
		}
	}
	return Quality::Custom;
}

void setQuality(Settings& settings, Quality quality) {
	if (quality == Quality::Custom) {
		return;
	}
	const QualityTraits& traits = kQualities[static_cast<int>(quality)];
	settings.resolution = traits.resolution;
	settings.smoothing = traits.smoothing;
	settings.reflections = traits.reflections;
	settings.fullFog = traits.fullFog;
	settings.glow = traits.glow;
}

std::string Progress::toText() const {
	std::ostringstream text;
	text << std::fixed << std::setprecision(2);
	for (const auto& [id, record] : levels) {
		text << "level " << id << ' ' << record.stars << ' ' << record.bestSeconds << ' ' << record.medals << '\n';
	}
	if (!daily.day.empty()) {
		text << "daily " << daily.day << ' ' << daily.record.stars << ' ' << daily.record.bestSeconds << ' ' << daily.streak << ' ' << daily.bestStreak << ' ' << daily.record.medals << '\n';
	}
	if (!player.empty()) {
		text << "player " << player << '\n';
	}
	if (!partnerAddress.empty()) {
		text << "partner " << partnerAddress << '\n';
	}
	text << "friendlyfire " << party.hasFriendlyFire << '\n';
	text << "versus " << static_cast<int>(party.mode) << ' ' << party.goal << ' ' << party.minutes << '\n'; // el primero, cómo se juega
	text << "waves " << party.waves << '\n';
	text << "arena " << static_cast<int>(arenaSize) << ' ' << arena << '\n';
	if (descent) {
		text << "descent " << descent->seed << ' ' << static_cast<int>(descent->skill) << ' ' << descent->isChoosing << ' ' << descent->kit.toText() << '\n';
	}
	text << "language " << static_cast<int>(settings.language) << '\n';
	text << "volume " << settings.volume << '\n';
	text << "music " << settings.music << '\n';
	text << "musicstyle " << static_cast<int>(settings.musicStyle) << '\n';
	text << "levelmusic " << settings.levelMusic << '\n';
	text << "effects " << settings.effects << '\n';
	text << "voicevolume " << settings.voices << '\n';
	text << "soundcaptions " << settings.soundCaptions << '\n';
	text << "textsize " << static_cast<int>(settings.textSize) << '\n';
	text << "mouse " << settings.mouseSpeed << '\n';
	text << "invert " << settings.invertMouse << '\n';
	text << "fullscreen " << settings.fullscreen << '\n';
	text << "keylights " << settings.keyLights << '\n';
	text << "exitlabel " << settings.exitLabel << '\n';
	text << "guardlabels " << settings.guardLabels << '\n';
	text << "sightsize " << static_cast<int>(settings.sightSize) << '\n';
	text << "sightcolor " << static_cast<int>(settings.sightColor) << '\n';
	text << "sightopacity " << settings.sightOpacity << '\n';
	text << "view " << static_cast<int>(settings.view) << '\n';
	text << "walltextures " << settings.wallTextures << '\n';
	text << "cellgrid " << settings.cellGrid << '\n';
	text << "reflections " << settings.reflections << '\n';
	text << "window " << settings.windowWidth << ' ' << settings.windowHeight << '\n';
	text << "resolution " << settings.resolution << '\n';
	text << "smoothing " << settings.smoothing << '\n';
	text << "fullfog " << settings.fullFog << '\n';
	text << "glow " << settings.glow << '\n';
	text << "softflashes " << settings.softFlashes << '\n';
	text << "dizzysway " << settings.dizzySway << '\n';
	text << "lowhealthblood " << settings.lowHealthBlood << '\n';
	text << "brightness " << settings.brightness << '\n';
	text << "fieldofview " << settings.fieldOfView << '\n';
	text << "vsync " << settings.vsync << '\n';
	text << "framelimit " << settings.frameLimit << '\n';
	text << "showfps " << settings.showFps << '\n';
	text << "map3d " << settings.is3dMap << '\n';
	text << "ghost " << settings.showGhost << '\n';
	text << "swapsticks " << settings.swapSticks << '\n';
	text << "crouchtoggle " << settings.crouchToggle << '\n';
	text << "aimtoggle " << settings.aimToggle << '\n';
	text << "rumble " << settings.rumble << '\n';
	text << settings.controls.toText();
	text << "skill " << static_cast<int>(skill) << '\n';
	text << "difficulty " << static_cast<int>(difficulty) << '\n';
	text << "free " << freeMaze.size << ' ' << freeMaze.gravity << ' ' << freeMaze.longCorridors << ' '
		 << static_cast<int>(freeMaze.material) << ' ' << freeMaze.guards << ' '
		 << freeMaze.doors << ' ' << static_cast<int>(freeMaze.lighting) << ' ' << freeMaze.spiders << ' ' << freeMaze.plainDoors << ' ' << freeMaze.secrets << ' ' << freeMaze.weapons << ' ' << freeMaze.hasWindows << ' '
		 << freeMaze.levers << ' ' << freeMaze.teleports << ' ' << freeMaze.fires << ' ' << freeMaze.lifts << ' ' << freeMaze.hasIdol << ' ' << freeMaze.powers << ' ' << freeMaze.ambushes << ' ' << freeMaze.shooters << ' ' << freeMaze.hunters << ' ' << freeMaze.fogs << ' ' << freeMaze.cleverGuards << ' ' << freeMaze.hasFriend << ' ' << freeMaze.supplies << ' ' << freeMaze.traps << ' ' << freeMaze.pools << ' ' << freeMaze.bottles << ' ' << freeMaze.ponds << ' ' << freeMaze.toxicPonds << ' ' << freeMaze.fountains << ' ' << freeMaze.timedLevers << ' ' << freeMaze.crushers << ' ' << freeMaze.currents << ' ' << freeMaze.survivors << ' ' << freeMaze.cameras << ' ' << freeMaze.gases << ' ' << freeMaze.cables << ' ' << freeMaze.lows << ' ' << freeMaze.hoists << ' ' << freeMaze.hardFalls << ' ' << freeMaze.flyers << ' ' << freeMaze.targets << ' ' << freeMaze.rafts << ' ' << freeMaze.bends << ' ' << freeMaze.heights << ' ' << freeMaze.grenades << ' ' << freeMaze.bystanders << '\n';
	return text.str();
}

// Van al final de la línea: en los ficheros de antes no están.
static unsigned readMedals(std::istream& words) {
	unsigned medals = 0;
	words >> medals;
	return medals & (MedalUnseen | MedalUnhurt | MedalByHeart);
}

Progress Progress::fromText(const std::string& text) {
	Progress progress;
	Settings& settings = progress.settings;
	std::istringstream lines(text);
	std::string line;
	while (std::getline(lines, line)) {
		std::istringstream words(line);
		std::string name;
		words >> name;
		if (name == "level") {
			std::string id;
			LevelRecord record;
			if (words >> id >> record.stars >> record.bestSeconds) {
				record.stars &= StarExit | StarCrystals | StarTime;
				record.medals = readMedals(words);
				progress.levels[id] = record;
			}
			continue;
		}
		if (name == "daily") {
			DailyRecord daily;
			if (words >> daily.day >> daily.record.stars >> daily.record.bestSeconds >> daily.streak >> daily.bestStreak) {
				daily.record.stars &= StarExit | StarCrystals | StarTime;
				daily.record.medals = readMedals(words);
				progress.daily = daily;
			}
			continue;
		}
		if (name == "player") {
			std::getline(words, progress.player);
			progress.player = cleanName(progress.player);
			continue;
		}
		if (name == "key" || name == "button") {
			std::string rest;
			std::getline(words >> std::ws, rest);
			settings.controls.read(name == "key" ? Device::Keyboard : Device::Gamepad, rest);
			continue;
		}
		if (name == "partner") {
			words >> progress.partnerAddress;
			continue;
		}
		if (name == "descent") {
			Descent descent;
			int skill = 0;
			std::string rest;
			if (words >> descent.seed >> skill >> descent.isChoosing && std::getline(words >> std::ws, rest)) {
				descent.skill = static_cast<Skill>(std::clamp(skill, 0, static_cast<int>(Skill::Nightmare)));
				if (const std::optional<Kit> kit = Kit::fromText(rest)) {
					descent.kit = *kit;
					progress.descent = descent;
				}
			}
			continue;
		}
		if (name == "arena") {
			int size = 0;
			std::string arena;
			if (words >> size && std::getline(words >> std::ws, arena)) {
				progress.arenaSize = static_cast<ArenaSize>(std::clamp(size, 0, kArenaSizeCount - 1));
				progress.arena = arena;
			}
			continue;
		}
		// El resto son números. Se leen todos y se ajustan a lo permitido.
		std::vector<int> values;
		for (int value = 0; words >> value;) {
			values.push_back(value);
		}
		if (values.empty()) {
			continue;
		}
		const int value = values[0];
		if (name == "language") {
			settings.language = static_cast<Language>(std::clamp(value, 0, kLanguageCount - 1));
		} else if (name == "volume") {
			settings.volume = std::clamp(value, 0, 10);
		} else if (name == "music") {
			settings.music = std::clamp(value, 0, 10);
		} else if (name == "musicstyle") {
			settings.musicStyle = static_cast<MusicStyle>(std::clamp(value, 0, kMusicStyleCount - 1));
		} else if (name == "levelmusic") {
			settings.levelMusic = value != 0;
		} else if (name == "effects") {
			settings.effects = std::clamp(value, 0, 10);
		} else if (name == "voices" && value == 0) { // de antes de que tuvieran volumen: quitadas
			settings.voices = 0;
		} else if (name == "voicevolume") {
			settings.voices = std::clamp(value, 0, 10);
		} else if (name == "soundcaptions") {
			settings.soundCaptions = value != 0;
		} else if (name == "textsize") {
			settings.textSize = static_cast<TextSize>(std::clamp(value, 0, kTextSizeCount - 1));
		} else if (name == "friendlyfire") {
			progress.party.hasFriendlyFire = value != 0;
		} else if (name == "versus" && values.size() >= 3) {
			progress.party.mode = static_cast<PartyMode>(std::clamp(value, 0, kPartyModeCount - 1));
			progress.party.goal = stepIn(kGoals, values[1], 0);
			progress.party.minutes = stepIn(kMinutes, values[2], 0);
		} else if (name == "waves") {
			progress.party.waves = stepIn(kWaveChoices, value, 0);
		} else if (name == "mouse") {
			settings.mouseSpeed = std::clamp(value, 1, 10);
		} else if (name == "invert") {
			settings.invertMouse = value != 0;
		} else if (name == "fullscreen") {
			settings.fullscreen = value != 0;
		} else if (name == "keylights") {
			settings.keyLights = value != 0;
		} else if (name == "exitlabel") {
			settings.exitLabel = value != 0;
		} else if (name == "guardlabels") {
			settings.guardLabels = value != 0;
		} else if (name == "view") {
			settings.view = static_cast<WallView>(std::clamp(value, 0, kWallViewCount - 1));
		} else if (name == "walltextures") {
			settings.wallTextures = value != 0;
		} else if (name == "cellgrid") {
			settings.cellGrid = value != 0;
		} else if (name == "reflections") {
			settings.reflections = value != 0;
		} else if (name == "window" && values.size() >= 2) {
			settings.windowWidth = std::clamp(values[0], 100, 20000);
			settings.windowHeight = std::clamp(values[1], 100, 20000);
		} else if (name == "resolution") {
			settings.resolution = stepIn(kResolutions, value, 0);
		} else if (name == "smoothing") {
			settings.smoothing = stepIn(kSmoothings, value, 0);
		} else if (name == "fullfog") {
			settings.fullFog = value != 0;
		} else if (name == "glow") {
			settings.glow = value != 0;
		} else if (name == "softflashes") {
			settings.softFlashes = value != 0;
		} else if (name == "dizzysway") {
			settings.dizzySway = value != 0;
		} else if (name == "lowhealthblood") {
			settings.lowHealthBlood = value != 0;
		} else if (name == "brightness") {
			settings.brightness = std::clamp(value, 0, 10);
		} else if (name == "fieldofview") {
			settings.fieldOfView = std::clamp(value, kNarrowestView, kWidestView);
		} else if (name == "vsync") {
			settings.vsync = value != 0;
		} else if (name == "framelimit") {
			settings.frameLimit = stepIn(kFrameLimits, value, 0);
		} else if (name == "showfps") {
			settings.showFps = value != 0;
		} else if (name == "map3d") {
			settings.is3dMap = value != 0;
		} else if (name == "ghost") {
			settings.showGhost = value != 0;
		} else if (name == "swapsticks") {
			settings.swapSticks = value != 0;
		} else if (name == "crouchtoggle") {
			settings.crouchToggle = value != 0;
		} else if (name == "aimtoggle") {
			settings.aimToggle = value != 0;
		} else if (name == "rumble") {
			settings.rumble = value != 0;
		} else if (name == "sightsize") {
			settings.sightSize = static_cast<SightSize>(std::clamp(value, 0, kSightSizeCount - 1));
		} else if (name == "sightcolor") {
			settings.sightColor = static_cast<SightColor>(std::clamp(value, 0, kSightColorCount - 1));
		} else if (name == "sightopacity") {
			settings.sightOpacity = std::clamp(value, kFaintestSight, 100);
		} else if (name == "skill") {
			progress.skill = value >= 0 && value < kSkillCount ? static_cast<Skill>(value) : Skill::Normal;
		} else if (name == "difficulty") {
			progress.difficulty = static_cast<Difficulty>(std::clamp(value, 0, kDifficultyCount - 1));
		} else if (name == "free" && values.size() >= 4) {
			// Los ficheros de versiones anteriores no traen los últimos: se quedan como están.
			std::size_t place = 0;
			const auto read = [&](int& setting, int lowest, int highest) {
				setting = place < values.size() ? std::clamp(values[place], lowest, highest) : setting;
				++place;
			};
			const auto readFlag = [&](bool& setting) {
				setting = place < values.size() ? values[place] != 0 : setting;
				++place;
			};
			Level& level = progress.freeMaze;
			int material = 0;
			int lighting = 0;
			read(level.size, 3, 12);
			readFlag(level.gravity);
			readFlag(level.longCorridors);
			read(material, 0, kWallChoiceCount - 1);
			read(level.guards, 0, kMaxGuards);
			read(level.doors, 0, kMaxDoors);
			read(lighting, 0, kLightingCount - 1);
			read(level.spiders, 0, kMaxGuards - level.guards);
			read(level.plainDoors, 0, kMaxPlainDoors);
			read(level.secrets, 0, kMaxSecrets);
			read(level.weapons, 0, kMostWeapons);
			readFlag(level.hasWindows);
			read(level.levers, 0, level.doors);
			read(level.teleports, 0, kMaxTeleports);
			read(level.fires, 0, kMaxFires);
			read(level.lifts, 0, level.gravity ? kMaxLifts : 0);
			readFlag(level.hasIdol);
			read(level.powers, 0, kMaxPowers);
			read(level.ambushes, 0, kMaxGuards - level.guards - level.spiders);
			read(level.shooters, 0, level.guards);
			read(level.hunters, 0, level.guards - level.shooters);
			read(level.fogs, 0, kMaxFogs);
			readFlag(level.cleverGuards);
			readFlag(level.hasFriend);
			read(level.supplies, 0, kMaxSupplies);
			read(level.traps, 0, kMaxTraps);
			read(level.pools, 0, kMaxPools);
			read(level.bottles, 0, kMaxBottles);
			read(level.ponds, 0, level.gravity ? kMaxPonds : 0);
			read(level.toxicPonds, 0, level.gravity ? kMaxPonds : 0);
			read(level.fountains, 0, kMaxFountains);
			read(level.timedLevers, 0, level.levers);
			read(level.crushers, 0, kMaxCrushers);
			read(level.currents, 0, level.pools);
			read(level.survivors, 0, kMaxSurvivors);
			read(level.cameras, 0, kMaxCameras);
			read(level.gases, 0, kMaxGases);
			read(level.cables, 0, kMaxCables);
			read(level.lows, 0, level.gravity ? kMaxLows : 0);
			read(level.hoists, 0, level.gravity ? kMaxHoists : 0);
			readFlag(level.hardFalls);
			read(level.flyers, 0, level.guards - level.shooters - level.hunters);
			read(level.targets, 0, level.doors - level.levers);
			read(level.rafts, 0, level.gravity ? kMaxRafts : 0);
			read(level.bends, 0, kMaxBends);
			read(level.heights, 0, level.gravity ? kMaxHeights : 0);
			read(level.grenades, 0, kMaxGrenades);
			read(level.bystanders, 0, kMaxBystanders);
			level.material = static_cast<Material>(material);
			level.lighting = static_cast<Lighting>(lighting);
		}
	}
	return progress;
}

} // namespace meshmaze
