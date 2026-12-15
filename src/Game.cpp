#include "Game.h"
#include "Physics.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstddef>

// Owner: Member 2 (Gameplay, Controls & Level Designer)

namespace {
constexpr float PI_F = 3.14159265358979323846f;
constexpr float DEG_TO_RAD = PI_F / 180.0f;

constexpr float MAX_REAL_DT = 0.05f;

constexpr float MIN_PITCH_DEG = -60.0f;
constexpr float MAX_PITCH_DEG = 60.0f;
constexpr float YAW_STEP_DEG = 3.0f;
constexpr float PITCH_STEP_DEG = 3.0f;
constexpr float POWER_STEP = 0.04f;

constexpr float DEFAULT_YAW_DEG = -90.0f;
constexpr float DEFAULT_PITCH_DEG = 0.0f;
constexpr float DEFAULT_POWER = 0.45f;

constexpr float LAUNCH_BASE_FUEL = 5.0f;
constexpr float LAUNCH_POWER_FUEL_SCALE = 25.0f;

constexpr float BURST_COST = 10.0f;
constexpr float BURST_DELTA_V = 1.8f;
constexpr float BURST_COOLDOWN_SEC = 0.25f;
constexpr float BURST_FLARE_SEC = 0.20f;

constexpr float TRAIL_SAMPLE_INTERVAL = 0.04f;
constexpr std::size_t MAX_TRAIL_POINTS = 250;

constexpr float MAX_ORBIT_RADIUS = 60.0f;
constexpr float RING_PASS_TOLERANCE = 0.25f;
constexpr int PREVIEW_STEPS = 220;

float wrapAngleDeg(float deg) {
    float wrapped = std::fmod(deg + 180.0f, 360.0f);
    if (wrapped < 0.0f) {
        wrapped += 360.0f;
    }
    wrapped -= 180.0f;
    return (wrapped <= -180.0f) ? 180.0f : wrapped;
}

Vec3 aimDirection(float yawDeg, float pitchDeg) {
    const float y = yawDeg * DEG_TO_RAD;
    const float p = pitchDeg * DEG_TO_RAD;
    const float cosP = std::cos(p);

    return {
        cosP * std::cos(y),
        std::sin(p),
        cosP * std::sin(y)
    };
}

Vec3 launchVelocity(
    const LevelData& level,
    float yawDeg,
    float pitchDeg,
    float power)
{
    const float clampedPower = clamp(power, 0.0f, 1.0f);
    const float speed =
        level.minSpeed +
        (level.maxSpeed - level.minSpeed) * clampedPower;

    return aimDirection(yawDeg, pitchDeg) * speed;
}

void recomputePreview(GameContext& ctx) {
    if (ctx.levels.empty()) {
        ctx.previewPoints.clear();
        return;
    }

    const LevelData& level =
        ctx.levels[
            static_cast<std::size_t>(
                ctx.currentLevelIndex
            )
        ];

    const Vec3 vel =
        launchVelocity(
            level,
            ctx.yawDeg,
            ctx.pitchDeg,
            ctx.power
        );

    ctx.previewPoints =
        predictTrajectory(
            level,
            level.launchPos,
            vel,
            0.0f,
            PREVIEW_STEPS
        );
}

void updateAsteroids(LevelData& level, float simTime) {
    for (Asteroid& a : level.asteroids) {
        const float angle =
            a.initialAngle +
            simTime * a.orbitSpeed;

        a.currentPos = {
            a.orbitRadius * std::cos(angle),
            a.yOffset,
            a.orbitRadius * std::sin(angle)
        };
    }
}

bool spheresCollide(
    const Vec3& a,
    const Vec3& b,
    float combinedRadius)
{
    return distanceSq(a, b) <=
           combinedRadius * combinedRadius;
}

bool crossedCheckpoint(
    const Vec3& prevPos,
    const Vec3& currPos,
    const Checkpoint& cp)
{
    const Vec3 n = normalize(cp.normal);

    if (lengthSq(n) < 1e-8f) {
        return false;
    }

    const float d0 =
        dot(prevPos - cp.pos, n);

    const float d1 =
        dot(currPos - cp.pos, n);

    if (d0 * d1 > 0.0f) {
        return false;
    }

    const float denom =
        std::fabs(d0) + std::fabs(d1);

    const Vec3 hitPos =
        (denom > 1e-6f)
            ? (
                prevPos +
                (currPos - prevPos) *
                (std::fabs(d0) / denom)
              )
            : currPos;

    const float passRadius =
        cp.radius + RING_PASS_TOLERANCE;

    return distanceSq(hitPos, cp.pos) <=
           passRadius * passRadius;
}

int computeStars(
    int attempts,
    float fuelRemaining,
    float maxFuel)
{
    const float fuelRatio =
        (maxFuel > 0.0f)
            ? (fuelRemaining / maxFuel)
            : 0.0f;

    if (attempts <= 2 && fuelRatio >= 0.35f) {
        return 3;
    }

    if (attempts <= 5 && fuelRatio >= 0.15f) {
        return 2;
    }

    return 1;
}

int computeScore(
    int attempts,
    float fuelRemaining)
{
    const int raw =
        1000 +
        static_cast<int>(
            std::lround(
                fuelRemaining * 10.0f
            )
        ) -
        (attempts - 1) * 100;

    return std::max(100, raw);
}

void triggerCrash(
    GameContext& ctx,
    const char* reason)
{
    ctx.state = GameState::CRASHED;
    ctx.crashReason = reason;
    ctx.burstTimer = 0.0f;
    ctx.burstCooldown = 0.0f;
}

void launchSatellite(GameContext& ctx) {
    LevelData& level =
        ctx.levels[
            static_cast<std::size_t>(
                ctx.currentLevelIndex
            )
        ];

    const float clampedPower =
        clamp(ctx.power, 0.0f, 1.0f);

    const float launchCost =
        LAUNCH_BASE_FUEL +
        clampedPower *
        LAUNCH_POWER_FUEL_SCALE;

    ctx.fuel =
        std::max(
            0.0f,
            ctx.fuel - launchCost
        );

    ctx.satVel =
        launchVelocity(
            level,
            ctx.yawDeg,
            ctx.pitchDeg,
            clampedPower
        );

    ctx.satPrevPos = ctx.satPos;
    ctx.crashReason = "";
    ctx.trailSampleTimer = 0.0f;
    ctx.trailPoints.clear();
    ctx.trailPoints.push_back({
        ctx.satPos,
        0.0f
    });

    ctx.state = GameState::FLYING;
}

} // namespace

