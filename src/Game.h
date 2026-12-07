#pragma once

#include "Level.h"
#include "Math3D.h"
#include <array>
#include <vector>

// Owner: Member 2 (Gameplay, Controls & Level Designer)
// Game state machine, input handling, collisions, and scoring state.

enum class GameState {
    MENU,
    AIMING,
    FLYING,
    PAUSED,
    CRASHED,
    LEVEL_WON,
    CAMPAIGN_WON
};

struct TrailPoint {
    Vec3 pos{0.0f, 0.0f, 0.0f};
    float age = 0.0f;
};

struct GameContext {
    std::vector<LevelData> levels;
    int currentLevelIndex = 0;
    GameState state = GameState::AIMING;

    Vec3 satPos{6.0f, 0.0f, 0.0f};
    Vec3 satVel{0.0f, 0.0f, 0.0f};
    Vec3 satPrevPos{6.0f, 0.0f, 0.0f};
    float satRadius = 0.32f;

    float fuel = 100.0f;
    int attempts = 1;
    int nextCheckpoint = 0;

    float yawDeg = -90.0f;
    float pitchDeg = 0.0f;
    float power = 0.45f;

    float simTime = 0.0f;
    float burstTimer = 0.0f;
    float fixedAccumulator = 0.0f;
    float trailSampleTimer = 0.0f;
    float burstCooldown = 0.0f;

    int lastLevelScore = 0;
    int lastLevelStars = 0;
    const char* crashReason = "";

    std::vector<TrailPoint> trailPoints;
    std::vector<Vec3> previewPoints;
    std::array<int, 5> bestScores{0, 0, 0, 0, 0};
};

void initGame(GameContext& ctx);
void loadLevel(GameContext& ctx, int levelIndex);
void resetAttempt(GameContext& ctx);
void updateGame(GameContext& ctx, float realDt);
void handleKeyDown(GameContext& ctx, unsigned char key);
void handleSpecialKey(GameContext& ctx, int key);
