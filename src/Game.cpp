#include "Game.h"
#include "Physics.h"

// Owner: Member 2 (Gameplay, Controls & Level Designer)

void initGame(GameContext& ctx) {
    ctx.levels = createLevels();
    loadLevel(ctx, 0);
    // TODO (Member 2): Load persisted best scores from best_score.txt.
}

void loadLevel(GameContext& ctx, int levelIndex) {
    if (ctx.levels.empty()) {
        return;
    }
    if (levelIndex < 0 || levelIndex >= static_cast<int>(ctx.levels.size())) {
        levelIndex = 0;
    }
    ctx.currentLevelIndex = levelIndex;
    ctx.attempts = 1;
    resetAttempt(ctx);
}

void resetAttempt(GameContext& ctx) {
    if (ctx.levels.empty()) {
        return;
    }
    LevelData& lvl = ctx.levels[ctx.currentLevelIndex];
    ctx.state = GameState::AIMING;
    ctx.satPos = lvl.launchPos;
    ctx.satPrevPos = lvl.launchPos;
    ctx.satVel = {0.0f, 0.0f, 0.0f};
    ctx.fuel = lvl.maxFuel;
    ctx.nextCheckpoint = 0;
    ctx.simTime = 0.0f;
    ctx.burstTimer = 0.0f;
    ctx.trailPoints.clear();

    for (Checkpoint& cp : lvl.checkpoints) {
        cp.passed = false;
    }

    // TODO (Member 2): Recompute initial previewPoints using predictTrajectory().
    ctx.previewPoints.clear();
}

void updateGame(GameContext& ctx, float realDt) {
    // TODO (Member 2): Implement fixed-timestep accumulator loop (FIXED_DT),
    // moon/asteroid orbit updates, trail sampling, plane-crossing ring checks,
    // planet/moon/asteroid crash detection, and star rating calculation.
    (void)ctx;
    (void)realDt;
}

void handleKeyDown(GameContext& ctx, unsigned char key) {
    // TODO (Member 2): Wire W/S (pitch), Space (launch/advance), T (burst),
    // P (pause/resume), and R (reset attempt).
    if (key == 'r' || key == 'R') {
        resetAttempt(ctx);
    }
}

void handleSpecialKey(GameContext& ctx, int key) {
    // TODO (Member 2): Wire GLUT_KEY_LEFT / RIGHT (yaw) and GLUT_KEY_UP / DOWN (power).
    (void)ctx;
    (void)key;
}
