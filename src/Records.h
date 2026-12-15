#pragma once

#include "Game.h"
#include <string>

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)
// Best score and stars per level, kept in a text file between runs.
// The first line holds one score per level and the second one star count per level.

// A missing or damaged file counts as no progress yet.
void loadRecords(GameContext& ctx, const std::string& path);
void saveRecords(const GameContext& ctx, const std::string& path);
