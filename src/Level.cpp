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
        Asteroid a;
        a.orbitRadius = orbitRadius;
        a.orbitSpeed = orbitSpeed;
        a.initialAngle = initialAngleDeg * DEG_TO_RAD;
        a.yOffset = yOffset;
        a.radius = radius;
        return a;
    }

    MoonConfig makeMoon(float orbitRadius, float orbitSpeed, float initialAngleDeg,
                        float inclinationDeg, float radius = 0.8f, float mass = 0.18f) {
        MoonConfig m;
        m.orbitRadius = orbitRadius;
        m.orbitSpeed = orbitSpeed;
        m.initialAngle = initialAngleDeg * DEG_TO_RAD;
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
        lvl.name = "Equatorial orbit";
        lvl.planetName = "Aurum";
        lvl.briefing = "Circle the planet through three flat rings.";
        lvl.planetType = PlanetType::GOLDEN_DESERT;
        lvl.fuelCells = {{{3.9f, 0.0f, -3.3f}}, {{-3.9f, 0.0f, -3.2f}}};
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
        lvl.name = "Debris field";
        lvl.planetName = "Rubra";
        lvl.briefing = "Heavier planet, less fuel, and three drifting rocks.";
        lvl.planetType = PlanetType::RED_ROCK;
        lvl.fuelCells = {{{4.3f, 0.0f, -3.9f}}, {{-5.2f, 0.0f, -4.0f}}};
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
        lvl.name = "Lunar inclination";
        lvl.planetName = "Thalassa";
        lvl.briefing = "The rings are tilted. Use pitch, and mind the moon.";
        lvl.planetType = PlanetType::OCEAN;
        lvl.fuelCells = {{{4.0f, 1.4f, -3.6f}}, {{-5.3f, 1.5f, -3.7f}}};
        lvl.planet = {{0.0f, 0.0f, 0.0f}, 2.5f, 1.1f};
        lvl.moons = {makeMoon(11.5f, 0.38f, 120.0f, 0.0f, 0.8f, 0.18f)};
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
        lvl.name = "Asteroid belt";
        lvl.planetName = "Jovara";
        lvl.briefing = "Steep rings around a giant, behind five crossing rocks.";
        lvl.planetType = PlanetType::GAS_GIANT;
        lvl.fuelCells = {{{-4.2f, -2.3f, -3.6f}}, {{-3.9f, 2.9f, 4.0f}}};
        lvl.planet = {{0.0f, 0.0f, 0.0f}, 3.0f, 1.5f};
        lvl.moons = {makeMoon(12.0f, 0.35f, 160.0f, 25.0f, 0.85f, 0.20f)};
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
        lvl.name = "Slingshot mastery";
        lvl.planetName = "Ignis";
        lvl.briefing = "Strong gravity, a fast moon, and seven rocks.";
        lvl.planetType = PlanetType::LAVA;
        lvl.fuelCells = {{{-5.4f, 2.9f, -3.2f}}, {{-6.0f, -3.1f, 6.1f}}};
        lvl.planet = {{0.0f, 0.0f, 0.0f}, 3.2f, 1.8f};
        lvl.moons = {makeMoon(12.5f, 0.48f, 195.0f, 32.0f, 0.9f, 0.25f)};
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

    // Level 6: Retrograde — four rings flown the opposite way around
    {
        LevelData lvl;
        lvl.id = 6;
        lvl.name = "Retrograde";
        lvl.planetName = "Glacia";
        lvl.briefing = "Turn around: these four rings run the other way.";
        lvl.planetType = PlanetType::ICE;
        lvl.fuelCells = {{{-3.4f, -2.6f, 5.3f}}, {{1.1f, 3.3f, -4.4f}}};
        lvl.planet = {{0.0f, 0.0f, 0.0f}, 2.6f, 1.2f};
        lvl.moons = {makeMoon(12.0f, 0.42f, 60.0f, 15.0f, 0.85f, 0.22f)};
        lvl.launchPos = {6.4f, 0.0f, 0.0f};
        lvl.maxFuel = 75.0f;
        lvl.minSpeed = 3.5f;
        lvl.maxSpeed = 15.0f;
        lvl.checkpoints = {
            makeCheckpoint(1.3f, -4.0f, 6.2f, -0.99f, 0.04f, 0.13f),
            makeCheckpoint(-6.1f, 1.3f, 0.9f, 0.05f, 0.61f, -0.79f),
            makeCheckpoint(-2.7f, 4.0f, -3.7f, 0.89f, 0.08f, -0.44f),
            makeCheckpoint(3.8f, 1.2f, -2.9f, 0.45f, -0.65f, 0.61f)
        };
        lvl.asteroids = {
            makeAsteroid(9.2f, 0.40f, 200.0f, 1.5f),
            makeAsteroid(8.6f, -0.36f, 40.0f, -1.6f),
            makeAsteroid(10.4f, 0.30f, 300.0f, 1.0f),
            makeAsteroid(9.8f, -0.30f, 120.0f, -1.0f)
        };
        levels.push_back(lvl);
    }

    // Level 7: Twin Moons — two moons on opposite orbits bend the path
    {
        LevelData lvl;
        lvl.id = 7;
        lvl.name = "Twin moons";
        lvl.planetName = "Virella";
        lvl.briefing = "Two moons pull on you. Dive close, then climb out.";
        lvl.planetType = PlanetType::TOXIC;
        lvl.fuelCells = {{{-3.7f, 1.8f, -2.4f}}, {{-4.4f, -2.0f, 3.1f}}};
        lvl.planet = {{0.0f, 0.0f, 0.0f}, 2.7f, 1.35f};
        lvl.moons = {
            makeMoon(11.5f, 0.50f, 100.0f, 20.0f, 0.8f, 0.25f),
            makeMoon(14.5f, -0.36f, 250.0f, -25.0f, 1.0f, 0.35f)
        };
        lvl.launchPos = {6.6f, 0.0f, 0.0f};
        lvl.maxFuel = 72.0f;
        lvl.minSpeed = 3.5f;
        lvl.maxSpeed = 15.5f;
        lvl.checkpoints = {
            makeCheckpoint(1.0f, 3.4f, -4.8f, -0.99f, -0.06f, 0.09f),
            makeCheckpoint(-4.8f, 0.0f, 0.0f, -0.13f, -0.56f, 0.82f),
            makeCheckpoint(-1.3f, -4.2f, 6.2f, 0.90f, -0.26f, 0.36f),
            makeCheckpoint(4.7f, -2.3f, 3.1f, 0.11f, 0.55f, -0.83f)
        };
        lvl.asteroids = {
            makeAsteroid(8.8f, 0.42f, 50.0f, 1.6f),
            makeAsteroid(9.6f, -0.36f, 150.0f, -1.6f),
            makeAsteroid(10.4f, 0.30f, 260.0f, 1.2f)
        };
        levels.push_back(lvl);
    }

    // Level 8: Orbital Burn — the wide rings suit a launch followed by one engine burst
    {
        LevelData lvl;
        lvl.id = 8;
        lvl.name = "Orbital burn";
        lvl.planetName = "Nerida";
        lvl.briefing = "Wide rings. One engine burst (T) helps you reach them.";
        lvl.planetType = PlanetType::ICE_GIANT;
        lvl.fuelCells = {{{-4.2f, 3.0f, -6.4f}}, {{-8.0f, -2.4f, 2.1f}}};
        lvl.planet = {{0.0f, 0.0f, 0.0f}, 3.0f, 1.5f};
        lvl.moons = {makeMoon(14.0f, 0.35f, 200.0f, 18.0f, 0.9f, 0.25f)};
        lvl.launchPos = {6.4f, 0.0f, 0.0f};
        lvl.maxFuel = 80.0f;
        lvl.minSpeed = 4.0f;
        lvl.maxSpeed = 16.0f;
        lvl.checkpoints = {
            makeCheckpoint(1.4f, 3.6f, -7.2f, -0.99f, 0.06f, -0.16f),
            makeCheckpoint(-7.9f, 0.6f, -2.9f, -0.37f, -0.50f, 0.78f),
            makeCheckpoint(-4.0f, -4.2f, 5.9f, 0.91f, -0.13f, 0.40f),
            makeCheckpoint(5.6f, -1.9f, 4.1f, 0.58f, 0.47f, -0.67f)
        };
        lvl.asteroids = {
            makeAsteroid(9.0f, 0.40f, 80.0f, 1.6f),
            makeAsteroid(9.8f, -0.34f, 170.0f, -1.8f),
            makeAsteroid(10.8f, 0.30f, 290.0f, 1.2f),
            makeAsteroid(11.6f, -0.26f, 20.0f, -1.0f)
        };
        levels.push_back(lvl);
    }

    // Level 9: Event Horizon — a small, very heavy black hole and five narrow rings
    {
        LevelData lvl;
        lvl.id = 9;
        lvl.name = "Event horizon";
        lvl.planetName = "The Maw";
        lvl.briefing = "A black hole. Whip around it through five narrow rings.";
        lvl.planetType = PlanetType::BLACK_HOLE;
        lvl.fuelCells = {{{-3.4f, -2.0f, -3.5f}}, {{3.5f, 3.1f, 5.3f}}};
        lvl.planet = {{0.0f, 0.0f, 0.0f}, 1.8f, 2.6f};
        lvl.moons = {makeMoon(13.5f, 0.50f, 150.0f, 30.0f, 0.9f, 0.30f)};
        lvl.launchPos = {8.0f, 0.0f, 0.0f};
        lvl.maxFuel = 70.0f;
        lvl.minSpeed = 5.0f;
        lvl.maxSpeed = 20.0f;
        lvl.checkpoints = {
            makeCheckpoint(1.1f, -3.3f, -5.7f, -0.99f, 0.06f, 0.11f, 0.9f),
            makeCheckpoint(-4.8f, 0.0f, 0.0f, 0.0f, 0.50f, 0.86f, 0.9f),
            makeCheckpoint(-1.0f, 2.9f, 5.0f, 0.91f, 0.21f, 0.35f, 0.9f),
            makeCheckpoint(7.3f, 1.3f, 2.3f, 0.38f, -0.47f, -0.80f, 0.9f),
            makeCheckpoint(5.4f, -2.3f, -3.9f, -0.78f, -0.32f, -0.54f, 0.9f)
        };
        lvl.asteroids = {
            makeAsteroid(9.2f, 0.50f, 30.0f, 1.6f),
            makeAsteroid(9.8f, -0.44f, 100.0f, -1.8f),
            makeAsteroid(10.4f, 0.40f, 160.0f, 2.0f),
            makeAsteroid(11.0f, -0.36f, 220.0f, -1.4f),
            makeAsteroid(11.6f, 0.30f, 280.0f, 1.0f),
            makeAsteroid(12.2f, -0.26f, 340.0f, -0.8f)
        };
        levels.push_back(lvl);
    }

    return levels;
}
