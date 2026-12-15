#pragma once

#include "Game.h"

// Owner: Member 4 (3D Visuals, Rings, Trails & Hazards)
// Stars, checkpoint rings, pickups, trail, launch arrow, asteroids, and explosions.

void drawStarfield();
void drawCheckpoints(const GameContext& ctx);
void drawTrail(const GameContext& ctx);
void drawTrajectoryPreview(const GameContext& ctx);
void drawLaunchArrow(const GameContext& ctx);
void drawFuelCells(const GameContext& ctx);
void drawExplosion(const GameContext& ctx);
void drawAsteroids(const GameContext& ctx);
