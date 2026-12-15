#pragma once

#include "Math3D.h"

// Owner: Member 3 (3D Scene, Lighting & Camera)
// Natural-looking randomness for painting planets and shaping asteroids. Everything is a function
// of a 3D point, so patterns wrap around a sphere without a seam.

// Fractal noise: `octaves` layers of Perlin noise, each twice as fine and half as strong.
// Roughly -1..1, centered on 0.
float fractalNoise(const Vec3& point, int octaves);

// Height of a surface covered in impact craters about one unit apart: negative inside the bowls,
// positive on the rims.
float craterHeight(const Vec3& point);
