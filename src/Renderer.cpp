#include "Renderer.h"
#include "Physics.h"
#include "Visuals.h"
#include <GL/freeglut.h>
#include <cmath>
#include <cstddef>

// Owner: Member 3 (3D Scene, Lighting & Camera)

namespace {
constexpr float PI_F = 3.14159265358979323846f;
constexpr float DEG_TO_RAD = PI_F / 180.0f;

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

constexpr float MIN_CAMERA_DISTANCE = 5.0f;
constexpr float MAX_CAMERA_DISTANCE = 60.0f;
constexpr float ZOOM_STEP = 2.0f;
constexpr float SCROLL_ZOOM_STEP = 2.0f;

constexpr int MOON_ORBIT_SEGMENTS = 120;

const LevelData* activeLevel(const GameContext& ctx) {
    if (ctx.levels.empty() ||
        ctx.currentLevelIndex < 0 ||
        ctx.currentLevelIndex >= static_cast<int>(ctx.levels.size())) {
        return nullptr;
    }
    return &ctx.levels[static_cast<std::size_t>(ctx.currentLevelIndex)];
}

float wrapYawDeg(float deg) {
    float wrapped = std::fmod(deg + 180.0f, 360.0f);
    if (wrapped < 0.0f) {
        wrapped += 360.0f;
    }
    wrapped -= 180.0f;
    return (wrapped <= -180.0f) ? 180.0f : wrapped;
}

float clampPitchDeg(float deg) {
    return clamp(deg, MIN_PITCH_DEG, MAX_PITCH_DEG);
}

void cycleCameraMode(CameraState& cam) {
    switch (cam.mode) {
    case CameraMode::OVERVIEW:
        cam.mode = CameraMode::TOP_DOWN;
        cam.yawDeg = 0.0f;
        cam.pitchDeg = 90.0f;
        cam.distance = TOP_DOWN_DISTANCE;
        break;
    case CameraMode::TOP_DOWN:
        cam.mode = CameraMode::FOLLOW;
        cam.yawDeg = FOLLOW_YAW_DEG;
        cam.pitchDeg = FOLLOW_PITCH_DEG;
        cam.distance = FOLLOW_DISTANCE;
        break;
    case CameraMode::FOLLOW:
        cam.mode = CameraMode::OVERVIEW;
        cam.yawDeg = OVERVIEW_YAW_DEG;
        cam.pitchDeg = OVERVIEW_PITCH_DEG;
        cam.distance = OVERVIEW_DISTANCE;
        break;
    }
}

void applyCameraView(const GameContext& ctx, const LevelData* level, const CameraState& cam) {
    Vec3 target{0.0f, 0.0f, 0.0f};
    if (cam.mode == CameraMode::FOLLOW) {
        target = ctx.satPos;
    } else if (level != nullptr) {
        target = level->planet.pos;
    }

    const float yawRad = cam.yawDeg * DEG_TO_RAD;
    if (cam.mode == CameraMode::TOP_DOWN) {
        // Up defaults to (0, 0, -1) at yaw 0 to prevent gluLookAt gimbal lock looking straight down -Y.
        gluLookAt(target.x, target.y + cam.distance, target.z,
                  target.x, target.y, target.z,
                  -std::sin(yawRad), 0.0, -std::cos(yawRad));
        return;
    }

    const float pitchRad = clampPitchDeg(cam.pitchDeg) * DEG_TO_RAD;
    const float cosP = std::cos(pitchRad);
    const float eyeX = target.x + cam.distance * cosP * std::sin(yawRad);
    const float eyeY = target.y + cam.distance * std::sin(pitchRad);
    const float eyeZ = target.z + cam.distance * cosP * std::cos(yawRad);

    gluLookAt(eyeX, eyeY, eyeZ,
              target.x, target.y, target.z,
              0.0, 1.0, 0.0);
}

void drawPlanet(const Body& planet) {
    glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT);
    glPushMatrix();

    const GLfloat goldenSpecular[] = {0.95f, 0.84f, 0.45f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, goldenSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 48.0f);

    glTranslatef(planet.pos.x, planet.pos.y, planet.pos.z);
    glColor3f(0.95f, 0.72f, 0.18f);
    glutSolidSphere(planet.radius, 48, 36);

    glPopMatrix();
    glPopAttrib();
}

void drawMoonOrbit(const MoonConfig& moon) {
    if (!moon.enabled || moon.orbitRadius <= 0.0f) {
        return;
    }

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(1.2f);
    glColor4f(0.50f, 0.60f, 0.78f, 0.45f);

    // Sample computeMoonBody directly so the guide ring matches physics inclination identically.
    MoonConfig sample = moon;
    sample.orbitSpeed = 0.0f;

    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < MOON_ORBIT_SEGMENTS; ++i) {
        sample.initialAngle = 2.0f * PI_F * static_cast<float>(i) / static_cast<float>(MOON_ORBIT_SEGMENTS);
        const Vec3 point = computeMoonBody(sample, 0.0f).pos;
        glVertex3f(point.x, point.y, point.z);
    }
    glEnd();

    glPopAttrib();
}

