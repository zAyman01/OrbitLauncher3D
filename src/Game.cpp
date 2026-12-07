```cpp
#include "Game.h"
#include "Physics.h"
#include <GL/freeglut.h>
#include <cmath>
#include <algorithm>

// Owner: Member 2

namespace {

Vec3 aimDirection(float yaw, float pitch)
{
    const float y = yaw * 3.14159265f / 180.0f;
    const float p = pitch * 3.14159265f / 180.0f;

    return {
        std::cos(y) * std::cos(p),
        std::sin(p),
        std::sin(y) * std::cos(p)
    };
}

void updateAsteroids(LevelData& level, float time)
{
    for (Asteroid& a : level.asteroids) {
        float angle = a.initialAngle + time * a.orbitSpeed;

        a.currentPos = {
            a.orbitRadius * std::cos(angle),
            a.yOffset,
            a.orbitRadius * std::sin(angle)
        };
    }
}

bool collision(const Vec3& a, const Vec3& b, float radius)
{
    float x = a.x - b.x;
    float y = a.y - b.y;
    float z = a.z - b.z;

    return x * x + y * y + z * z <= radius * radius;
}

bool crossedCheckpoint(
    const Vec3& previous,
    const Vec3& current,
    const Checkpoint& cp)
{
    Vec3 a = previous - cp.pos;
    Vec3 b = current - cp.pos;

    float prevSide =
        a.x * cp.normal.x +
        a.y * cp.normal.y +
        a.z * cp.normal.z;

    float currentSide =
        b.x * cp.normal.x +
        b.y * cp.normal.y +
        b.z * cp.normal.z;

    // Must cross the checkpoint plane
    if (prevSide * currentSide > 0.0f)
        return false;

    // Must be close enough to the ring center
    float dx = current.x - cp.pos.x;
    float dy = current.y - cp.pos.y;
    float dz = current.z - cp.pos.z;

    float distanceSq =
        dx * dx +
        dy * dy +
        dz * dz;

    return distanceSq <= cp.radius * cp.radius;
}

void launch(GameContext& ctx)
{
    LevelData& level =
        ctx.levels[ctx.currentLevelIndex];

    Vec3 dir =
        aimDirection(
            ctx.yawDeg,
            ctx.pitchDeg
        );

    float speed =
        level.minSpeed +
        (level.maxSpeed - level.minSpeed) *
        ctx.power;

    ctx.satVel = dir * speed;
    ctx.state = GameState::FLYING;
}

} // namespace


void initGame(GameContext& ctx)
{
    ctx.levels = createLevels();
    loadLevel(ctx, 0);
}


void loadLevel(GameContext& ctx, int levelIndex)
{
    if (ctx.levels.empty())
        return;

    levelIndex = std::clamp(
        levelIndex,
        0,
        static_cast<int>(ctx.levels.size()) - 1
    );

    ctx.currentLevelIndex = levelIndex;
    ctx.attempts = 1;

    resetAttempt(ctx);
}


void resetAttempt(GameContext& ctx)
{
    if (ctx.levels.empty())
        return;

    LevelData& level =
        ctx.levels[ctx.currentLevelIndex];

    ctx.state = GameState::AIMING;

    ctx.satPos =
        level.launchPos;

    ctx.satPrevPos =
        level.launchPos;

    ctx.satVel =
        {0, 0, 0};

    ctx.fuel =
        level.maxFuel;

    ctx.nextCheckpoint =
        0;

    ctx.simTime =
        0.0f;

    ctx.burstTimer =
        0.0f;

    ctx.fixedAccumulator =
        0.0f;

    ctx.trailPoints.clear();
    ctx.previewPoints.clear();

    for (Checkpoint& cp : level.checkpoints)
        cp.passed = false;

    updateAsteroids(level, 0.0f);
}


void updateGame(
    GameContext& ctx,
    float realDt)
{
    if (ctx.levels.empty() ||
        ctx.state != GameState::FLYING)
        return;

    realDt =
        std::min(realDt, 0.1f);

    ctx.fixedAccumulator +=
        realDt;

    while (ctx.fixedAccumulator >= FIXED_DT) {

        ctx.fixedAccumulator -=
            FIXED_DT;

        LevelData& level =
            ctx.levels[ctx.currentLevelIndex];

        ctx.satPrevPos =
            ctx.satPos;

        ctx.simTime +=
            FIXED_DT;

        if (ctx.burstTimer > 0.0f) {

            ctx.burstTimer =
                std::max(
                    0.0f,
                    ctx.burstTimer - FIXED_DT
                );
        }

        ctx.trailPoints.push_back({
            ctx.satPos,
            0.0f
        });

        for (auto& p : ctx.trailPoints)
            p.age += FIXED_DT;

        while (ctx.trailPoints.size() > 120)
            ctx.trailPoints.erase(
                ctx.trailPoints.begin()
            );

        updateAsteroids(
            level,
            ctx.simTime
        );

        Body moon;
        Body* moonPtr = nullptr;

        if (level.moon.enabled) {

            moon =
                computeMoonBody(
                    level.moon,
                    ctx.simTime
                );

            moonPtr =
                &moon;
        }

        stepSatellite(
            ctx.satPos,
            ctx.satVel,
            level.planet,
            moonPtr,
            FIXED_DT
        );

        ctx.fuel -=
            0.05f * FIXED_DT;

        if (ctx.fuel <= 0.0f) {

            ctx.fuel = 0.0f;
            ctx.state =
                GameState::CRASHED;

            return;
        }

        // Planet collision
        if (collision(
                ctx.satPos,
                level.planet.pos,
                level.planet.radius +
                ctx.satRadius)) {

            ctx.state =
                GameState::CRASHED;

            return;
        }

        // Moon collision
        if (level.moon.enabled &&
            collision(
                ctx.satPos,
                moon.pos,
                moon.radius +
                ctx.satRadius)) {

            ctx.state =
                GameState::CRASHED;

            return;
        }

        // Asteroid collision
        for (const Asteroid& a :
             level.asteroids) {

            if (collision(
                    ctx.satPos,
                    a.currentPos,
                    a.radius +
                    ctx.satRadius)) {

                ctx.state =
                    GameState::CRASHED;

                return;
            }
        }

        // Checkpoint
        if (ctx.nextCheckpoint <
            static_cast<int>(
                level.checkpoints.size())) {

            Checkpoint& cp =
                level.checkpoints[
                    ctx.nextCheckpoint
                ];

            if (crossedCheckpoint(
                    ctx.satPrevPos,
                    ctx.satPos,
                    cp)) {

                cp.passed = true;

                ctx.nextCheckpoint++;

                if (ctx.nextCheckpoint >=
                    static_cast<int>(
                        level.checkpoints.size())) {

                    if (ctx.currentLevelIndex + 1 <
                        static_cast<int>(
                            ctx.levels.size())) {

                        ctx.state =
                            GameState::LEVEL_WON;

                    } else {

                        ctx.state =
                            GameState::CAMPAIGN_WON;
                    }

                    return;
                }
            }
        }
    }
}


void handleKeyDown(
    GameContext& ctx,
    unsigned char key)
{
    // Reset
    if (key == 'r' ||
        key == 'R') {

        resetAttempt(ctx);
    }

    // Pause
    else if (key == 'p' ||
             key == 'P') {

        if (ctx.state ==
            GameState::FLYING) {

            ctx.state =
                GameState::PAUSED;
        }

        else if (ctx.state ==
                 GameState::PAUSED) {

            ctx.state =
                GameState::FLYING;
        }
    }

    // Launch / Next Level
    else if (key == ' ') {

        if (ctx.state ==
            GameState::AIMING) {

            launch(ctx);
        }

        else if (ctx.state ==
                 GameState::LEVEL_WON) {

            loadLevel(
                ctx,
                ctx.currentLevelIndex + 1
            );
        }
    }

    // Pitch Up
    else if ((key == 'w' ||
              key == 'W') &&
             ctx.state ==
             GameState::AIMING) {

        ctx.pitchDeg =
            std::min(
                ctx.pitchDeg + 5.0f,
                75.0f
            );
    }

    // Pitch Down
    else if ((key == 's' ||
              key == 'S') &&
             ctx.state ==
             GameState::AIMING) {

        ctx.pitchDeg =
            std::max(
                ctx.pitchDeg - 5.0f,
                -75.0f
            );
    }

    // Burst
    else if (key == 't' ||
             key == 'T') {

        if (ctx.state ==
                GameState::FLYING &&
            ctx.fuel >= 8.0f) {

            ctx.satVel =
                ctx.satVel * 1.5f;

            ctx.fuel -=
                8.0f;

            ctx.burstTimer =
                0.2f;
        }
    }
}


void handleSpecialKey(
    GameContext& ctx,
    int key)
{
    if (ctx.state !=
        GameState::AIMING)
        return;

    // Yaw Left
    if (key == GLUT_KEY_LEFT) {

        ctx.yawDeg -= 5.0f;
    }

    // Yaw Right
    else if (key == GLUT_KEY_RIGHT) {

        ctx.yawDeg += 5.0f;
    }

    // Increase Power
    else if (key == GLUT_KEY_UP) {

        ctx.power =
            std::min(
                ctx.power + 0.05f,
                1.0f
            );
    }

    // Decrease Power
    else if (key == GLUT_KEY_DOWN) {

        ctx.power =
            std::max(
                ctx.power - 0.05f,
                0.05f
            );
    }
}
```
