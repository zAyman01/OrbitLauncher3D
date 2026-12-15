#pragma once

#include "Camera.h"
#include "Game.h"

// Owner: Member 3 (3D Scene, Lighting & Camera)
// OpenGL setup, sunlight, the sky, and the order in which the 3D scene is drawn.

void initOpenGL();
void reshapeViewport(int width, int height);
void renderScene(const GameContext& ctx, const CameraState& cam);
