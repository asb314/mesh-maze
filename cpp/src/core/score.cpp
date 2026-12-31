#include "core/score.h"

#include "core/letters.h"
#include "core/level.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <iomanip>
#include <set>
#include <sstream>

namespace meshmaze {

namespace {

constexpr int kExitPoints = 1000;
constexpr int kCrystalPoints = 1000; // si se cogen todos
constexpr int kTimePoints = 1000;	 // para quien no tardara nada; con el tiempo justo de la estrella, la mitad
constexpr int kMedalPoints = 500;
constexpr double kSkillShares[] = {0.5, 1, 1.5, 0.25};
static_assert(std::size(kSkillShares) == kSkillCount);

const std::string kDaily = "daily-";

bool isBefore(const Score& a, const Score& b) {
	return a.points != b.points ? a.points > b.points : a.seconds < b.seconds;
}

} // namespace

int pointsOf(const Session& session, unsigned medals) {
	if (session.isHorde()) {
		return session.player(session.watched()).points; // ya van contados
	}
	if (session.isDescent()) {
		return session.rules().kit->points + pointsOfFloor(session);
	}
	const auto crystals = static_cast<double>(session.crystals().size());
	const double target = session.targetSeconds();
	double points = kExitPoints + kMedalPoints * std::popcount(medals);
	points += kCrystalPoints * (crystals > 0 ? session.takenCount() / crystals : 1);
	points += target > 0 ? kTimePoints * target / (target + session.seconds()) : 0;
	return 10 * static_cast<int>(std::lround(points * kSkillShares[static_cast<int>(session.blueprint().skill)] / 10));
}

const std::vector<Score>& ScoreTable::scoresOf(const std::string& maze) const {
	static const std::vector<Score> kNone;
	const auto found = m_scores.find(maze);
	return found == m_scores.end() ? kNone : found->second;
}

int ScoreTable::placeOf(const std::string& maze, const Score& score) const {
	const std::vector<Score>& scores = scoresOf(maze);
	const auto place = static_cast<int>(std::upper_bound(scores.begin(), scores.end(), score, isBefore) - scores.begin());
	return place < kMostScores ? place : -1;
}

void ScoreTable::add(const std::string& maze, const Score& score) {
	const int place = placeOf(maze, score);
	if (place < 0) {
		return;
	}
	if (maze.starts_with(kDaily)) {
		std::erase_if(m_scores, [&](const auto& entry) { return entry.first.starts_with(kDaily) && entry.first != maze; });
	}
	std::vector<Score>& scores = m_scores[maze];
	scores.insert(scores.begin() + place, score);
	scores.resize(std::min<std::size_t>(scores.size(), kMostScores));
}

std::vector<std::string> ScoreTable::players() const {
	std::set<std::string> names;
	for (const auto& [maze, scores] : m_scores) {
		for (const Score& score : scores) {
			names.insert(score.player);
		}
	}
	return {names.begin(), names.end()};
}

std::vector<ScoreTable::Total> ScoreTable::totals() const {
	std::map<std::string, Total> totals;
	for (const Level& level : campaignLevels()) {
		std::set<std::string> counted; // la tabla va de más a menos: de cada nombre vale la primera
		for (const Score& score : scoresOf(level.id)) {
			if (counted.insert(score.player).second) {
				Total& total = totals[score.player];
				total.player = score.player;
				total.points += score.points;
				++total.mazes;
			}
		}
	}
	std::vector<Total> sorted;
	for (const auto& [player, total] : totals) {
		sorted.push_back(total);
	}
	std::stable_sort(sorted.begin(), sorted.end(), [](const Total& a, const Total& b) { return a.points > b.points; });
	return sorted;
}

std::string ScoreTable::toText() const {
	std::ostringstream text;
	text << std::fixed << std::setprecision(2);
	for (const auto& [maze, scores] : m_scores) {
		for (const Score& score : scores) {
			text << "score " << maze << ' ' << score.points << ' ' << score.seconds << ' ' << fileNameOf(score.skill) << ' ' << score.date << ' ' << score.player << '\n';
		}
	}
	return text.str();
}

// Lo que no se entiende se salta. Van por `add`, así que da igual en qué orden estén.
ScoreTable ScoreTable::fromText(const std::string& text) {
	ScoreTable table;
	std::istringstream lines(text);
	std::string line;
	while (std::getline(lines, line)) {
		std::istringstream words(line);
		std::string kind;
		std::string maze;
		std::string skill;
		Score score;
		if (!(words >> kind >> maze >> score.points >> score.seconds >> skill >> score.date) || kind != "score") {
			continue;
		}
		std::getline(words, score.player);
		score.player = cleanName(score.player);
		for (int i = 0; i < kSkillCount; ++i) {
			score.skill = skill == fileNameOf(static_cast<Skill>(i)) ? static_cast<Skill>(i) : score.skill;
		}
		if (!score.player.empty() && score.points > 0 && std::isfinite(score.seconds)) {
			table.add(maze, score);
		}
	}
	return table;
}

std::string dailyMaze(const std::string& day) {
	return kDaily + day;
}

} // namespace meshmaze
