#include "Records.h"
#include <algorithm>
#include <fstream>
#include <sstream>

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)

void loadRecords(GameContext& ctx, const std::string& path) {
    // Reading line by line keeps the two lists apart: a file saved when the game had fewer levels
    // has shorter lines, and the levels it does not know stay at 0.
    std::ifstream file(path);
    std::string line;
    std::getline(file, line);
    std::istringstream scores(line);
    line.clear();
    std::getline(file, line);
    std::istringstream starCounts(line);

    for (LevelRecord& record : ctx.records) {
        int score = 0;
        scores >> score; // Leaves 0 once the line runs out or is unreadable.
        record.bestScore = std::max(0, score);

        int stars = 0;
        starCounts >> stars;
        // Files from before stars were saved have only scores; a finished level is worth one star.
        const int minimum = (record.bestScore > 0) ? 1 : 0;
        record.stars = std::clamp(stars, minimum, minimum * 3);
    }
}

void saveRecords(const GameContext& ctx, const std::string& path) {
    std::ofstream file(path);
    for (const LevelRecord& record : ctx.records) {
        file << record.bestScore << ' ';
    }
    file << '\n';
    for (const LevelRecord& record : ctx.records) {
        file << record.stars << ' ';
    }
    file << '\n';
}
