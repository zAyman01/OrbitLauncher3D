#include "Level.h"

// Owner: Member 2 (Gameplay, Controls & Level Designer)

namespace {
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

Asteroid makeAsteroid(float orbitRadius, float orbitSpeed, float initialAngleDeg, float yOffset,
                      float radius = 0.45f) {
    Asteroid asteroid;
    asteroid.orbitRadius = orbitRadius;
    asteroid.orbitSpeed = orbitSpeed;
    asteroid.initialAngle = initialAngleDeg * DEG_TO_RAD;
    asteroid.yOffset = yOffset;
    asteroid.radius = radius;
    return asteroid;
}

MoonConfig makeMoon(float orbitRadius, float orbitSpeed, float initialAngleDeg,
                    float inclinationDeg, float radius = 0.8f, float mass = 0.18f) {
    MoonConfig moon;
    moon.orbitRadius = orbitRadius;
    moon.orbitSpeed = orbitSpeed;
    moon.initialAngle = initialAngleDeg * DEG_TO_RAD;
    moon.inclinationDeg = inclinationDeg;
    moon.radius = radius;
    moon.mass = mass;
    return moon;
}
} // namespace

std::vector<LevelData> createLevels() {
    std::vector<LevelData> levels;

    // Level 1: Equatorial Orbit — learn yaw aiming & launch power
    {
        LevelData level;
        level.id = 1;
        level.name = "Equatorial orbit";
        level.planetName = "Aurum";
        level.briefing = "Circle the planet through three flat rings.";
        level.planetType = PlanetType::GOLDEN_DESERT;
        level.fuelCells = {{{3.9f, 0.0f, -3.3f}}, {{-3.9f, 0.0f, -3.2f}}};
        level.planet = {{0.0f, 0.0f, 0.0f}, 2.5f, 1.0f};
        level.launchPos = {6.0f, 0.0f, 0.0f};
        level.maxFuel = 100.0f;
        level.minSpeed = 3.0f;
        level.maxSpeed = 14.0f;
        level.checkpoints = {
            makeCheckpoint(0.0f, 0.0f, -6.3f, 1.0f, 0.0f, 0.0f),
            makeCheckpoint(-6.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f),
            makeCheckpoint(0.0f, 0.0f, 6.5f, -1.0f, 0.0f, 0.0f)
        };
        levels.push_back(level);
    }

    // Level 2: Debris Field — tighter fuel & 3 slow equatorial asteroids
    {
        LevelData level;
        level.id = 2;
        level.name = "Debris field";
        level.planetName = "Rubra";
        level.briefing = "Heavier planet, less fuel, and three drifting rocks.";
        level.planetType = PlanetType::RED_ROCK;
        level.fuelCells = {{{4.3f, 0.0f, -3.9f}}, {{-5.2f, 0.0f, -4.0f}}};
        level.planet = {{0.0f, 0.0f, 0.0f}, 2.8f, 1.35f};
        level.launchPos = {6.5f, 0.0f, 0.0f};
        level.maxFuel = 90.0f;
        level.minSpeed = 3.5f;
        level.maxSpeed = 15.0f;
        level.checkpoints = {
            makeCheckpoint(0.0f, 0.0f, -6.8f, 1.0f, 0.0f, 0.0f),
            makeCheckpoint(-7.3f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f),
            makeCheckpoint(0.0f, 0.0f, 7.6f, -1.0f, 0.0f, 0.0f)
        };
        level.asteroids = {
            makeAsteroid(8.4f, 0.35f, 35.0f, 0.0f),
            makeAsteroid(9.2f, -0.28f, 155.0f, 0.0f),
            makeAsteroid(10.0f, 0.24f, 265.0f, 0.0f)
        };
        levels.push_back(level);
    }

    // Level 3: Lunar Inclination — 3D inclined rings (+pitch), equatorial moon, 2 asteroids
    {
        LevelData level;
        level.id = 3;
        level.name = "Lunar inclination";
        level.planetName = "Thalassa";
        level.briefing = "The rings are tilted. Use pitch, and mind the moon.";
        level.planetType = PlanetType::OCEAN;
        level.fuelCells = {{{4.0f, 1.4f, -3.6f}}, {{-5.3f, 1.5f, -3.7f}}};
        level.planet = {{0.0f, 0.0f, 0.0f}, 2.5f, 1.1f};
        level.moons = {makeMoon(11.5f, 0.38f, 120.0f, 0.0f, 0.8f, 0.18f)};
        level.launchPos = {6.2f, 0.0f, 0.0f};
        level.maxFuel = 85.0f;
        level.minSpeed = 3.5f;
        level.maxSpeed = 15.0f;
        level.checkpoints = {
            makeCheckpoint(0.0f, 2.4f, -6.0f, 1.0f, 0.0f, 0.0f),
            makeCheckpoint(-6.8f, 0.0f, 0.0f, 0.0f, 0.375f, -0.927f),
            makeCheckpoint(0.0f, -2.5f, 6.2f, -1.0f, 0.0f, 0.0f)
        };
        level.asteroids = {
            makeAsteroid(8.8f, 0.40f, 60.0f, 1.2f),
            makeAsteroid(10.2f, -0.32f, 210.0f, -1.2f)
        };
        levels.push_back(level);
    }

    // Level 4: Asteroid Belt — wide 3D rings (-pitch), tilted moon, 5 crossing asteroids
    {
        LevelData level;
        level.id = 4;
        level.name = "Asteroid belt";
        level.planetName = "Jovara";
        level.briefing = "Steep rings around a giant, behind five crossing rocks.";
        level.planetType = PlanetType::GAS_GIANT;
        level.fuelCells = {{{-4.2f, -2.3f, -3.6f}}, {{-3.9f, 2.9f, 4.0f}}};
        level.planet = {{0.0f, 0.0f, 0.0f}, 3.0f, 1.5f};
        level.moons = {makeMoon(12.0f, 0.35f, 160.0f, 25.0f, 0.85f, 0.20f)};
        level.launchPos = {6.8f, 0.0f, 0.0f};
        level.maxFuel = 80.0f;
        level.minSpeed = 4.0f;
        level.maxSpeed = 16.0f;
        level.checkpoints = {
            makeCheckpoint(0.0f, -3.2f, -6.5f, 1.0f, 0.0f, 0.0f),
            makeCheckpoint(-7.5f, 0.0f, 0.0f, 0.0f, -0.438f, -0.899f),
            makeCheckpoint(0.0f, 3.4f, 7.0f, -1.0f, 0.0f, 0.0f)
        };
        level.asteroids = {
            makeAsteroid(8.4f, 0.45f, 20.0f, 1.4f),
            makeAsteroid(9.1f, -0.38f, 95.0f, -1.5f),
            makeAsteroid(9.8f, 0.32f, 175.0f, 1.8f),
            makeAsteroid(10.5f, -0.28f, 245.0f, -1.2f),
            makeAsteroid(11.2f, 0.25f, 315.0f, 0.8f)
        };
        levels.push_back(level);
    }

    // Level 5: Slingshot Mastery — tricky 3D rings, fast tilted moon, 7 dense asteroids
    {
        LevelData level;
        level.id = 5;
        level.name = "Slingshot mastery";
        level.planetName = "Ignis";
        level.briefing = "Strong gravity, a fast moon, and seven rocks.";
        level.planetType = PlanetType::LAVA;
        level.fuelCells = {{{-5.4f, 2.9f, -3.2f}}, {{-6.0f, -3.1f, 6.1f}}};
        level.planet = {{0.0f, 0.0f, 0.0f}, 3.2f, 1.8f};
        level.moons = {makeMoon(12.5f, 0.48f, 195.0f, 32.0f, 0.9f, 0.25f)};
        level.launchPos = {7.2f, 0.0f, 0.0f};
        level.maxFuel = 75.0f;
        level.minSpeed = 4.5f;
        level.maxSpeed = 17.5f;
        level.checkpoints = {
            makeCheckpoint(0.0f, 3.8f, -6.6f, 1.0f, 0.0f, 0.0f),
            makeCheckpoint(-7.8f, 0.0f, 0.0f, 0.0f, 0.50f, -0.866f),
            makeCheckpoint(0.0f, -4.4f, 7.6f, -1.0f, 0.0f, 0.0f)
        };
        level.asteroids = {
            makeAsteroid(8.3f, 0.52f, 15.0f, 1.6f),
            makeAsteroid(8.9f, -0.46f, 70.0f, -1.6f),
            makeAsteroid(9.5f, 0.40f, 125.0f, 2.0f),
            makeAsteroid(10.1f, -0.35f, 180.0f, -2.0f),
            makeAsteroid(10.7f, 0.30f, 235.0f, 1.2f),
            makeAsteroid(11.3f, -0.26f, 290.0f, -1.0f),
            makeAsteroid(11.9f, 0.22f, 340.0f, 0.5f)
        };
        levels.push_back(level);
    }

    // Level 6: Retrograde — four rings flown the opposite way around
    {
        LevelData level;
        level.id = 6;
        level.name = "Retrograde";
        level.planetName = "Glacia";
        level.briefing = "Turn around: these four rings run the other way.";
        level.planetType = PlanetType::ICE;
        level.fuelCells = {{{-3.4f, -2.6f, 5.3f}}, {{1.1f, 3.3f, -4.4f}}};
        level.planet = {{0.0f, 0.0f, 0.0f}, 2.6f, 1.2f};
        level.moons = {makeMoon(12.0f, 0.42f, 60.0f, 15.0f, 0.85f, 0.22f)};
        level.launchPos = {6.4f, 0.0f, 0.0f};
        level.maxFuel = 75.0f;
        level.minSpeed = 3.5f;
        level.maxSpeed = 15.0f;
        level.checkpoints = {
            makeCheckpoint(1.3f, -4.0f, 6.2f, -0.99f, 0.04f, 0.13f),
            makeCheckpoint(-6.1f, 1.3f, 0.9f, 0.05f, 0.61f, -0.79f),
            makeCheckpoint(-2.7f, 4.0f, -3.7f, 0.89f, 0.08f, -0.44f),
            makeCheckpoint(3.8f, 1.2f, -2.9f, 0.45f, -0.65f, 0.61f)
        };
        level.asteroids = {
            makeAsteroid(9.2f, 0.40f, 200.0f, 1.5f),
            makeAsteroid(8.6f, -0.36f, 40.0f, -1.6f),
            makeAsteroid(10.4f, 0.30f, 300.0f, 1.0f),
            makeAsteroid(9.8f, -0.30f, 120.0f, -1.0f)
        };
        levels.push_back(level);
    }

    // Level 7: Twin Moons — two moons on opposite orbits bend the path
    {
        LevelData level;
        level.id = 7;
        level.name = "Twin moons";
        level.planetName = "Virella";
        level.briefing = "Two moons pull on you. Dive close, then climb out.";
        level.planetType = PlanetType::TOXIC;
        level.fuelCells = {{{-3.7f, 1.8f, -2.4f}}, {{-4.4f, -2.0f, 3.1f}}};
        level.planet = {{0.0f, 0.0f, 0.0f}, 2.7f, 1.35f};
        level.moons = {
            makeMoon(11.5f, 0.50f, 100.0f, 20.0f, 0.8f, 0.25f),
            makeMoon(14.5f, -0.36f, 250.0f, -25.0f, 1.0f, 0.35f)
        };
        level.launchPos = {6.6f, 0.0f, 0.0f};
        level.maxFuel = 72.0f;
        level.minSpeed = 3.5f;
        level.maxSpeed = 15.5f;
        level.checkpoints = {
            makeCheckpoint(1.0f, 3.4f, -4.8f, -0.99f, -0.06f, 0.09f),
            makeCheckpoint(-4.8f, 0.0f, 0.0f, -0.13f, -0.56f, 0.82f),
            makeCheckpoint(-1.3f, -4.2f, 6.2f, 0.90f, -0.26f, 0.36f),
            makeCheckpoint(4.7f, -2.3f, 3.1f, 0.11f, 0.55f, -0.83f)
        };
        level.asteroids = {
            makeAsteroid(8.8f, 0.42f, 50.0f, 1.6f),
            makeAsteroid(9.6f, -0.36f, 150.0f, -1.6f),
            makeAsteroid(10.4f, 0.30f, 260.0f, 1.2f)
        };
        levels.push_back(level);
    }

    // Level 8: Orbital Burn — the wide rings suit a launch followed by one engine burst
    {
        LevelData level;
        level.id = 8;
        level.name = "Orbital burn";
        level.planetName = "Nerida";
        level.briefing = "Wide rings. One engine burst (T) helps you reach them.";
        level.planetType = PlanetType::ICE_GIANT;
        level.fuelCells = {{{-4.2f, 3.0f, -6.4f}}, {{-8.0f, -2.4f, 2.1f}}};
        level.planet = {{0.0f, 0.0f, 0.0f}, 3.0f, 1.5f};
        level.moons = {makeMoon(14.0f, 0.35f, 200.0f, 18.0f, 0.9f, 0.25f)};
        level.launchPos = {6.4f, 0.0f, 0.0f};
        level.maxFuel = 80.0f;
        level.minSpeed = 4.0f;
        level.maxSpeed = 16.0f;
        level.checkpoints = {
            makeCheckpoint(1.4f, 3.6f, -7.2f, -0.99f, 0.06f, -0.16f),
            makeCheckpoint(-7.9f, 0.6f, -2.9f, -0.37f, -0.50f, 0.78f),
            makeCheckpoint(-4.0f, -4.2f, 5.9f, 0.91f, -0.13f, 0.40f),
            makeCheckpoint(5.6f, -1.9f, 4.1f, 0.58f, 0.47f, -0.67f)
        };
        level.asteroids = {
            makeAsteroid(9.0f, 0.40f, 80.0f, 1.6f),
            makeAsteroid(9.8f, -0.34f, 170.0f, -1.8f),
            makeAsteroid(10.8f, 0.30f, 290.0f, 1.2f),
            makeAsteroid(11.6f, -0.26f, 20.0f, -1.0f)
        };
        levels.push_back(level);
    }

    // Level 9: Event Horizon — a small, very heavy black hole and five narrow rings
    {
        LevelData level;
        level.id = 9;
        level.name = "Event horizon";
        level.planetName = "The Maw";
        level.briefing = "A black hole. Whip around it through five narrow rings.";
        level.planetType = PlanetType::BLACK_HOLE;
        level.fuelCells = {{{-3.4f, -2.0f, -3.5f}}, {{3.5f, 3.1f, 5.3f}}};
        level.planet = {{0.0f, 0.0f, 0.0f}, 1.8f, 2.6f};
        level.moons = {makeMoon(13.5f, 0.50f, 150.0f, 30.0f, 0.9f, 0.30f)};
        level.launchPos = {8.0f, 0.0f, 0.0f};
        level.maxFuel = 70.0f;
        level.minSpeed = 5.0f;
        level.maxSpeed = 20.0f;
        level.checkpoints = {
            makeCheckpoint(1.1f, -3.3f, -5.7f, -0.99f, 0.06f, 0.11f, 0.9f),
            makeCheckpoint(-4.8f, 0.0f, 0.0f, 0.0f, 0.50f, 0.86f, 0.9f),
            makeCheckpoint(-1.0f, 2.9f, 5.0f, 0.91f, 0.21f, 0.35f, 0.9f),
            makeCheckpoint(7.3f, 1.3f, 2.3f, 0.38f, -0.47f, -0.80f, 0.9f),
            makeCheckpoint(5.4f, -2.3f, -3.9f, -0.78f, -0.32f, -0.54f, 0.9f)
        };
        level.asteroids = {
            makeAsteroid(9.2f, 0.50f, 30.0f, 1.6f),
            makeAsteroid(9.8f, -0.44f, 100.0f, -1.8f),
            makeAsteroid(10.4f, 0.40f, 160.0f, 2.0f),
            makeAsteroid(11.0f, -0.36f, 220.0f, -1.4f),
            makeAsteroid(11.6f, 0.30f, 280.0f, 1.0f),
            makeAsteroid(12.2f, -0.26f, 340.0f, -0.8f)
        };
        levels.push_back(level);
    }

    return levels;
}
