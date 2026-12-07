#include "Level.h"
#include <cmath>

// Owner: Member 2

namespace {

constexpr float PI = 3.14159265f;

float rad(float degree)
{
    return degree * PI / 180.0f;
}

Checkpoint checkpoint(
    float x, float y, float z,
    float nx, float ny, float nz)
{
    return {
        {x, y, z},
        {nx, ny, nz},
        1.4f,
        0.14f,
        false
    };
}

Asteroid asteroid(
    float orbit, float speed, float angle, float y)
{
    Asteroid a;

    a.orbitRadius = orbit;
    a.orbitSpeed = speed;
    a.initialAngle = rad(angle);
    a.yOffset = y;
    a.radius = 0.45f;

    return a;
}

MoonConfig moon(
    float orbit, float speed, float angle, float inclination)
{
    MoonConfig m;

    m.enabled = true;
    m.orbitRadius = orbit;
    m.orbitSpeed = speed;
    m.initialAngle = rad(angle);
    m.inclinationDeg = inclination;
    m.radius = 0.8f;
    m.mass = 0.2f;

    return m;
}

}

std::vector<LevelData> createLevels()
{
    std::vector<LevelData> levels;

    LevelData l1;

    l1.id = 1;
    l1.name = "First Orbit";
    l1.planet = {{0, 0, 0}, 2.5f, 1.0f};
    l1.launchPos = {6, 0, 0};
    l1.maxFuel = 100;
    l1.minSpeed = 3;
    l1.maxSpeed = 14;

    l1.checkpoints = {
        checkpoint(0, 0, -6.5f, 1, 0, 0),
        checkpoint(-6.5f, 0, 0, 0, 0, 1),
        checkpoint(0, 0, 6.5f, -1, 0, 0)
    };

    levels.push_back(l1);

    LevelData l2;

    l2.id = 2;
    l2.name = "Moon Crossing";
    l2.planet = {{0, 0, 0}, 2.6f, 1.1f};
    l2.moon = moon(10, 0.45f, 45, 10);
    l2.launchPos = {6.2f, 0, 0};
    l2.maxFuel = 110;
    l2.minSpeed = 3.5f;
    l2.maxSpeed = 14.5f;

    l2.checkpoints = {
        checkpoint(3, 1, -6, 1, 0, 0),
        checkpoint(-6, -1, 0, 0, 1, 0),
        checkpoint(-3, 1, 6, -1, 0, 0)
    };

    levels.push_back(l2);

    LevelData l3;

    l3.id = 3;
    l3.name = "Asteroid Belt";
    l3.planet = {{0, 0, 0}, 2.7f, 1.15f};
    l3.moon = moon(11, 0.38f, 20, 18);
    l3.launchPos = {6.3f, 0, 0};
    l3.maxFuel = 120;
    l3.minSpeed = 3.5f;
    l3.maxSpeed = 15;

    l3.checkpoints = {
        checkpoint(2, 1, -6.5f, 1, 0, 0),
        checkpoint(-6.5f, -1, 0, 0, 0, 1),
        checkpoint(-2, 1, 6.5f, -1, 0, 0)
    };

    l3.asteroids = {
        asteroid(8, 0.5f, 20, 0),
        asteroid(9, -0.4f, 150, 1),
        asteroid(10, 0.3f, 250, -1)
    };

    levels.push_back(l3);

    LevelData l4;

    l4.id = 4;
    l4.name = "Inclined Orbit";
    l4.planet = {{0, 0, 0}, 2.8f, 1.2f};
    l4.moon = moon(12, 0.32f, 80, 30);
    l4.launchPos = {6.5f, 0.5f, 0};
    l4.maxFuel = 125;
    l4.minSpeed = 4;
    l4.maxSpeed = 15.5f;

    l4.checkpoints = {
        checkpoint(2, 2, -6.5f, 1, 0, 0),
        checkpoint(-6.5f, -1, -2, 0, 1, 0),
        checkpoint(-3, 2, 6.5f, -1, 0, 0),
        checkpoint(6, 1, 2, 0, 0, 1)
    };

    l4.asteroids = {
        asteroid(8.5f, 0.5f, 40, 1),
        asteroid(9.5f, -0.38f, 170, -1),
        asteroid(10.5f, 0.3f, 290, 1)
    };

    levels.push_back(l4);

    LevelData l5;

    l5.id = 5;
    l5.name = "Final Escape";
    l5.planet = {{0, 0, 0}, 3.0f, 1.3f};
    l5.moon = moon(13, 0.28f, 120, 38);
    l5.launchPos = {6.8f, 0.8f, 0};
    l5.maxFuel = 135;
    l5.minSpeed = 4;
    l5.maxSpeed = 16;

    l5.checkpoints = {
        checkpoint(2, 2, -7, 1, 0, 0),
        checkpoint(-7, -2, -2, 0, 1, 0),
        checkpoint(-2, 3, 7, -1, 0, 0),
        checkpoint(7, -2, 2, 0, 0, 1)
    };

    l5.asteroids = {
        asteroid(8, 0.6f, 15, 1),
        asteroid(9, -0.5f, 95, -1),
        asteroid(10, 0.4f, 180, 2),
        asteroid(11, -0.3f, 250, -2)
    };

    levels.push_back(l5);

    return levels;
}
