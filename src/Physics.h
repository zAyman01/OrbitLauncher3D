#pragma once

#include "Level.h"
#include "Math3D.h"
#include <vector>

// Owner: Member 1 (Tech Lead — Physics & Core Engine)
// Fixed-timestep 3D inverse-square gravity, orbiting moon helper, and pre-launch trajectory preview.

constexpr float FIXED_DT = 1.0f / 120.0f;
constexpr float GRAVITY_G = 320.0f;
constexpr float GRAVITY_SOFTENING_SQ = 0.01f;

// Computes the moon's 3D body state at `simTime` along a circular orbit around (0, 0, 0).
// Units: `initialAngle` in radians, `orbitSpeed` in rad/s, `inclinationDeg` in degrees.
// Callers must check `moon.enabled` first. Position is
// `(R*cos(a), R*sin(a)*sin(inc), R*sin(a)*cos(inc))`; for Renderer guide rings, sample
// `computeMoonBody` directly or apply `glRotatef(-moon.inclinationDeg, 1, 0, 0)` to an X-Z circle.
Body computeMoonBody(const MoonConfig& moon, float simTime);

Vec3 computeGravityAccel(const Vec3& satPos, const Body& planet, const Body* moonOpt);

void stepSatellite(Vec3& pos, Vec3& vel, const Body& planet, const Body* moonOpt, float dt);

// Simulates `steps` fixed sub-steps (`FIXED_DT`) from `(startPos, startVel, simTime)`
// using `stepSatellite()` and predicted moon gravity, sampling every 5th step and
// stopping early on planet/moon impact or deep-space escape.
std::vector<Vec3> predictTrajectory(const LevelData& level,
                                    const Vec3& startPos,
                                    const Vec3& startVel,
                                    float simTime,
                                    int steps);
