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
    bool isDragging = false;
    int lastMouseX = 0;
    int lastMouseY = 0;
};

void initOpenGL();
void reshapeViewport(int width, int height);
void renderScene(const GameContext& ctx, const CameraState& cam);
bool handleCameraKey(CameraState& cam, unsigned char key);
void handleCameraMouse(CameraState& cam, int button, int state, int x, int y);
void handleCameraMotion(CameraState& cam, int x, int y);
void handleCameraScroll(CameraState& cam, int direction);