void initGame(GameContext& ctx) {
    ctx.levels = createLevels();
    loadLevel(ctx, 0);

    // Start on the title/menu screen.
    ctx.state = GameState::MENU;
}

void loadLevel(GameContext& ctx, int levelIndex) {
    if (ctx.levels.empty()) {
        return;
    }

    ctx.currentLevelIndex = std::clamp(
        levelIndex,
        0,
        static_cast<int>(ctx.levels.size()) - 1
    );

    ctx.attempts = 1;
    ctx.yawDeg = DEFAULT_YAW_DEG;
    ctx.pitchDeg = DEFAULT_PITCH_DEG;
    ctx.power = DEFAULT_POWER;
    ctx.lastLevelScore = 0;
    ctx.lastLevelStars = 0;
    ctx.crashReason = "";

    resetAttempt(ctx);
}

void resetAttempt(GameContext& ctx) {
    if (ctx.levels.empty()) {
        return;
    }

    LevelData& level =
        ctx.levels[
            static_cast<std::size_t>(
                ctx.currentLevelIndex
            )
        ];

    ctx.state = GameState::AIMING;
    ctx.satPos = level.launchPos;
    ctx.satPrevPos = level.launchPos;
    ctx.satVel = {0.0f, 0.0f, 0.0f};
    ctx.fuel = level.maxFuel;
    ctx.nextCheckpoint = 0;
    ctx.simTime = 0.0f;
    ctx.burstTimer = 0.0f;
    ctx.burstCooldown = 0.0f;
    ctx.fixedAccumulator = 0.0f;
    ctx.trailSampleTimer = 0.0f;
    ctx.crashReason = "";
    ctx.trailPoints.clear();

    for (Checkpoint& cp : level.checkpoints) {
        cp.passed = false;
    }

    updateAsteroids(level, 0.0f);
    recomputePreview(ctx);
}

