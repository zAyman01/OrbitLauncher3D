#include "Camera.h"
#include "Shapes.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <cctype>
#include <cmath>

// Owner: Member 3 (3D Scene, Lighting & Camera)

namespace {
constexpr float OVERVIEW_YAW_DEG = 25.0f;
constexpr float OVERVIEW_PITCH_DEG = 28.0f;
constexpr float OVERVIEW_DISTANCE = 26.0f;
constexpr float TOP_DOWN_DISTANCE = 34.0f;
constexpr float FOLLOW_YAW_DEG = 25.0f;
constexpr float FOLLOW_PITCH_DEG = 22.0f;
constexpr float FOLLOW_DISTANCE = 12.0f;

constexpr float MIN_PITCH_DEG = -85.0f;
constexpr float MAX_PITCH_DEG = 85.0f;
constexpr float KEY_YAW_STEP_DEG = 5.0f;
constexpr float KEY_PITCH_STEP_DEG = 3.0f;
constexpr float MOUSE_SENSITIVITY = 0.5f;

constexpr float MIN_CAMERA_DISTANCE = 4.0f;
constexpr float MAX_CAMERA_DISTANCE = 60.0f;
constexpr float ZOOM_STEP = 2.0f;

// FreeGLUT reports the mouse wheel as buttons 3 and 4.
constexpr int WHEEL_UP_BUTTON = 3;
constexpr int WHEEL_DOWN_BUTTON = 4;

constexpr float GLIDE_SPEED = 7.0f; // Higher reaches the wanted pose sooner.

void zoomCamera(CameraState& cam, float delta) {
    cam.distance = std::clamp(cam.distance + delta, MIN_CAMERA_DISTANCE, MAX_CAMERA_DISTANCE);
}

void applyCameraPreset(CameraState& cam, CameraMode mode) {
    cam.mode = mode;
    switch (mode) {
    case CameraMode::OVERVIEW:
        cam.yawDeg = OVERVIEW_YAW_DEG;
        cam.pitchDeg = OVERVIEW_PITCH_DEG;
        cam.distance = OVERVIEW_DISTANCE;
        break;
    case CameraMode::TOP_DOWN:
        cam.yawDeg = 0.0f;
        cam.pitchDeg = 90.0f;
        cam.distance = TOP_DOWN_DISTANCE;
        break;
    case CameraMode::FOLLOW:
        cam.yawDeg = FOLLOW_YAW_DEG;
        cam.pitchDeg = FOLLOW_PITCH_DEG;
        cam.distance = FOLLOW_DISTANCE;
        break;
    }
}

CameraMode nextCameraMode(CameraMode mode) {
    switch (mode) {
    case CameraMode::OVERVIEW:
        return CameraMode::TOP_DOWN;
    case CameraMode::TOP_DOWN:
        return CameraMode::FOLLOW;
    default:
        return CameraMode::OVERVIEW;
    }
}

// Top-Down always looks straight down, so it ignores pitch.
void orbitCamera(CameraState& cam, float yawDelta, float pitchDelta) {
    cam.yawDeg = wrapDegrees(cam.yawDeg + yawDelta);
    if (cam.mode != CameraMode::TOP_DOWN) {
        cam.pitchDeg = std::clamp(cam.pitchDeg + pitchDelta, MIN_PITCH_DEG, MAX_PITCH_DEG);
    }
}

// Title and menu view: close to the planet, with it on the right so the text has room on the left.
CameraPose sceneryPose(const LevelData& level, float seconds) {
    // The black hole's bright disk is much wider than the hole, so it is viewed from farther away.
    const bool hasDisk = level.planetType == PlanetType::BLACK_HOLE;
    const float shownRadius = level.planet.radius * (hasDisk ? 1.6f : 1.0f);
    CameraPose pose;
    pose.yawDeg = 15.0f + 25.0f * std::sin(seconds * 0.08f);
    pose.pitchDeg = 10.0f;
    pose.distance = shownRadius * 5.2f;
    const float yaw = pose.yawDeg * DEG_TO_RAD;
    const Vec3 screenRight{std::cos(yaw), 0.0f, -std::sin(yaw)};
    pose.focus = level.planet.pos + screenRight * (shownRadius * -1.5f);
    return pose;
}

// Where the camera should be now: the menu view, the planet, or the flying ship.
CameraPose wantedPose(const CameraState& cam, const GameContext& ctx) {
    const Body& planet = currentLevel(ctx).planet;
    if (isSceneryOnly(ctx)) {
        return sceneryPose(currentLevel(ctx), secondsSinceStart());
    }
    const Vec3 focus = (cam.mode == CameraMode::FOLLOW) ? drawnSatellitePos(ctx) : planet.pos;
    return {focus, cam.yawDeg, cam.pitchDeg, cam.distance};
}
} // namespace

