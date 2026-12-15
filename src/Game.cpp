#include "Game.h"
#include "Menu.h"
#include "Physics.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <string>

// Owner: Member 2 (Gameplay, Controls & Level Designer)

namespace {
constexpr unsigned char KEY_ENTER = 13;
constexpr unsigned char KEY_ESCAPE = 27;

constexpr float MAX_REAL_DT = 0.05f; // Longest frame, in seconds, that the physics catches up on.

constexpr float MAX_PITCH_DEG = 60.0f;
constexpr float AIM_STEP_DEG = 3.0f;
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
constexpr float NO_BURST_YET = -1.0f; // Earlier than any burst whose cooldown could still matter.

constexpr float TRAIL_SAMPLE_INTERVAL = 0.04f;
constexpr float RING_PASS_TOLERANCE = 0.25f;

constexpr float FUEL_CELL_REACH = 0.9f; // Center-to-center pickup distance.
constexpr float FUEL_CELL_REFILL = 5.0f;

constexpr int CLEAR_POINTS = 1000;
constexpr float EDGE_RING_POINTS = 50.0f;
constexpr float CENTER_RING_POINTS = 200.0f;
constexpr int PERFECT_RING_POINTS = 160;
constexpr int FUEL_CELL_POINTS = 150;
constexpr float POINTS_PER_FUEL = 10.0f;
constexpr int RETRY_PENALTY = 100;
constexpr int MIN_WIN_SCORE = 100;
constexpr float MAX_TIME_POINTS = 300.0f; // Loses 20 points for every second of flight.
constexpr float TIME_POINTS_PER_SEC = 20.0f;

LevelData& editableLevel(GameContext& ctx) {
    return ctx.levels[static_cast<std::size_t>(ctx.currentLevelIndex)];
}

Vec3 launchVelocity(const GameContext& ctx) {
    const LevelData& level = currentLevel(ctx);
    const float speed = level.minSpeed + (level.maxSpeed - level.minSpeed) * ctx.power;
    return aimDirection(ctx) * speed;
}

void updatePreview(GameContext& ctx) {
    ctx.previewPoints = predictTrajectory(currentLevel(ctx), launchVelocity(ctx));
}

// Puts the ship, fuel, rings, and fuel cells back to the start, but keeps the aim.
void resetAttempt(GameContext& ctx) {
    LevelData& level = editableLevel(ctx);
    ctx.satPos = level.launchPos;
    ctx.satPrevPos = level.launchPos;
    ctx.satVel = {};
    ctx.fuel = level.maxFuel;
    ctx.nextCheckpoint = 0;
    ctx.simTime = 0.0f;
    ctx.fixedAccumulator = 0.0f;
    ctx.lastBurstTime = NO_BURST_YET;
    ctx.score = {};
    ctx.message.clear();
    ctx.trailPoints.clear();
    for (Checkpoint& ring : level.checkpoints) {
        ring.passed = false;
    }
    for (FuelCell& cell : level.fuelCells) {
        cell.collected = false;
    }
    updatePreview(ctx);
}

// More launch power costs more fuel.
void launchSatellite(GameContext& ctx) {
    ctx.fuel -= LAUNCH_BASE_FUEL + ctx.power * LAUNCH_POWER_FUEL_SCALE;
    ctx.satVel = launchVelocity(ctx);
    ctx.trailPoints.push_back({ctx.satPos, ctx.simTime});
    setState(ctx, GameState::FLYING);
    ctx.pendingSound = GameSound::LAUNCH;
}

// The T key: a short push in the direction of flight.
void fireBurst(GameContext& ctx) {
    const bool coolingDown = ctx.simTime - ctx.lastBurstTime < BURST_COOLDOWN_SEC;
    if (ctx.state != GameState::FLYING || ctx.fuel < BURST_COST || coolingDown) {
        return;
    }
    ctx.satVel += normalize(ctx.satVel) * BURST_DELTA_V;
    ctx.fuel -= BURST_COST;
    ctx.lastBurstTime = ctx.simTime;
    ctx.pendingSound = GameSound::BURST;
}

// Adds a trail point now and then and drops the oldest once it has faded.
void recordTrail(GameContext& ctx) {
    std::vector<TrailPoint>& trail = ctx.trailPoints;
    if (ctx.simTime - trail.back().createdAt >= TRAIL_SAMPLE_INTERVAL) {
        trail.push_back({ctx.satPos, ctx.simTime});
    }
    if (ctx.simTime - trail.front().createdAt > TRAIL_LIFETIME) {
        trail.erase(trail.begin());
    }
}

void showMessage(GameContext& ctx, const std::string& message) {
    ctx.message = message;
    ctx.messageTime = ctx.simTime;
}

// Returns how far from the ring's center the satellite crossed its plane this step, or a negative
// number if it did not cross. Testing the whole segment flown stops a fast satellite skipping it.
float ringCrossingDistance(const Vec3& prevPos, const Vec3& currPos, const Checkpoint& ring) {
    const float prevSide = dot(prevPos - ring.pos, ring.normal);
    const float currSide = dot(currPos - ring.pos, ring.normal);
    if ((prevSide > 0.0f) == (currSide > 0.0f)) {
        return -1.0f;
    }
    const Vec3 hitPos = mix(prevPos, currPos, prevSide / (prevSide - currSide));
    return distance(hitPos, ring.pos);
}

void collectFuelCells(GameContext& ctx) {
    LevelData& level = editableLevel(ctx);
    for (FuelCell& cell : level.fuelCells) {
        if (!cell.collected && distance(ctx.satPos, cell.pos) <= FUEL_CELL_REACH) {
            cell.collected = true;
            ctx.fuel = std::min(level.maxFuel, ctx.fuel + FUEL_CELL_REFILL);
            ctx.score.cells += FUEL_CELL_POINTS;
            showMessage(ctx, "Fuel cell +" + std::to_string(FUEL_CELL_POINTS));
            ctx.pendingSound = GameSound::FUEL_CELL;
        }
    }
}

// Few attempts and plenty of spare fuel earn more stars.
int computeStars(int attempts, float fuelRatio) {
    if (attempts <= 2 && fuelRatio >= 0.35f) {
        return 3;
    }
    if (attempts <= 5 && fuelRatio >= 0.15f) {
        return 2;
    }
    return 1;
}

// Adds the end-of-level points and updates the level's record.
void winLevel(GameContext& ctx) {
    ctx.earnedStars = computeStars(ctx.attempts, ctx.fuel / currentLevel(ctx).maxFuel);
    ctx.score.clear = CLEAR_POINTS;
    ctx.score.fuel = static_cast<int>(std::lround(ctx.fuel * POINTS_PER_FUEL));
    ctx.score.time = static_cast<int>(std::max(0.0f, MAX_TIME_POINTS - ctx.simTime * TIME_POINTS_PER_SEC));
    ctx.score.retries = -RETRY_PENALTY * (ctx.attempts - 1);

    LevelRecord& record = ctx.records[static_cast<std::size_t>(ctx.currentLevelIndex)];
    const int finalScore = std::max(MIN_WIN_SCORE, ctx.score.total());
    ctx.isNewRecord = finalScore > record.bestScore;
    ctx.recordsChanged = ctx.isNewRecord || ctx.earnedStars > record.stars;
    record.bestScore = std::max(record.bestScore, finalScore);
    record.stars = std::max(record.stars, ctx.earnedStars);

    const bool isLastLevel = ctx.currentLevelIndex + 1 == LEVEL_COUNT;
    setState(ctx, isLastLevel ? GameState::CAMPAIGN_WON : GameState::LEVEL_WON);
    ctx.pendingSound = GameSound::WIN;
}

// Scores a ring: full points through the center, fewer toward the edge.
void passRing(GameContext& ctx, Checkpoint& ring, float missDistance) {
    const float offCenter = std::min(1.0f, missDistance / ring.radius);
    const int points = static_cast<int>(std::lround(mix(CENTER_RING_POINTS, EDGE_RING_POINTS, offCenter)));
    ring.passed = true;
    ++ctx.nextCheckpoint;
    ctx.score.rings += points;
    const bool isPerfect = points >= PERFECT_RING_POINTS;
    showMessage(ctx, (isPerfect ? "Perfect ring +" : "Ring +") + std::to_string(points));
    ctx.pendingSound = isPerfect ? GameSound::PERFECT_RING : GameSound::RING;
}

// Advances the flight by one FIXED_DT; may change the state to crashed or won.
void stepFlight(GameContext& ctx) {
    LevelData& level = editableLevel(ctx);

    ctx.satPrevPos = ctx.satPos;
    stepSatellite(level, ctx.satPos, ctx.satVel, ctx.simTime);
    ctx.simTime += FIXED_DT;
    recordTrail(ctx);

    if (const char* reason = findCrashReason(level, ctx.satPos, ctx.simTime)) {
        ctx.crashReason = reason;
        setState(ctx, GameState::CRASHED);
        ctx.pendingSound = GameSound::CRASH;
        return;
    }

    collectFuelCells(ctx);

    Checkpoint& ring = level.checkpoints[static_cast<std::size_t>(ctx.nextCheckpoint)];
    const float missDistance = ringCrossingDistance(ctx.satPrevPos, ctx.satPos, ring);
    if (missDistance >= 0.0f && missDistance <= ring.radius + RING_PASS_TOLERANCE) {
        passRing(ctx, ring, missDistance);
        if (ctx.nextCheckpoint == static_cast<int>(level.checkpoints.size())) {
            winLevel(ctx);
        }
    }
}

void togglePause(GameContext& ctx) {
    if (ctx.state == GameState::FLYING) {
        setState(ctx, GameState::PAUSED);
    } else if (ctx.state == GameState::PAUSED) {
        setState(ctx, GameState::FLYING);
    }
}

// Changes the aim within its limits and refreshes the dotted preview.
void adjustAim(GameContext& ctx, float yawDelta, float pitchDelta, float powerDelta) {
    if (ctx.state != GameState::AIMING) {
        return;
    }
    ctx.yawDeg = wrapDegrees(ctx.yawDeg + yawDelta);
    ctx.pitchDeg = std::clamp(ctx.pitchDeg + pitchDelta, -MAX_PITCH_DEG, MAX_PITCH_DEG);
    ctx.power = std::clamp(ctx.power + powerDelta, 0.0f, 1.0f);
    updatePreview(ctx);
}
} // namespace

