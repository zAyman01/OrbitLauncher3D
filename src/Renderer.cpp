#include "Renderer.h"
#include "Visuals.h"
#include <GL/freeglut.h>
#include <cmath>

// Owner: Member 3 (3D Scene, Lighting & Camera)

namespace {
constexpr float PI_F = 3.1415926535f;
constexpr float DEG_TO_RAD = PI_F / 180.0f;
}
void drawMoonOrbit(const Body& planet, const MoonConfig& moon)
{
    if (!moon.enabled)
        return;
    
    glPushMatrix();

    glTranslatef(
        planet.pos.x,
        planet.pos.y,
        planet.pos.z
    );

    glRotatef(moon.inclinationDeg, 1.0f, 0.0f, 0.0f);

    GLboolean lightingWasEnabled = glIsEnabled(GL_LIGHTING);
    glDisable(GL_LIGHTING);
    glColor3f(0.45f, 0.55f, 0.75f);

    glBegin(GL_LINE_LOOP);

    for (int i = 0; i < 120; i++)
    {
        float angle = 2.0f * PI_F * i / 120.0f;

        float x = moon.orbitRadius * std::cos(angle);
        float z = moon.orbitRadius * std::sin(angle);

        glVertex3f(x, 0.0f, z);
    }

    glEnd();

    if (lightingWasEnabled){
    glEnable(GL_LIGHTING);
    }
   else{
    glDisable(GL_LIGHTING);
   }
    glPopMatrix();
}

void drawMoon(const Body& planet, const MoonConfig& moon, float simTime)
{
    if (!moon.enabled)
        return;

    float angle = moon.initialAngle + simTime * moon.orbitSpeed;

    float inclination = moon.inclinationDeg * DEG_TO_RAD;

    float localX = moon.orbitRadius * std::cos(angle);
    float localZ = moon.orbitRadius * std::sin(angle);

    Vec3 moonPos{
        planet.pos.x + localX,
        planet.pos.y - localZ * std::sin(inclination),
        planet.pos.z + localZ * std::cos(inclination)
    };

    glPushMatrix();

    glTranslatef(moonPos.x, moonPos.y, moonPos.z);

    glColor3f(0.72f, 0.75f, 0.82f);

    glutSolidSphere(moon.radius, 32, 24);

    glPopMatrix();
}
void initOpenGL() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_NORMALIZE);

    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    const GLfloat materialSpecular[] = {
    0.9f, 0.9f, 0.9f, 1.0f
    };

    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, materialSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 64.0f);

    const GLfloat ambientLight[]  = {0.18f, 0.18f, 0.22f, 1.0f};
    const GLfloat diffuseLight[]  = {1.00f, 0.96f, 0.88f, 1.0f};
    const GLfloat specularLight[] = {0.85f, 0.85f, 0.80f, 1.0f};
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specularLight);

    glClearColor(0.02f, 0.03f, 0.08f, 1.0f);
}

void reshapeViewport(int width, int height) {
    if (height <= 0) {
        height = 1;
    }
    glViewport(0, 0, width, height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    const double aspect = static_cast<double>(width) / static_cast<double>(height);
    gluPerspective(45.0, aspect, 0.5, 300.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}


void renderScene(const GameContext& ctx, const CameraState& cam) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Get current level safely
    const LevelData* level = nullptr;

    if (!ctx.levels.empty() &&
        ctx.currentLevelIndex >= 0 &&
        ctx.currentLevelIndex < static_cast<int>(ctx.levels.size())) {
        level = &ctx.levels[ctx.currentLevelIndex];
    }

    // Camera target
    Vec3 target{0.0f, 0.0f, 0.0f};

    if (level != nullptr) {
        target = level->planet.pos;
    }

    // Camera settings
    float yaw = cam.yawDeg;
    float pitch = cam.pitchDeg;
    float distance = cam.distance;

    // Select camera mode
    switch (cam.mode) {
    case CameraMode::OVERVIEW:
        // Look at the planet from a distance
        break;

    case CameraMode::TOP_DOWN:
        // Look down at the scene
        pitch = 85.0f;
        distance = 30.0f;
        break;

    case CameraMode::FOLLOW:
        // Follow the satellite
        target = ctx.satPos;
        distance = 12.0f;
        break;
    }

    // Convert camera angles to radians
    const float yawRad = yaw * DEG_TO_RAD;
    const float pitchRad = pitch * DEG_TO_RAD;

    // Calculate camera position relative to target
    const float eyeX =
        target.x + distance * std::cos(pitchRad) * std::sin(yawRad);

    const float eyeY =
        target.y + distance * std::sin(pitchRad);

    const float eyeZ =
        target.z + distance * std::cos(pitchRad) * std::cos(yawRad);

    gluLookAt(
        eyeX, eyeY, eyeZ,
        target.x, target.y, target.z,
        0.0f, 1.0f, 0.0f
    );

    // Sun light position
    const GLfloat sunPos[] = {
        25.0f, 20.0f, 30.0f, 1.0f
    };

    glLightfv(GL_LIGHT0, GL_POSITION, sunPos);

    // Draw 3D starfield
    drawStarfield();

    // Draw planet and moon
    if (level != nullptr) {
        const Body& planet = level->planet;

        glPushMatrix();
        glTranslatef(
            planet.pos.x,
            planet.pos.y,
            planet.pos.z
        );

        glColor3f(0.95f, 0.72f, 0.18f);
        glutSolidSphere(planet.radius, 48, 36);
        glPopMatrix();

        drawMoonOrbit(planet, level->moon);
        drawMoon(planet, level->moon, ctx.simTime);
    }

    // Draw game objects
    drawCheckpoints(ctx);
    drawAsteroids(ctx);
    drawTrajectoryPreview(ctx);
    drawTrail(ctx);
    drawLaunchArrow(ctx);
    drawSatellite(ctx);
}
