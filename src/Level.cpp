#include "Level.h"
#include <cmath>

// Owner: Member 2 (Gameplay, Controls & Level Designer)

namespace {
constexpr float PI_F = 3.14159265358979323846f;

float degToRad(float deg) {
    return deg * PI_F / 180.0f;
}

Checkpoint makeCheckpoint(float x, float y, float z,
                          float nx, float ny, float nz,
                          float radius = 1.4f) {
    return {
        {x, y, z},
        normalize({nx, ny, nz}),
        radius,
        0.14f,
        false
    };
}

Asteroid makeAsteroid(float orbitRadius, float orbitSpeed, float initialAngleDeg, float yOffset, float radius = 0.45f) {
    Asteroid a;
    a.orbitRadius = orbitRadius;
    a.orbitSpeed = orbitSpeed;
    a.initialAngle = degToRad(initialAngleDeg);
    a.yOffset = yOffset;
    a.radius = radius;
    return a;
}

MoonConfig makeMoon(float orbitRadius, float orbitSpeed, float initialAngleDeg,
                    float inclinationDeg, float radius = 0.8f, float mass = 0.18f) {
    MoonConfig m;
    m.enabled = true;
    m.orbitRadius = orbitRadius;
    m.orbitSpeed = orbitSpeed;
    m.initialAngle = degToRad(initialAngleDeg);
    m.inclinationDeg = inclinationDeg;
    m.radius = radius;
    m.mass = mass;
    return m;
}
} // namespace