void drawMoon(const MoonConfig& moon, float simTime) {
    if (!moon.enabled) {
        return;
    }

    const Body moonBody = computeMoonBody(moon, simTime);

    glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT);
    glPushMatrix();

    const GLfloat rockySpecular[] = {0.20f, 0.20f, 0.22f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, rockySpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 14.0f);

    glTranslatef(moonBody.pos.x, moonBody.pos.y, moonBody.pos.z);
    glColor3f(0.72f, 0.75f, 0.80f);
    glutSolidSphere(moonBody.radius, 28, 20);

    glPopMatrix();
    glPopAttrib();
}
} // namespace

void initOpenGL() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_NORMALIZE);

    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    const GLfloat defaultSpecular[] = {0.30f, 0.30f, 0.30f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, defaultSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 24.0f);

    const GLfloat ambientLight[] = {0.12f, 0.12f, 0.16f, 1.0f};
    const GLfloat diffuseLight[] = {1.00f, 0.96f, 0.88f, 1.0f};
    const GLfloat specularLight[] = {0.90f, 0.88f, 0.80f, 1.0f};
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specularLight);

    glClearColor(0.02f, 0.03f, 0.08f, 1.0f);
}

void reshapeViewport(int width, int height) {
    const int safeWidth = (width > 0) ? width : 1;
    const int safeHeight = (height > 0) ? height : 1;
    glViewport(0, 0, safeWidth, safeHeight);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    const double aspect = static_cast<double>(safeWidth) / static_cast<double>(safeHeight);
    gluPerspective(45.0, aspect, 0.5, 300.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void renderScene(const GameContext& ctx, const CameraState& cam) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    const LevelData* level = activeLevel(ctx);
    applyCameraView(ctx, level, cam);

    // Directional sun light (w = 0) set after gluLookAt so illumination stays fixed in world space.
    const GLfloat sunDirection[] = {25.0f, 20.0f, 30.0f, 0.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, sunDirection);

    drawStarfield();

    if (level != nullptr) {
        drawPlanet(level->planet);
        drawMoonOrbit(level->moon);
        drawMoon(level->moon, ctx.simTime);
    }

    drawCheckpoints(ctx);
    drawAsteroids(ctx);
    drawTrajectoryPreview(ctx);
    drawTrail(ctx);
    drawLaunchArrow(ctx);
    drawSatellite(ctx);
}

bool handleCameraKey(CameraState& cam, unsigned char key) {
    switch (key) {
    case 'c':
    case 'C':
        cycleCameraMode(cam);
        return true;
    case 'j':
    case 'J':
        cam.yawDeg = wrapYawDeg(cam.yawDeg - KEY_YAW_STEP_DEG);
        return true;
    case 'l':
    case 'L':
        cam.yawDeg = wrapYawDeg(cam.yawDeg + KEY_YAW_STEP_DEG);
        return true;
    case 'i':
    case 'I':
        if (cam.mode != CameraMode::TOP_DOWN) {
            cam.pitchDeg = clampPitchDeg(cam.pitchDeg + KEY_PITCH_STEP_DEG);
        }
        return true;
    case 'k':
    case 'K':
        if (cam.mode != CameraMode::TOP_DOWN) {
            cam.pitchDeg = clampPitchDeg(cam.pitchDeg - KEY_PITCH_STEP_DEG);
        }
        return true;
    case '+':
    case '=':
    cam.distance = clamp(
        cam.distance - ZOOM_STEP,
        MIN_CAMERA_DISTANCE,
        MAX_CAMERA_DISTANCE
    );
    return true;

   case '-':
   case '_':
    cam.distance = clamp(
        cam.distance + ZOOM_STEP,
        MIN_CAMERA_DISTANCE,
        MAX_CAMERA_DISTANCE
    );
    return true;

  case 'r':
  case 'R':
    cam.mode = CameraMode::OVERVIEW;
    cam.yawDeg = OVERVIEW_YAW_DEG;
    cam.pitchDeg = OVERVIEW_PITCH_DEG;
    cam.distance = OVERVIEW_DISTANCE;
    return true;
    
    
    default:
        return false;
    }
}

void handleCameraMouse(CameraState& cam, int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }
    if (state == GLUT_DOWN) {
        cam.isDragging = true;
        cam.lastMouseX = x;
        cam.lastMouseY = y;
    } else if (state == GLUT_UP) {
        cam.isDragging = false;
    }
}

void handleCameraMotion(CameraState& cam, int x, int y) {
    if (!cam.isDragging) {
        return;
    }

    const int deltaX = x - cam.lastMouseX;
    const int deltaY = y - cam.lastMouseY;

    cam.yawDeg = wrapYawDeg(cam.yawDeg + static_cast<float>(deltaX) * MOUSE_SENSITIVITY);
    if (cam.mode != CameraMode::TOP_DOWN) {
        cam.pitchDeg = clampPitchDeg(cam.pitchDeg - static_cast<float>(deltaY) * MOUSE_SENSITIVITY);
    }

    cam.lastMouseX = x;
    cam.lastMouseY = y;
}
void handleCameraScroll(CameraState& cam, int direction) {
    if (direction > 0) {
        cam.distance -= SCROLL_ZOOM_STEP;
    }
    else if (direction < 0) {
        cam.distance += SCROLL_ZOOM_STEP;
    }

    cam.distance = clamp(
        cam.distance,
        MIN_CAMERA_DISTANCE,
        MAX_CAMERA_DISTANCE
    );
}
void handleCameraScroll(CameraState& cam, int direction);
