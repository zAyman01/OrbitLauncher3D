#include "Game.h"
#include "Menu.h"
#include "Physics.h"
#include "Records.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <fstream>

// Window-free checks of the physics and game rules. Run with `ctest` or start OrbitTests directly.

namespace {
int g_failures = 0;

void check(bool passed, const char* description) {
    std::printf("[%s] %s\n", passed ? "PASS" : "FAIL", description);
    if (!passed) {
        ++g_failures;
    }
}

struct Aim {
    float yawDeg;
    float pitchDeg;
    float power;
    float burstTime = -1.0f; // Seconds after launch; negative for no burst.
};

GameContext launch(int levelIndex, const Aim& aim) {
    GameContext game;
    initGame(game);
    loadLevel(game, levelIndex);
    game.yawDeg = aim.yawDeg;
    game.pitchDeg = aim.pitchDeg;
    game.power = aim.power;
    handleKeyDown(game, ' ');
    return game;
}

void flyUntilOver(GameContext& game, float frameTime) {
    constexpr float MAX_FLIGHT_SEC = 20.0f;
    while (game.state == GameState::FLYING && game.simTime < MAX_FLIGHT_SEC) {
        updateGame(game, frameTime);
    }
}

void testOrbitKeepsItsEnergy() {
    const LevelData level = createLevels()[0];
    Vec3 pos = level.launchPos;
    Vec3 vel{0.0f, 0.0f, -5.5f}; // Slower than circular speed: a stretched orbit, the hard case.

    // For an inverse-square pull a = k / r^2, the energy v^2 / 2 - k / r never changes.
    // k is measured from the first step so the test does not repeat the game's constants.
    Vec3 probePos = pos;
    Vec3 probeVel{};
    stepSatellite(level, probePos, probeVel, 0.0f);
    const float k = length(probeVel) / FIXED_DT * dot(pos, pos);
    const auto energy = [&]() { return 0.5f * dot(vel, vel) - k / length(pos); };

    const float startEnergy = energy();
    float worstError = 0.0f;
    for (int step = 0; step < 30 * 120; ++step) {
        stepSatellite(level, pos, vel, 0.0f);
        worstError = std::max(worstError, std::fabs(energy() / startEnergy - 1.0f));
    }
    check(worstError < 0.002f, "30 s orbit keeps its energy within 0.2%");
}

void testPreviewMatchesFlight() {
    GameContext game = launch(2, {-102.0f, 21.0f, 0.41f});
    const std::vector<Vec3> preview = predictTrajectory(currentLevel(game), game.satVel);

    float worstGap = 0.0f;
    for (const Vec3& predicted : preview) {
        for (int step = 0; step < 5; ++step) { // The preview keeps every 5th physics step.
            updateGame(game, FIXED_DT);
        }
        worstGap = std::max(worstGap, distance(predicted, game.satPos));
    }
    check(!preview.empty() && worstGap < 0.001f, "trajectory preview matches the real flight");
}

void testFrameRateDoesNotChangeFlight() {
    GameContext slow = launch(3, {-102.0f, -33.0f, 0.33f});
    GameContext fast = slow;
    flyUntilOver(slow, 1.0f / 30.0f);
    flyUntilOver(fast, 1.0f / 144.0f);
    check(slow.state == fast.state && distance(slow.satPos, fast.satPos) < 0.001f,
          "flight is identical at 30 and 144 FPS");
}

void testDrawnPositionIsSmooth() {
    GameContext game = launch(0, {-105.0f, 0.0f, 0.41f});
    constexpr float FRAME = 1.0f / 144.0f;
    updateGame(game, FRAME);
    updateGame(game, FRAME);

    float worstJitter = 0.0f;
    for (int frame = 0; frame < 100; ++frame) {
        const Vec3 before = drawnSatellitePos(game);
        updateGame(game, FRAME);
        const float moved = distance(before, drawnSatellitePos(game));
        worstJitter = std::max(worstJitter, std::fabs(moved / (length(game.satVel) * FRAME) - 1.0f));
    }
    check(worstJitter < 0.05f, "drawn motion per frame is even at 144 FPS");
}

void testEveryLevelIsWinnable() {
    const Aim winningAims[] = {
        {-105.0f, 0.0f, 0.41f},
        {-102.0f, 0.0f, 0.45f},
        {-102.0f, 21.0f, 0.41f},
        {-102.0f, -33.0f, 0.33f},
        {-126.0f, 27.0f, 0.37f},
        {69.0f, -36.0f, 0.33f},
        {-72.0f, 33.0f, 0.29f},
        {-60.0f, 24.0f, 0.33f, 0.9f},
        {-81.0f, -30.0f, 0.25f}
    };
    for (int i = 0; i < LEVEL_COUNT; ++i) {
        const Aim& aim = winningAims[i];
        GameContext game = launch(i, aim);
        while (game.simTime < aim.burstTime) {
            updateGame(game, FIXED_DT);
        }
        if (aim.burstTime > 0.0f) {
            handleKeyDown(game, 't');
        }
        flyUntilOver(game, 1.0f / 60.0f);
        const GameState expected = (i == LEVEL_COUNT - 1) ? GameState::CAMPAIGN_WON : GameState::LEVEL_WON;
        char description[64];
        std::snprintf(description, sizeof(description), "level %d can be won with 3 stars", i + 1);
        check(game.state == expected && game.earnedStars == 3, description);
    }
}

void testBurstRules() {
    GameContext game = launch(0, {-90.0f, 0.0f, 0.45f});
    const float speedBefore = length(game.satVel);
    const float fuelBefore = game.fuel;
    handleKeyDown(game, 't');
    handleKeyDown(game, 't'); // Still cooling down, so this one must do nothing.
    check(length(game.satVel) > speedBefore && std::fabs(fuelBefore - game.fuel - 10.0f) < 0.001f,
          "burst speeds up once, costs 10 fuel, then cools down");

    GameContext empty = launch(0, {-90.0f, 0.0f, 0.45f});
    empty.fuel = 0.0f;
    const float coastingSpeed = length(empty.satVel);
    handleKeyDown(empty, 't');
    check(length(empty.satVel) == coastingSpeed, "burst does nothing without fuel");
}

void testCrashPauseAndRetry() {
    GameContext game = launch(0, {180.0f, 0.0f, 0.45f}); // Straight at the planet.
    handleKeyDown(game, 'p');
    updateGame(game, 0.05f);
    check(game.state == GameState::PAUSED && game.simTime == 0.0f, "pause freezes the flight");

    handleKeyDown(game, 'p');
    flyUntilOver(game, 1.0f / 60.0f);
    check(game.state == GameState::CRASHED, "flying into the planet crashes");

    handleKeyDown(game, 'r');
    check(game.state == GameState::AIMING && game.attempts == 2, "retry counts a new attempt");
}

void testScoreAndRecords() {
    GameContext game = launch(0, {-105.0f, 0.0f, 0.41f});
    flyUntilOver(game, 1.0f / 60.0f);
    const Score& score = game.score;
    check(score.rings > 0 && score.cells == 300 && score.clear == 1000 && score.fuel > 0 && score.time > 0,
          "a win scores rings, both fuel cells, remaining fuel, and time");
    check(game.records[0].bestScore == score.total() && game.recordsChanged && game.isNewRecord,
          "a first win becomes the level's record");

    const int best = game.records[0].bestScore;
    game.attempts = 4;
    handleKeyDown(game, 'r');
    check(game.state == GameState::AIMING && game.attempts == 1 && game.score.total() == 0,
          "replaying a won level starts fresh");
    game.yawDeg = -105.0f;
    game.power = 0.41f;
    handleKeyDown(game, ' ');
    game.attempts = 4; // Three retries: 300 points lower than the record.
    flyUntilOver(game, 1.0f / 60.0f);
    check(game.score.total() == best - 300 && game.records[0].bestScore == best && !game.isNewRecord,
          "a worse win costs retry points and keeps the old record");
}

void testLevelsUnlockInOrder() {
    GameContext game;
    initGame(game);
    check(isLevelUnlocked(game, 0) && !isLevelUnlocked(game, 1), "only level 1 is open at first");

    setState(game, GameState::LEVEL_SELECT);
    selectMenuItem(game, 1);
    activateMenuItem(game);
    check(game.state == GameState::LEVEL_SELECT, "a locked level cannot be started from the menu");

    game.records[0].bestScore = 1500;
    activateMenuItem(game);
    check(game.state == GameState::AIMING && game.currentLevelIndex == 1, "finishing level 1 opens level 2");
}

void testRecordsSurviveNewLevels() {
    const char* path = "test_records.txt";
    std::ofstream(path) << "1748 1548 0 0 0\n3 2 0 0 0\n"; // Saved when the game had 5 levels.
    GameContext game;
    initGame(game);
    loadRecords(game, path);
    check(totalBestScore(game) == 3296 && totalStars(game) == 5 && game.records[5].bestScore == 0,
          "a save file from the 5-level version loads correctly");

    game.records[LEVEL_COUNT - 1] = {2000, 3};
    saveRecords(game, path);
    GameContext reloaded;
    initGame(reloaded);
    loadRecords(reloaded, path);
    check(totalBestScore(reloaded) == 5296 && totalStars(reloaded) == 8, "saved records load back unchanged");
    std::remove(path);
}

void testMenuNavigation() {
    GameContext game;
    initGame(game);
    selectMenuItem(game, -1);
    check(game.menuIndex == 3, "menu selection wraps around");
    goBack(game);
    check(game.quitRequested, "Esc on the title screen quits");

    game = launch(0, {-90.0f, 0.0f, 0.45f});
    goBack(game);
    check(game.state == GameState::PAUSED, "Esc in flight pauses");
    activateMenuItem(game);
    check(game.state == GameState::FLYING, "Resume continues the flight");
}
} // namespace

int main() {
    testOrbitKeepsItsEnergy();
    testPreviewMatchesFlight();
    testFrameRateDoesNotChangeFlight();
    testDrawnPositionIsSmooth();
    testEveryLevelIsWinnable();
    testBurstRules();
    testCrashPauseAndRetry();
    testScoreAndRecords();
    testLevelsUnlockInOrder();
    testRecordsSurviveNewLevels();
    testMenuNavigation();
    return g_failures == 0 ? 0 : 1;
}