std::vector<LevelData> createLevels() {
    std::vector<LevelData> levels;

    // Level 1: Equatorial Orbit — learn yaw aiming & launch power
    {
        LevelData lvl;
        lvl.id = 1;
        lvl.name = "Equatorial Orbit";
        lvl.planet = {{0.0f, 0.0f, 0.0f}, 2.5f, 1.0f};
        lvl.launchPos = {6.0f, 0.0f, 0.0f};
        lvl.maxFuel = 100.0f;
        lvl.minSpeed = 3.0f;
        lvl.maxSpeed = 14.0f;
        lvl.checkpoints = {
            makeCheckpoint(0.0f, 0.0f, -6.3f, 1.0f, 0.0f, 0.0f),
            makeCheckpoint(-6.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f),
            makeCheckpoint(0.0f, 0.0f, 6.5f, -1.0f, 0.0f, 0.0f)
        };
        levels.push_back(lvl);
    }

    // Level 2: Debris Field — tighter fuel & 3 slow equatorial asteroids
    {
        LevelData lvl;
        lvl.id = 2;
        lvl.name = "Debris Field";
        lvl.planet = {{0.0f, 0.0f, 0.0f}, 2.8f, 1.35f};
        lvl.launchPos = {6.5f, 0.0f, 0.0f};
        lvl.maxFuel = 90.0f;
        lvl.minSpeed = 3.5f;
        lvl.maxSpeed = 15.0f;
        lvl.checkpoints = {
            makeCheckpoint(0.0f, 0.0f, -6.8f, 1.0f, 0.0f, 0.0f),
            makeCheckpoint(-7.3f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f),
            makeCheckpoint(0.0f, 0.0f, 7.6f, -1.0f, 0.0f, 0.0f)
        };
        lvl.asteroids = {
            makeAsteroid(8.4f, 0.35f, 35.0f, 0.0f),
            makeAsteroid(9.2f, -0.28f, 155.0f, 0.0f),
            makeAsteroid(10.0f, 0.24f, 265.0f, 0.0f)
        };
        levels.push_back(lvl);
    }

    // Level 3: Lunar Inclination — 3D inclined rings (+pitch), equatorial moon, 2 asteroids
    {
        LevelData lvl;
        lvl.id = 3;
        lvl.name = "Lunar Inclination";
        lvl.planet = {{0.0f, 0.0f, 0.0f}, 2.5f, 1.1f};
        lvl.moon = makeMoon(11.5f, 0.38f, 120.0f, 0.0f, 0.8f, 0.18f);
        lvl.launchPos = {6.2f, 0.0f, 0.0f};
        lvl.maxFuel = 85.0f;
        lvl.minSpeed = 3.5f;
        lvl.maxSpeed = 15.0f;
        lvl.checkpoints = {
            makeCheckpoint(0.0f, 2.4f, -6.0f, 1.0f, 0.0f, 0.0f),
            makeCheckpoint(-6.8f, 0.0f, 0.0f, 0.0f, 0.375f, -0.927f),
            makeCheckpoint(0.0f, -2.5f, 6.2f, -1.0f, 0.0f, 0.0f)
        };
        lvl.asteroids = {
            makeAsteroid(8.8f, 0.40f, 60.0f, 1.2f),
            makeAsteroid(10.2f, -0.32f, 210.0f, -1.2f)
        };
        levels.push_back(lvl);
    }

    // Level 4: Asteroid Belt — wide 3D rings (-pitch), tilted moon, 5 crossing asteroids
    {
        LevelData lvl;
        lvl.id = 4;
        lvl.name = "Asteroid Belt";
        lvl.planet = {{0.0f, 0.0f, 0.0f}, 3.0f, 1.5f};
        lvl.moon = makeMoon(12.0f, 0.35f, 160.0f, 25.0f, 0.85f, 0.20f);
        lvl.launchPos = {6.8f, 0.0f, 0.0f};
        lvl.maxFuel = 80.0f;
        lvl.minSpeed = 4.0f;
        lvl.maxSpeed = 16.0f;
        lvl.checkpoints = {
            makeCheckpoint(0.0f, -3.2f, -6.5f, 1.0f, 0.0f, 0.0f),
            makeCheckpoint(-7.5f, 0.0f, 0.0f, 0.0f, -0.438f, -0.899f),
            makeCheckpoint(0.0f, 3.4f, 7.0f, -1.0f, 0.0f, 0.0f)
        };
        lvl.asteroids = {
            makeAsteroid(8.4f, 0.45f, 20.0f, 1.4f),
            makeAsteroid(9.1f, -0.38f, 95.0f, -1.5f),
            makeAsteroid(9.8f, 0.32f, 175.0f, 1.8f),
            makeAsteroid(10.5f, -0.28f, 245.0f, -1.2f),
            makeAsteroid(11.2f, 0.25f, 315.0f, 0.8f)
        };
        levels.push_back(lvl);
    }

    // Level 5: Slingshot Mastery — tricky 3D rings, fast tilted moon, 7 dense asteroids
    {
        LevelData lvl;
        lvl.id = 5;
        lvl.name = "Slingshot Mastery";
        lvl.planet = {{0.0f, 0.0f, 0.0f}, 3.2f, 1.8f};
        lvl.moon = makeMoon(12.5f, 0.48f, 195.0f, 32.0f, 0.9f, 0.25f);
        lvl.launchPos = {7.2f, 0.0f, 0.0f};
        lvl.maxFuel = 75.0f;
        lvl.minSpeed = 4.5f;
        lvl.maxSpeed = 17.5f;
        lvl.checkpoints = {
            makeCheckpoint(0.0f, 3.8f, -6.6f, 1.0f, 0.0f, 0.0f),
            makeCheckpoint(-7.8f, 0.0f, 0.0f, 0.0f, 0.50f, -0.866f),
            makeCheckpoint(0.0f, -4.4f, 7.6f, -1.0f, 0.0f, 0.0f)
        };
        lvl.asteroids = {
            makeAsteroid(8.3f, 0.52f, 15.0f, 1.6f),
            makeAsteroid(8.9f, -0.46f, 70.0f, -1.6f),
            makeAsteroid(9.5f, 0.40f, 125.0f, 2.0f),
            makeAsteroid(10.1f, -0.35f, 180.0f, -2.0f),
            makeAsteroid(10.7f, 0.30f, 235.0f, 1.2f),
            makeAsteroid(11.3f, -0.26f, 290.0f, -1.0f),
            makeAsteroid(11.9f, 0.22f, 340.0f, 0.5f)
        };
        levels.push_back(lvl);
    }

    return levels;
}
