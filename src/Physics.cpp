#include "Physics.h"
#include <cmath>

// Owner: Member 1 (Tech Lead — Physics & Core Engine)

namespace {
constexpr float GRAVITY_G = 320.0f;
constexpr float MAX_ORBIT_RADIUS = 60.0f;

constexpr int PREVIEW_STEPS = 220;
constexpr int PREVIEW_SAMPLE_STRIDE = 5;

// Newton's law a = G*M / r^2 toward the body. `toBody / r` is the unit direction, hence r^3.
// r never reaches 0: the satellite crashes on the surface first.
Vec3 gravityToward(const Body& body, const Vec3& pos) {
    const Vec3 toBody = body.pos - pos;
    const float r = length(toBody);
    return toBody * (GRAVITY_G * body.mass / (r * r * r));
}

bool touchesSatellite(const Vec3& satPos, const Vec3& bodyPos, float bodyRadius) {
    return distance(satPos, bodyPos) <= bodyRadius + SATELLITE_RADIUS;
}
} // namespace

Body computeMoonBody(const MoonConfig& moon, float time) {
    const float angle = moon.initialAngle + time * moon.orbitSpeed;
    const float inclination = moon.inclinationDeg * DEG_TO_RAD;
    const Vec3 pos{
        moon.orbitRadius * std::cos(angle),
        moon.orbitRadius * std::sin(angle) * std::sin(inclination),
        moon.orbitRadius * std::sin(angle) * std::cos(inclination)
    };
    return {pos, moon.radius, moon.mass};
}

Vec3 computeAsteroidPos(const Asteroid& asteroid, float time) {
    const float angle = asteroid.initialAngle + time * asteroid.orbitSpeed;
    return {
        asteroid.orbitRadius * std::cos(angle),
        asteroid.yOffset,
        asteroid.orbitRadius * std::sin(angle)
    };
}

void stepSatellite(const LevelData& level, Vec3& pos, Vec3& vel, float time) {
    constexpr float HALF_DT = FIXED_DT * 0.5f;

    // Leapfrog (drift-kick-drift): sampling gravity at the middle of the step makes the method
    // second-order, so orbits keep their energy far better than with Euler at the same cost.
    pos += vel * HALF_DT;
    Vec3 accel = gravityToward(level.planet, pos);
    for (const MoonConfig& moon : level.moons) {
        accel += gravityToward(computeMoonBody(moon, time + HALF_DT), pos);
    }
    vel += accel * FIXED_DT;
    pos += vel * HALF_DT;
}

const char* findCrashReason(const LevelData& level, const Vec3& pos, float time) {
    if (touchesSatellite(pos, level.planet.pos, level.planet.radius)) {
        return "Crashed into planet";
    }
    for (const MoonConfig& moon : level.moons) {
        if (touchesSatellite(pos, computeMoonBody(moon, time).pos, moon.radius)) {
            return "Crashed into moon";
        }
    }
    for (const Asteroid& asteroid : level.asteroids) {
        if (touchesSatellite(pos, computeAsteroidPos(asteroid, time), asteroid.radius)) {
            return "Hit an asteroid";
        }
    }
    if (distance(pos, level.planet.pos) > MAX_ORBIT_RADIUS) {
        return "Lost in deep space";
    }
    return nullptr;
}

std::vector<Vec3> predictTrajectory(const LevelData& level, const Vec3& launchVelocity) {
    std::vector<Vec3> path;
    Vec3 pos = level.launchPos;
    Vec3 vel = launchVelocity;

    for (int step = 1; step <= PREVIEW_STEPS; ++step) {
        stepSatellite(level, pos, vel, static_cast<float>(step - 1) * FIXED_DT);
        if (findCrashReason(level, pos, static_cast<float>(step) * FIXED_DT) != nullptr) {
            break;
        }
        if (step % PREVIEW_SAMPLE_STRIDE == 0) {
            path.push_back(pos);
        }
    }
    return path;
}
