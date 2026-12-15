#pragma once

#include "Level.h"
#include "Math3D.h"

// Owner: Member 3 (3D Scene, Lighting & Camera)
// Draws the level's planet (surface, clouds, night glow, atmosphere, rings) and its moon.

// Direction from the world toward the sun. It comes from the side, so planets show a day side, a
// night side, and the twilight edge between them.
const Vec3 SUN_DIRECTION = normalize({-0.75f, 0.40f, 0.55f});

// `eye` is the camera position; `seconds` drives the slow spin.
void drawPlanet(const LevelData& level, const Vec3& eye, float seconds);

void drawMoonOrbit(const MoonConfig& moon);
void drawMoon(const MoonConfig& moon, float time);
