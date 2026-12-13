#include "Physics.h"
#include <cmath>
#include <cstddef>

// Owner: Member 1 (Tech Lead — Physics & Core Engine)

namespace {
constexpr float PI_F = 3.14159265358979323846f;
constexpr float DEG_TO_RAD = PI_F / 180.0f;
constexpr int PREVIEW_SAMPLE_STRIDE = 5;
constexpr float SATELLITE_COLLISION_RADIUS = 0.32f;
constexpr float MAX_PREVIEW_RADIUS = 60.0f;

bool hitsBody(const Vec3& satPos, const Body& body, float satRadius) {
    const float combinedRadius = body.radius + satRadius;
    return distanceSq(satPos, body.pos) <= combinedRadius * combinedRadius;
}

bool shouldStopPreview(const Vec3& satPos, const Body& planet, const Body* moonOpt) {
    if (hitsBody(satPos, planet, SATELLITE_COLLISION_RADIUS)) {
        return true;
    }
    if (moonOpt != nullptr && hitsBody(satPos, *moonOpt, SATELLITE_COLLISION_RADIUS)) {
        return true;
    }
    return distanceSq(satPos, planet.pos) > MAX_PREVIEW_RADIUS * MAX_PREVIEW_RADIUS;
}

Vec3 bodyGravityAccel(const Vec3& satPos, const Body& body) {
    const float dx = body.pos.x - satPos.x;
    const float dy = body.pos.y - satPos.y;
    const float dz = body.pos.z - satPos.z;

    const float distSq = dx * dx + dy * dy + dz * dz;
    if (distSq < 1e-12f) {
        return {0.0f, 0.0f, 0.0f};
    }

    const float dist = std::sqrt(distSq);
    const float accelMag = (GRAVITY_G * body.mass) / (distSq + GRAVITY_SOFTENING_SQ);
    const float scale = accelMag / dist;
    return {
        dx * scale,
        dy * scale,
        dz * scale
    };
}
} // namespace

Body computeMoonBody(const MoonConfig& moon, float simTime) {
    const float angle = moon.initialAngle + simTime * moon.orbitSpeed;
    const float incRad = moon.inclinationDeg * DEG_TO_RAD;

    const float cosA = std::cos(angle);
    const float sinA = std::sin(angle);

    const Vec3 moonPos{
        moon.orbitRadius * cosA,
        moon.orbitRadius * sinA * std::sin(incRad),
        moon.orbitRadius * sinA * std::cos(incRad)
    };
    return Body{moonPos, moon.radius, moon.mass};
}

Vec3 computeGravityAccel(const Vec3& satPos, const Body& planet, const Body* moonOpt) {
    Vec3 accel = bodyGravityAccel(satPos, planet);
    if (moonOpt != nullptr) {
        accel += bodyGravityAccel(satPos, *moonOpt);
    }
    return accel;
}

void stepSatellite(Vec3& pos, Vec3& vel, const Body& planet, const Body* moonOpt, float dt) {
    const Vec3 accel = computeGravityAccel(pos, planet, moonOpt);
    // Semi-Implicit Euler: update velocity first, then advance position.
    vel += accel * dt;
    pos += vel * dt;
}

std::vector<Vec3> predictTrajectory(const LevelData& level,
                                    const Vec3& startPos,
                                    const Vec3& startVel,
                                    float simTime,
                                    int steps) {
    if (steps <= 0) {
        return {};
    }

    std::vector<Vec3> preview;
    preview.reserve(static_cast<std::size_t>(steps / PREVIEW_SAMPLE_STRIDE));

    Vec3 pos = startPos;
    Vec3 vel = startVel;
    float virtualTime = simTime;

    for (int step = 1; step <= steps; ++step) {
        // Advance time before moon lookup to match updateGame() sub-step ordering.
        virtualTime += FIXED_DT;

        Body moonBody{};
        const Body* moonPtr = nullptr;
        if (level.moon.enabled) {
            moonBody = computeMoonBody(level.moon, virtualTime);
            moonPtr = &moonBody;
        }

        stepSatellite(pos, vel, level.planet, moonPtr, FIXED_DT);

        if (shouldStopPreview(pos, level.planet, moonPtr)) {
            break;
        }

        if (step % PREVIEW_SAMPLE_STRIDE == 0) {
            preview.push_back(pos);
        }
    }

    return preview;
}
