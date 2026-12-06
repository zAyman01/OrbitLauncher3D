#include "Physics.h"
#include <cmath>

// Owner: Member 1 (Tech Lead — Physics & Core Engine)

namespace {
constexpr float PI_F = 3.14159265358979323846f;
constexpr float DEG_TO_RAD = PI_F / 180.0f;

Vec3 bodyGravityAccel(const Vec3& satPos, const Body& body) {
    const float dx = body.pos.x - satPos.x;
    const float dy = body.pos.y - satPos.y;
    const float dz = body.pos.z - satPos.z;

    const float distSq = dx * dx + dy * dy + dz * dz;
    const float dist = std::sqrt(distSq);
    if (dist < 1e-6f) {
        return {0.0f, 0.0f, 0.0f};
    }

    const float accelMag = (GRAVITY_G * body.mass) / (distSq + GRAVITY_SOFTENING_SQ);
    const float invDist = 1.0f / dist;
    return {
        accelMag * dx * invDist,
        accelMag * dy * invDist,
        accelMag * dz * invDist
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
    // TODO (Member 1 - Issue #6): Simulate forward `steps` iterations using stepSatellite()
    // (including predicted moon motion) and return sampled 3D preview points.
    (void)level;
    (void)startPos;
    (void)startVel;
    (void)simTime;
    (void)steps;
    return {};
}
