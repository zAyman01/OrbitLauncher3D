#include "Renderer.h"
#include "Visuals.h"
#include <GL/freeglut.h>
#include <cmath>

// Owner: Member 3 (3D Scene, Lighting & Camera)

namespace {
constexpr float DEG_TO_RAD = 3.1415926535f / 180.0f;
}

void initOpenGL() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_NORMALIZE);

    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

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

    // Spherical camera orbit (TODO Member 3: add Top-Down, Follow, and mouse/J-L-I-K orbit)
    const float yawRad = cam.yawDeg * DEG_TO_RAD;
    const float pitchRad = cam.pitchDeg * DEG_TO_RAD;
    const float eyeX = cam.distance * std::cos(pitchRad) * std::sin(yawRad);
    const float eyeY = cam.distance * std::sin(pitchRad);
    const float eyeZ = cam.distance * std::cos(pitchRad) * std::cos(yawRad);

    gluLookAt(eyeX, eyeY, eyeZ, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0);

    const GLfloat sunPos[] = {25.0f, 20.0f, 30.0f, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, sunPos);

    drawStarfield();

    // Lit golden 3D test planet (Phase 1 sanity check)
    if (!ctx.levels.empty()) {
        const Body& planet = ctx.levels[ctx.currentLevelIndex].planet;
        glPushMatrix();
        glTranslatef(planet.pos.x, planet.pos.y, planet.pos.z);
        glColor3f(0.95f, 0.72f, 0.18f);
        glutSolidSphere(planet.radius, 48, 36);
        glPopMatrix();
    }

    // TODO (Member 3): Render orbiting moon and orbital guide ring when moon.enabled is true.

    drawCheckpoints(ctx);
    drawAsteroids(ctx);
    drawTrajectoryPreview(ctx);
    drawTrail(ctx);
    drawLaunchArrow(ctx);
    drawSatellite(ctx);
}
