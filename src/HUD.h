#pragma once

#include "Game.h"

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)
// Draws 2D orthographic HUD, fuel bar, speed/altitude telemetry, and overlays.

void renderHUD(const GameContext& ctx, int windowWidth, int windowHeight);

// Best-score persistence (best_score.txt: five integers, one per level).
// A missing or unreadable file is ignored; saving never lowers a stored score.
void loadBestScores(GameContext& ctx);
void saveBestScores(const GameContext& ctx);