int Score::total() const {
    return rings + cells + clear + fuel + time + retries;
}

const LevelData& currentLevel(const GameContext& ctx) {
    return ctx.levels[static_cast<std::size_t>(ctx.currentLevelIndex)];
}

Vec3 aimDirection(const GameContext& ctx) {
    const float yaw = ctx.yawDeg * DEG_TO_RAD;
    const float pitch = ctx.pitchDeg * DEG_TO_RAD;
    return {
        std::cos(pitch) * std::cos(yaw),
        std::sin(pitch),
        std::cos(pitch) * std::sin(yaw)
    };
}

bool isLevelUnlocked(const GameContext& ctx, int levelIndex) {
    return levelIndex == 0 || ctx.records[static_cast<std::size_t>(levelIndex - 1)].bestScore > 0;
}

int totalStars(const GameContext& ctx) {
    int total = 0;
    for (const LevelRecord& record : ctx.records) {
        total += record.stars;
    }
    return total;
}

int totalBestScore(const GameContext& ctx) {
    int total = 0;
    for (const LevelRecord& record : ctx.records) {
        total += record.bestScore;
    }
    return total;
}

bool isSceneryOnly(const GameContext& ctx) {
    return ctx.state == GameState::MENU || ctx.state == GameState::LEVEL_SELECT ||
           ctx.state == GameState::HELP;
}

