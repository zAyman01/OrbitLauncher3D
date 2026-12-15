#include "Renderer.h"
#include "Planet.h"
#include "Shapes.h"
#include "Spacecraft.h"
#include "Textures.h"
#include "Visuals.h"
#include <GL/freeglut.h>

// Owner: Member 3 (3D Scene, Lighting & Camera)

namespace {
constexpr float SKY_RADIUS = 150.0f;

void setLightDirection(GLenum light, const Vec3& direction) {
    const GLfloat position[] = {direction.x, direction.y, direction.z, 0.0f}; // w = 0: infinitely far.
    glLightfv(light, GL_POSITION, position);
}

// Stars, Milky Way, and sun. They move with the camera, as if endlessly far away.
void drawSky(const Vec3& eye) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_TEXTURE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glPushMatrix();
    glTranslatef(eye.x, eye.y, eye.z);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, milkyWayTexture());
    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glScalef(SKY_RADIUS, SKY_RADIUS, SKY_RADIUS);
    drawUnitSphere();
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);

    drawStarfield();

    const Vec3 sun = SUN_DIRECTION * SKY_RADIUS;
    beginGlow();
    drawGlow(sun, 70.0f, {1.0f, 0.72f, 0.42f}, 0.45f);
    drawGlow(sun, 22.0f, {1.0f, 0.90f, 0.72f}, 1.0f);
    drawGlow(sun, 12.0f, {1.0f, 1.0f, 1.0f}, 1.0f);
    endGlow();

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

    // Space has no air to scatter light, so shadows are nearly black.
    const GLfloat noLight[] = {0.0f, 0.0f, 0.0f, 1.0f};
    const GLfloat faintLight[] = {0.07f, 0.07f, 0.09f, 1.0f};
    const GLfloat sunlight[] = {1.25f, 1.20f, 1.10f, 1.0f};
    const GLfloat whiteLight[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, noLight);
    glLightfv(GL_LIGHT0, GL_AMBIENT, faintLight);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, sunlight);
    glLightfv(GL_LIGHT0, GL_SPECULAR, whiteLight);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, whiteLight); // Only used for the planets' night glow.

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    createTextures();
}

void reshapeViewport(int width, int height) {
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, static_cast<double>(width) / static_cast<double>(height), 0.5, 300.0);
    glMatrixMode(GL_MODELVIEW);
}

void renderScene(const GameContext& ctx, const CameraState& cam) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    const Vec3 eye = applyCamera(cam);

    // Set after the camera so the sun stays fixed in the world instead of following the view.
    setLightDirection(GL_LIGHT0, SUN_DIRECTION);
    setLightDirection(GL_LIGHT1, SUN_DIRECTION * -1.0f);

    // Solid bodies first, see-through glows later, so glows blend with what is behind them.
    const LevelData& level = currentLevel(ctx);
    drawSky(eye);
    drawPlanet(level, eye, secondsSinceStart());
    for (const MoonConfig& moon : level.moons) {
        drawMoon(moon, drawnTime(ctx));
    }
    if (isSceneryOnly(ctx)) {
        return;
    }

    for (const MoonConfig& moon : level.moons) {
        drawMoonOrbit(moon);
    }
    drawAsteroids(ctx);
    drawCheckpoints(ctx);
    drawFuelCells(ctx);
    drawTrajectoryPreview(ctx);
    drawTrail(ctx);
    drawLaunchArrow(ctx);
    if (ctx.state == GameState::CRASHED) {
        drawExplosion(ctx);
    } else {
        drawSpacecraft(ctx);
    }
}