void updateCamera(CameraState& cam, const GameContext& ctx, float realDt) {
    const CameraPose wanted = wantedPose(cam, ctx);
    // Covers the same share of the remaining distance per second at any frame rate.
    const float share = 1.0f - std::exp(-GLIDE_SPEED * realDt);
    CameraPose& shown = cam.shown;
    shown.focus = mix(shown.focus, wanted.focus, share);
    shown.yawDeg += wrapDegrees(wanted.yawDeg - shown.yawDeg) * share;
    shown.pitchDeg = mix(shown.pitchDeg, wanted.pitchDeg, share);
    shown.distance = mix(shown.distance, wanted.distance, share);
}

Vec3 applyCamera(const CameraState& cam) {
    const CameraPose& pose = cam.shown;
    const float yaw = pose.yawDeg * DEG_TO_RAD;
    const float pitch = pose.pitchDeg * DEG_TO_RAD;
    const Vec3 outward{std::cos(pitch) * std::sin(yaw), std::sin(pitch), std::cos(pitch) * std::cos(yaw)};
    // The direction of increasing pitch. Unlike a fixed +Y, it stays valid looking straight down.
    const Vec3 up{-std::sin(pitch) * std::sin(yaw), std::cos(pitch), -std::sin(pitch) * std::cos(yaw)};
    const Vec3 eye = pose.focus + outward * pose.distance;
    gluLookAt(eye.x, eye.y, eye.z, pose.focus.x, pose.focus.y, pose.focus.z, up.x, up.y, up.z);
    return eye;
}

bool handleCameraKey(CameraState& cam, unsigned char key) {
    switch (std::tolower(key)) {
    case 'c':
        applyCameraPreset(cam, nextCameraMode(cam.mode));
        return true;
    case 'j':
        orbitCamera(cam, -KEY_YAW_STEP_DEG, 0.0f);
        return true;
    case 'l':
        orbitCamera(cam, KEY_YAW_STEP_DEG, 0.0f);
        return true;
    case 'i':
        orbitCamera(cam, 0.0f, KEY_PITCH_STEP_DEG);
        return true;
    case 'k':
        orbitCamera(cam, 0.0f, -KEY_PITCH_STEP_DEG);
        return true;
    case '+':
    case '=':
        zoomCamera(cam, -ZOOM_STEP);
        return true;
    case '-':
    case '_':
        zoomCamera(cam, ZOOM_STEP);
        return true;
    case '0':
        applyCameraPreset(cam, cam.mode);
        return true;
    default:
        return false;
    }
}

void handleCameraMouse(CameraState& cam, int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        cam.isDragging = (state == GLUT_DOWN);
        cam.lastMouseX = x;
        cam.lastMouseY = y;
    } else if (button == WHEEL_UP_BUTTON && state == GLUT_DOWN) {
        zoomCamera(cam, -ZOOM_STEP);
    } else if (button == WHEEL_DOWN_BUTTON && state == GLUT_DOWN) {
        zoomCamera(cam, ZOOM_STEP);
    }
}

void handleCameraMotion(CameraState& cam, int x, int y) {
    if (!cam.isDragging) {
        return;
    }
    orbitCamera(cam,
                static_cast<float>(x - cam.lastMouseX) * MOUSE_SENSITIVITY,
                static_cast<float>(cam.lastMouseY - y) * MOUSE_SENSITIVITY);
    cam.lastMouseX = x;
    cam.lastMouseY = y;
}