bool isBurstFiring(const GameContext& ctx) {
    const bool inFlight = ctx.state == GameState::FLYING || ctx.state == GameState::PAUSED;
    return inFlight && ctx.simTime - ctx.lastBurstTime < BURST_FLARE_SEC;
}

Vec3 drawnSatellitePos(const GameContext& ctx) {
    return mix(ctx.satPrevPos, ctx.satPos, ctx.fixedAccumulator / FIXED_DT);
}

float drawnTime(const GameContext& ctx) {
    // Menus have no flight clock, so moons and asteroids orbit on real time there.
    return isSceneryOnly(ctx) ? ctx.stateTime : ctx.simTime - FIXED_DT + ctx.fixedAccumulator;
}

void initGame(GameContext& ctx) {
    ctx.levels = createLevels();
    prepareLevel(ctx, 0);
}

void setState(GameContext& ctx, GameState state) {
    ctx.state = state;
    ctx.stateTime = 0.0f;
    ctx.menuIndex = 0;
}

void prepareLevel(GameContext& ctx, int levelIndex) {
    ctx.currentLevelIndex = levelIndex;
    ctx.attempts = 1;
    ctx.yawDeg = DEFAULT_YAW_DEG;
    ctx.pitchDeg = DEFAULT_PITCH_DEG;
    ctx.power = DEFAULT_POWER;
    resetAttempt(ctx);
}

