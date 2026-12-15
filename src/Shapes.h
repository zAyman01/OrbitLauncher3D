#pragma once

#include "Math3D.h"
#include <GL/freeglut.h>

// Owner: Member 4 (3D Visuals, Rings, Trails & Hazards)
// Drawing building blocks shared by the planet, visuals, and sky code.

// Real time since the program started, for animations that also run in menus.
float secondsSinceStart();

// Point on a unit sphere. `u` goes once around the equator and `v` from the south to the north
// pole, both 0 to 1, exactly like texture coordinates.
Vec3 sphereDirection(float u, float v);

// Unit sphere with normals and map-style texture coordinates; scale it to size.
void drawUnitSphere();

// Lumpy unit-sized asteroid. `variant` picks one of a few prebuilt shapes.
void drawUnitRock(int variant);

// GLUT shapes are built along +Z. This rotates +Z onto `direction`.
void rotateZTo(const Vec3& direction);

// Unlit additive drawing for light sources: overlapping glows get brighter, and nothing behind
// them is hidden. Always pair the two calls.
void beginGlow();
void endGlow();

// Soft round light that always faces the camera. Use between beginGlow() and endGlow().
void drawGlow(const Vec3& pos, float radius, const Vec3& color, float strength);
