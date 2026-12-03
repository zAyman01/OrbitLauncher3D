#pragma once

#include "Game.h"

// Owner: Member 4 (3D Visuals, Rings, Trails & Hazards)
// Renders 3D starfield, torus checkpoints, satellite, trails, launch arrow, and asteroids.

void drawStarfield();
void drawSatellite(const GameContext& ctx);
void drawCheckpoints(const GameContext& ctx);
void drawTrail(const GameContext& ctx);
void drawTrajectoryPreview(const GameContext& ctx);
void drawLaunchArrow(const GameContext& ctx);
void drawAsteroids(const GameContext& ctx);