void loadLevel(GameContext& ctx, int levelIndex) {
    prepareLevel(ctx, levelIndex);
    setState(ctx, GameState::AIMING);
}

// Retrying mid-flight or after a crash costs an attempt and keeps the aim; replaying a won level
// starts it fresh.
void retryLevel(GameContext& ctx) {
    if (ctx.state == GameState::LEVEL_WON || ctx.state == GameState::CAMPAIGN_WON) {
        loadLevel(ctx, ctx.currentLevelIndex);
    } else if (ctx.state == GameState::FLYING || ctx.state == GameState::PAUSED ||
               ctx.state == GameState::CRASHED) {
        ++ctx.attempts;
        resetAttempt(ctx);
        setState(ctx, GameState::AIMING);
    }
}

void updateGame(GameContext& ctx, float realDt) {
    ctx.stateTime += realDt;
    if (ctx.state != GameState::FLYING) {
        return;
    }
    // Capping a long frame (window drag, stall) stops the loop from chasing lost time forever.
    ctx.fixedAccumulator += std::min(realDt, MAX_REAL_DT);
    while (ctx.fixedAccumulator >= FIXED_DT && ctx.state == GameState::FLYING) {
        ctx.fixedAccumulator -= FIXED_DT;
        stepFlight(ctx);
    }
    // A crash or win can leave whole steps unspent; drop them so drawing never overshoots.
    ctx.fixedAccumulator = std::min(ctx.fixedAccumulator, FIXED_DT);
}

void handleKeyDown(GameContext& ctx, unsigned char key) {
    if (key >= '1' && key < '1' + LEVEL_COUNT) {
        loadLevel(ctx, key - '1');
        return;
    }
    switch (std::tolower(key)) {
    case 'r':
        retryLevel(ctx);
        break;
    case 'p':
        togglePause(ctx);
        break;
    case ' ':
    case KEY_ENTER:
        if (ctx.state == GameState::AIMING) {
            launchSatellite(ctx);
        } else {
            activateMenuItem(ctx);
        }
        break;
    case KEY_ESCAPE:
        goBack(ctx);
        break;
    case 'w':
        adjustAim(ctx, 0.0f, AIM_STEP_DEG, 0.0f);
        break;
    case 's':
        adjustAim(ctx, 0.0f, -AIM_STEP_DEG, 0.0f);
        break;
    case 't':
        fireBurst(ctx);
        break;
    default:
        break;
    }
}

void handleSpecialKey(GameContext& ctx, int key) {
    if (ctx.state != GameState::AIMING) {
        if (key == GLUT_KEY_UP) {
            selectMenuItem(ctx, ctx.menuIndex - 1);
        } else if (key == GLUT_KEY_DOWN) {
            selectMenuItem(ctx, ctx.menuIndex + 1);
        }
        return;
    }
    switch (key) {
    case GLUT_KEY_LEFT:
        adjustAim(ctx, -AIM_STEP_DEG, 0.0f, 0.0f);
        break;
    case GLUT_KEY_RIGHT:
        adjustAim(ctx, AIM_STEP_DEG, 0.0f, 0.0f);
        break;
    case GLUT_KEY_UP:
        adjustAim(ctx, 0.0f, 0.0f, POWER_STEP);
        break;
    case GLUT_KEY_DOWN:
        adjustAim(ctx, 0.0f, 0.0f, -POWER_STEP);
        break;
    default:
        break;
    }
}
