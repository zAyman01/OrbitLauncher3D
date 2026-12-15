#pragma once

#include "Level.h"
#include <GL/freeglut.h>

// Owner: Member 3 (3D Scene, Lighting & Camera)
// Paints every surface in code at startup, so the game needs no image files.
// Sphere textures are maps with longitude across and latitude upward.

struct PlanetTextures {
    GLuint surface = 0;
    GLuint clouds = 0;    // 0 when the planet has none.
    GLuint nightGlow = 0; // City lights or lava, seen on the dark side. 0 when there is none.
};

// Call once after the window exists.
void createTextures();

const PlanetTextures& planetTextures(PlanetType type);
GLuint moonTexture();
GLuint rockTexture();
GLuint milkyWayTexture();
GLuint hullTexture(); // Panels of the spacecraft: around it across, tail to nose upward.
GLuint glowTexture(); // Soft round spot for billboards.
