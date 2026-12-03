#pragma once

#include "Level.h"
#include "Math3D.h"
#include <vector>

// Owner: Member 1 (Tech Lead — Physics & Core Engine)
// Fixed-timestep 3D inverse-square gravity and pre-launch trajectory preview.

constexpr float FIXED_DT = 1.0f / 120.0f;

Vec3 computeGravityAccel(const Vec3& satPos, const Body& planet, const Body* moonOpt);

void stepSatellite(Vec3& pos, Vec3& vel, const Body& planet, const Body* moonOpt, float dt);

std::vector<Vec3> predictTrajectory(const LevelData& level,
                                    const Vec3& startPos,
                                    const Vec3& startVel,
                                    float simTime,
                                    int steps);
