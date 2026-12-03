#include "Physics.h"

// Owner: Member 1 (Tech Lead — Physics & Core Engine)

Vec3 computeGravityAccel(const Vec3& satPos, const Body& planet, const Body* moonOpt) {
    // TODO (Member 1): Implement 3D inverse-square gravity using dx, dy, dz and
    // dist = sqrt(dx*dx + dy*dy + dz*dz) for the planet and optional orbiting moon.
    (void)satPos;
    (void)planet;
    (void)moonOpt;
    return {0.0f, 0.0f, 0.0f};
}

void stepSatellite(Vec3& pos, Vec3& vel, const Body& planet, const Body* moonOpt, float dt) {
    // TODO (Member 1): Implement Semi-Implicit Euler integration with computeGravityAccel().
    (void)pos;
    (void)vel;
    (void)planet;
    (void)moonOpt;
    (void)dt;
}

std::vector<Vec3> predictTrajectory(const LevelData& level,
                                    const Vec3& startPos,
                                    const Vec3& startVel,
                                    float simTime,
                                    int steps) {
    // TODO (Member 1): Simulate forward `steps` iterations using stepSatellite()
    // (including predicted moon motion) and return sampled 3D preview points.
    (void)level;
    (void)startPos;
    (void)startVel;
    (void)simTime;
    (void)steps;
    return {};
}
