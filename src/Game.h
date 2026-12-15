#pragma once

#include "Level.h"
#include "Math3D.h"
#include <array>
#include <string>
#include <vector>

// Owner: Member 2 (Gameplay, Controls & Level Designer)
// Game state machine, input handling, checkpoints, pickups, and scoring.

constexpr int LEVEL_COUNT = 9;
constexpr float TRAIL_LIFETIME = 8.0f;

enum class GameState {
    MENU,
    LEVEL_SELECT,
    HELP,
    AIMING,
    FLYING,
    PAUSED,
    CRASHED,
    LEVEL_WON,
    CAMPAIGN_WON
};

// Something the player should hear.
enum class GameSound {
    NONE,
    MENU_MOVE,
    LAUNCH,
    BURST,
    RING,
    PERFECT_RING,
    FUEL_CELL,
    CRASH,
    WIN
};

struct TrailPoint {
    Vec3 pos;
    float createdAt = 0.0f; // simTime when recorded; the trail fades by age.
};

// Points of one attempt. Ring and cell points grow during flight, the rest is added on a win.
struct Score {
    int rings = 0; // 50 to 200 per ring: more for passing close to its center.
    int cells = 0;
    int clear = 0;
    int fuel = 0;
    int time = 0;
    int retries = 0; // Zero or negative.

    int total() const;
};

// Best result ever reached on a level. A score of 0 means it was never finished.
struct LevelRecord {
    int bestScore = 0;
    int stars = 0;
};

struct GameContext {
    std::vector<LevelData> levels;
    int currentLevelIndex = 0; // Always a valid index into `levels` after initGame().
    GameState state = GameState::MENU;
    float stateTime = 0.0f; // Real seconds since the last state change.
    int menuIndex = 0;      // Highlighted menu entry.
    bool quitRequested = false;

    Vec3 satPos;
    Vec3 satPrevPos; // Position one physics step ago, for ring crossing and smooth drawing.
    Vec3 satVel;

    float fuel = 0.0f;
    int attempts = 1;
    int nextCheckpoint = 0;

    float yawDeg = 0.0f;
    float pitchDeg = 0.0f;
    float power = 0.0f; // 0..1 between the level's minSpeed and maxSpeed.

    float simTime = 0.0f;
    float fixedAccumulator = 0.0f; // Real time not yet consumed by a full physics step.
    float lastBurstTime = 0.0f;

    Score score;
    int earnedStars = 0;
    bool isNewRecord = false;
    const char* crashReason = "";
    std::string message; // Short in-flight notice such as "Perfect ring +200".
    float messageTime = 0.0f; // simTime when `message` appeared.

    GameSound pendingSound = GameSound::NONE; // Latest sound not yet played by main.cpp.

    std::vector<TrailPoint> trailPoints;
    std::vector<Vec3> previewPoints;

    std::array<LevelRecord, LEVEL_COUNT> records;
    bool recordsChanged = false; // Set on a new record until main.cpp saves it.
};

void initGame(GameContext& ctx);
void setState(GameContext& ctx, GameState state);
// Resets the world to the start of a level without leaving the current state.
void prepareLevel(GameContext& ctx, int levelIndex);
// Prepares a level and starts aiming.
void loadLevel(GameContext& ctx, int levelIndex);
void retryLevel(GameContext& ctx);
void updateGame(GameContext& ctx, float realDt);
void handleKeyDown(GameContext& ctx, unsigned char key);
void handleSpecialKey(GameContext& ctx, int key);

const LevelData& currentLevel(const GameContext& ctx);
// A level unlocks once the one before it has been finished.
bool isLevelUnlocked(const GameContext& ctx, int levelIndex);
int totalStars(const GameContext& ctx);
int totalBestScore(const GameContext& ctx);

// True on the title, level select, and help screens, where only the scenery is shown.
bool isSceneryOnly(const GameContext& ctx);

// Unit vector of the current yaw/pitch aim.
Vec3 aimDirection(const GameContext& ctx);

bool isBurstFiring(const GameContext& ctx);

// What to draw this frame. Screens rarely refresh exactly on a physics step, so drawing blends
// between the last two steps; drawing the raw step position makes motion visibly stutter.
Vec3 drawnSatellitePos(const GameContext& ctx);
float drawnTime(const GameContext& ctx);
