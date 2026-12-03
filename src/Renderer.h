#pragma once

#include "Game.h"

// Owner: Member 3 (3D Scene, Lighting & Camera)
// Manages OpenGL perspective projection, GL_LIGHT0 lighting, planet/moon, and camera.

enum class CameraMode {
    OVERVIEW,
    TOP_DOWN,
    FOLLOW
};

struct CameraState {
    CameraMode mode = CameraMode::OVERVIEW;
    float yawDeg = 25.0f;
    float pitchDeg = 28.0f;
    float distance = 26.0f;
};

void initOpenGL();
void reshapeViewport(int width, int height);
void renderScene(const GameContext& ctx, const CameraState& cam);
