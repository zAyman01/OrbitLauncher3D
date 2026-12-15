#pragma once

#include "Level.h"
#include "Math3D.h"
#include <vector>

// Owner: Member 1 (Tech Lead — Physics & Core Engine)
// Orbital mechanics: moving bodies, gravity, integration, collisions, and the pre-launch preview.
// Live flight and the preview share every function here, so the preview is exactly what you fly.

constexpr float FIXED_DT = 1.0f / 120.0f;
constexpr float SATELLITE_RADIUS = 0.32f;

// The moon and asteroids follow fixed circular orbits, so their state depends only on `time`.
Body computeMoonBody(const MoonConfig& moon, float time);
Vec3 computeAsteroidPos(const Asteroid& asteroid, float time);

// Moves the satellite from `time` to `time + FIXED_DT` under planet and moon gravity.
void stepSatellite(const LevelData& level, Vec3& pos, Vec3& vel, float time);

// Returns why a satellite at `pos` is lost at `time`, or nullptr while it is still flying.
const char* findCrashReason(const LevelData& level, const Vec3& pos, float time);

// Path points of a launch from `level.launchPos`, ending early where the satellite would crash.
std::vector<Vec3> predictTrajectory(const LevelData& level, const Vec3& launchVelocity);
