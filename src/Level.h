#pragma once

#include "Math3D.h"
#include <vector>

// Owner: Member 2 (Gameplay, Controls & Level Designer)
// Data contracts for celestial bodies, checkpoints, hazards, and levels 1-9.
// Orbits use radians and radians per second; fields ending in Deg use degrees.

struct Body {
    Vec3 pos{0.0f, 0.0f, 0.0f};
    float radius = 2.5f;
    float mass = 1.0f;
};

struct MoonConfig {
    float orbitRadius = 12.0f;
    float orbitSpeed = 0.6f;
    float initialAngle = 0.0f;
    float inclinationDeg = 0.0f;
    float radius = 0.8f;
    float mass = 0.15f;
};

struct Checkpoint {
    Vec3 pos{0.0f, 0.0f, 0.0f};
    Vec3 normal{0.0f, 0.0f, 1.0f}; // Unit length: the axis you fly along.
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
};

// Floating pickup that refills some fuel and adds score.
struct FuelCell {
    Vec3 pos;
    bool collected = false;
};

// Which realistic surface the planet is painted with.
enum class PlanetType {
    GOLDEN_DESERT,
    RED_ROCK,
    OCEAN,
    GAS_GIANT,
    LAVA,
    ICE,
    TOXIC,
    ICE_GIANT,
    BLACK_HOLE
};

struct LevelData {
    int id = 1;
    const char* name = "";
    const char* planetName = "";
    const char* briefing = ""; // One-line hint shown in the level menu.
    PlanetType planetType = PlanetType::GOLDEN_DESERT;
    Body planet{};
    Vec3 launchPos{6.0f, 0.0f, 0.0f};
    float maxFuel = 100.0f;
    float minSpeed = 3.0f;
    float maxSpeed = 14.0f;
    std::vector<Checkpoint> checkpoints;
    std::vector<MoonConfig> moons;
    std::vector<Asteroid> asteroids;
    std::vector<FuelCell> fuelCells;
};

std::vector<LevelData> createLevels();
