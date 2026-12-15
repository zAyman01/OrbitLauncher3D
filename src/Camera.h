#pragma once

#include "Game.h"

// Owner: Member 3 (3D Scene, Lighting & Camera)
// Orbiting camera with presets, mouse and keyboard control, and smooth movement.

enum class CameraMode {
    OVERVIEW,
    TOP_DOWN,
    FOLLOW
};

// A view on a sphere around `focus`, looking at it.
struct CameraPose {
    Vec3 focus;
    float yawDeg = 25.0f;
    float pitchDeg = 28.0f;
    float distance = 60.0f;
};

struct CameraState {
    CameraMode mode = CameraMode::OVERVIEW;
    float yawDeg = 25.0f;
    float pitchDeg = 28.0f;
    float distance = 26.0f;
    bool isDragging = false;
    int lastMouseX = 0;
    int lastMouseY = 0;
    CameraPose shown; // What is on screen now; glides toward the pose the fields above ask for.
};

void updateCamera(CameraState& cam, const GameContext& ctx, float realDt);
// Loads the view matrix and returns the camera's position.
Vec3 applyCamera(const CameraState& cam);

// Returns true if the key was a camera key.
bool handleCameraKey(CameraState& cam, unsigned char key);
void handleCameraMouse(CameraState& cam, int button, int state, int x, int y);
void handleCameraMotion(CameraState& cam, int x, int y);
