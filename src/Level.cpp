#include "Level.h"

// Owner: Member 2 (Gameplay, Controls & Level Designer)

std::vector<LevelData> createLevels() {
    std::vector<LevelData> levels;

    // Level 1 placeholder so the Phase 1 skeleton has valid scene data.
    // TODO (Member 2): Define and tune all 5 progressive levels (masses, radii,
    // 3D inclined checkpoints, orbiting moons, asteroids, and fuel budgets).
    LevelData lvl1;
    lvl1.id = 1;
    lvl1.name = "Equatorial Orbit (Skeleton)";
    lvl1.planet = {{0.0f, 0.0f, 0.0f}, 2.5f, 1.0f};
    lvl1.launchPos = {6.0f, 0.0f, 0.0f};
    lvl1.maxFuel = 100.0f;
    lvl1.checkpoints = {
        {{0.0f, 0.0f, -6.5f}, {1.0f, 0.0f, 0.0f}, 1.4f, 0.14f, false},
        {{-6.5f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, 1.4f, 0.14f, false},
        {{0.0f, 0.0f, 6.5f},  {-1.0f, 0.0f, 0.0f}, 1.4f, 0.14f, false}
    };

    levels.push_back(lvl1);
    return levels;
}