void updateGame(GameContext& ctx, float realDt) {
    if (ctx.levels.empty() ||
        ctx.state != GameState::FLYING) {
        return;
    }

    const float clampedDt =
        clamp(
            realDt,
            0.0f,
            MAX_REAL_DT
        );

    ctx.fixedAccumulator += clampedDt;

    LevelData& level =
        ctx.levels[
            static_cast<std::size_t>(
                ctx.currentLevelIndex
            )
        ];

    while (ctx.fixedAccumulator >= FIXED_DT) {
        ctx.fixedAccumulator -= FIXED_DT;
        ctx.satPrevPos = ctx.satPos;
        ctx.simTime += FIXED_DT;

        if (ctx.burstTimer > 0.0f) {
            ctx.burstTimer =
                std::max(
                    0.0f,
                    ctx.burstTimer - FIXED_DT
                );
        }

        if (ctx.burstCooldown > 0.0f) {
            ctx.burstCooldown =
                std::max(
                    0.0f,
                    ctx.burstCooldown - FIXED_DT
                );
        }

        Body moonBody{};
        const Body* moonPtr = nullptr;

        if (level.moon.enabled) {
            moonBody =
                computeMoonBody(
                    level.moon,
                    ctx.simTime
                );

            moonPtr = &moonBody;
        }

        updateAsteroids(
            level,
            ctx.simTime
        );

        stepSatellite(
            ctx.satPos,
            ctx.satVel,
            level.planet,
            moonPtr,
            FIXED_DT
        );

        for (TrailPoint& point :
             ctx.trailPoints) {
            point.age += FIXED_DT;
        }

        ctx.trailSampleTimer += FIXED_DT;

        if (ctx.trailSampleTimer >=
            TRAIL_SAMPLE_INTERVAL) {

            ctx.trailSampleTimer -=
                TRAIL_SAMPLE_INTERVAL;

            ctx.trailPoints.push_back({
                ctx.satPos,
                0.0f
            });

            while (ctx.trailPoints.size() >
                   MAX_TRAIL_POINTS) {

                ctx.trailPoints.erase(
                    ctx.trailPoints.begin()
                );
            }
        }

        if (spheresCollide(
                ctx.satPos,
                level.planet.pos,
                level.planet.radius +
                ctx.satRadius)) {

            triggerCrash(
                ctx,
                "Crashed into planet"
            );

            return;
        }

        if (moonPtr != nullptr &&
            spheresCollide(
                ctx.satPos,
                moonPtr->pos,
                moonPtr->radius +
                ctx.satRadius)) {

            triggerCrash(
                ctx,
                "Crashed into moon"
            );

            return;
        }

        for (const Asteroid& a :
             level.asteroids) {

            if (spheresCollide(
                    ctx.satPos,
                    a.currentPos,
                    a.radius +
                    ctx.satRadius)) {

                triggerCrash(
                    ctx,
                    "Hit an asteroid"
                );

                return;
            }
        }

        if (distanceSq(
                ctx.satPos,
                level.planet.pos
            ) >
            MAX_ORBIT_RADIUS *
            MAX_ORBIT_RADIUS) {

            triggerCrash(
                ctx,
                "Lost in deep space"
            );

            return;
        }

        if (ctx.nextCheckpoint <
            static_cast<int>(
                level.checkpoints.size()
            )) {

            Checkpoint& cp =
                level.checkpoints[
                    static_cast<std::size_t>(
                        ctx.nextCheckpoint
                    )
                ];

            if (crossedCheckpoint(
                    ctx.satPrevPos,
                    ctx.satPos,
                    cp)) {

                cp.passed = true;
                ++ctx.nextCheckpoint;

                if (ctx.nextCheckpoint >=
                    static_cast<int>(
                        level.checkpoints.size()
                    )) {

                    ctx.lastLevelStars =
                        computeStars(
                            ctx.attempts,
                            ctx.fuel,
                            level.maxFuel
                        );

                    ctx.lastLevelScore =
                        computeScore(
                            ctx.attempts,
                            ctx.fuel
                        );

                    if (ctx.currentLevelIndex >= 0 &&
                        ctx.currentLevelIndex <
                        static_cast<int>(
                            ctx.bestScores.size()
                        )) {

                        const std::size_t scoreIdx =
                            static_cast<std::size_t>(
                                ctx.currentLevelIndex
                            );

                        ctx.bestScores[scoreIdx] =
                            std::max(
                                ctx.bestScores[scoreIdx],
                                ctx.lastLevelScore
                            );
                    }

                    ctx.burstTimer = 0.0f;
                    ctx.burstCooldown = 0.0f;

                    if (ctx.currentLevelIndex + 1 <
                        static_cast<int>(
                            ctx.levels.size()
                        )) {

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
    // Quick level select: 1-5
    if (key >= '1' && key <= '5') {

        const int levelIndex =
            key - '1';

        if (levelIndex <
            static_cast<int>(
                ctx.levels.size()
            )) {

            loadLevel(
                ctx,
                levelIndex
            );
        }

        return;
    }

    if (key == 'r' || key == 'R') {

        if (ctx.state == GameState::FLYING ||
            ctx.state == GameState::PAUSED ||
            ctx.state == GameState::CRASHED) {

            ++ctx.attempts;
            resetAttempt(ctx);

        } else if (ctx.state ==
                   GameState::LEVEL_WON) {

            loadLevel(
                ctx,
                ctx.currentLevelIndex
            );

        } else if (ctx.state ==
                   GameState::CAMPAIGN_WON) {

            loadLevel(ctx, 0);

        } else {

            resetAttempt(ctx);
        }

        return;
    }

    if (key == 'p' || key == 'P') {

        if (ctx.state == GameState::FLYING) {

            ctx.state = GameState::PAUSED;
            ctx.fixedAccumulator = 0.0f;

        } else if (ctx.state ==
                   GameState::PAUSED) {

            ctx.state = GameState::FLYING;
            ctx.fixedAccumulator = 0.0f;
        }

        return;
    }

    if (key == ' ') {

        if (ctx.state == GameState::MENU) {

            ctx.state = GameState::AIMING;

        } else if (ctx.state ==
                   GameState::AIMING) {

            launchSatellite(ctx);

        } else if (ctx.state ==
                   GameState::CRASHED) {

            ++ctx.attempts;
            resetAttempt(ctx);

        } else if (ctx.state ==
                   GameState::LEVEL_WON) {

            loadLevel(
                ctx,
                ctx.currentLevelIndex + 1
            );

        } else if (ctx.state ==
                   GameState::CAMPAIGN_WON) {

            loadLevel(ctx, 0);
        }

        return;
    }

    if (ctx.state == GameState::AIMING) {

        if (key == 'w' || key == 'W') {

            ctx.pitchDeg =
                clamp(
                    ctx.pitchDeg +
                    PITCH_STEP_DEG,
                    MIN_PITCH_DEG,
                    MAX_PITCH_DEG
                );

            recomputePreview(ctx);

        } else if (key == 's' ||
                   key == 'S') {

            ctx.pitchDeg =
                clamp(
                    ctx.pitchDeg -
                    PITCH_STEP_DEG,
                    MIN_PITCH_DEG,
                    MAX_PITCH_DEG
                );

            recomputePreview(ctx);
        }

        return;
    }

    if ((key == 't' || key == 'T') &&
        ctx.state == GameState::FLYING) {

        if (ctx.fuel >= BURST_COST &&
            ctx.burstCooldown <= 0.0f) {

            Vec3 dir =
                normalize(ctx.satVel);

            if (lengthSq(dir) < 1e-8f) {
                dir =
                    aimDirection(
                        ctx.yawDeg,
                        ctx.pitchDeg
                    );
            }

            ctx.satVel +=
                dir * BURST_DELTA_V;

            ctx.fuel =
                std::max(
                    0.0f,
                    ctx.fuel - BURST_COST
                );

            ctx.burstTimer =
                BURST_FLARE_SEC;

            ctx.burstCooldown =
                BURST_COOLDOWN_SEC;
        }
    }
}

void handleSpecialKey(
    GameContext& ctx,
    int key)
{
    if (ctx.state != GameState::AIMING) {
        return;
    }

    if (key == GLUT_KEY_LEFT) {

        ctx.yawDeg =
            wrapAngleDeg(
                ctx.yawDeg -
                YAW_STEP_DEG
            );

        recomputePreview(ctx);

    } else if (key == GLUT_KEY_RIGHT) {

        ctx.yawDeg =
            wrapAngleDeg(
                ctx.yawDeg +
                YAW_STEP_DEG
            );

        recomputePreview(ctx);

    } else if (key == GLUT_KEY_UP) {

        ctx.power =
            clamp(
                ctx.power + POWER_STEP,
                0.0f,
                1.0f
            );

        recomputePreview(ctx);

    } else if (key == GLUT_KEY_DOWN) {

        ctx.power =
            clamp(
                ctx.power - POWER_STEP,
                0.0f,
                1.0f
            );

        recomputePreview(ctx);
    }
}
