#pragma once

#include "Math3D.h"
#include <vector>

// Owner: Member 2 (Gameplay, Controls & Level Designer)
// Data contracts for celestial bodies, checkpoints, hazards, and levels 1-5.

struct Body {
    Vec3 pos{0.0f, 0.0f, 0.0f};
    float radius = 2.5f;
    float mass = 1.0f;
};

struct MoonConfig {
    bool enabled = false;
    float orbitRadius = 12.0f;
    float orbitSpeed = 0.6f;
    float initialAngle = 0.0f;
    float inclinationDeg = 0.0f;
    float radius = 0.8f;
    float mass = 0.15f;
};

struct Checkpoint {
    Vec3 pos{0.0f, 0.0f, 0.0f};
    Vec3 normal{0.0f, 0.0f, 1.0f};
    float radius = 1.4f;
    float tubeRadius = 0.14f;
    bool passed = false;
};

struct Asteroid {
    float orbitRadius = 9.0f;
    float orbitSpeed = 0.4f;
    float initialAngle = 0.0f;
    float yOffset = 0.0f;
    float radius = 0.45f;
    Vec3 currentPos{0.0f, 0.0f, 0.0f};
};

struct LevelData {
    int id = 1;
    const char* name = "Level 1";
    Body planet{};
    MoonConfig moon{};
    Vec3 launchPos{6.0f, 0.0f, 0.0f};
    float maxFuel = 100.0f;
    float minSpeed = 3.0f;
    float maxSpeed = 14.0f;
    std::vector<Checkpoint> checkpoints;
    std::vector<Asteroid> asteroids;
};

std::vector<LevelData> createLevels();
