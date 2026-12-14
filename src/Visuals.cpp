#include "Visuals.h"

// Owner: Member 4 (3D Visuals, Rings, Trails & Hazards)

#include <GL/freeglut.h>
#include <cmath>
#include <cstddef>
#include <vector>

namespace {

constexpr float PI_F = 3.14159265358979f;
constexpr float DEG_TO_RAD = PI_F / 180.0f;
constexpr float RAD_TO_DEG = 180.0f / PI_F;

constexpr float TRAIL_MAX_AGE = 8.0f;
constexpr float TRAIL_POINT_SIZE = 5.0f;
constexpr float PREVIEW_POINT_SIZE = 3.5f;
constexpr float PREVIEW_END_GLOW_SIZE = 16.0f;
constexpr float PREVIEW_END_CORE_SIZE = 6.5f;

constexpr int STAR_COUNT = 420;
constexpr float STAR_SPHERE_RADIUS = 120.0f;

constexpr float RING_PULSE_SPEED = 6.0f;
constexpr int RING_TUBE_SLICES = 16;
constexpr int RING_SIDES = 36;

constexpr float ARROW_MIN_LENGTH = 1.2f;
constexpr float ARROW_MAX_LENGTH = 5.5f;

constexpr float ASTEROID_TUMBLE_BASE = 55.0f;
constexpr float ASTEROID_TUMBLE_STEP = 9.0f;

struct Star {
    Vec3 pos;
    float brightness;
};

const std::vector<Star>& starfield() {
    static std::vector<Star> stars;
    if (stars.empty()) {
        unsigned int seed = 20260517u;
        const auto nextRandom = [&seed]() {
            seed = seed * 1664525u + 1013904223u;
            return static_cast<float>((seed >> 8) & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu);
        };

        stars.reserve(STAR_COUNT);
        for (int i = 0; i < STAR_COUNT; ++i) {
            const float y = nextRandom() * 2.0f - 1.0f;
            const float angle = nextRandom() * 2.0f * PI_F;
            const float horizontal = std::sqrt((1.0f - y * y) > 0.0f ? (1.0f - y * y) : 0.0f);

            Star star;
            star.pos.x = STAR_SPHERE_RADIUS * horizontal * std::cos(angle);
            star.pos.y = STAR_SPHERE_RADIUS * y;
            star.pos.z = STAR_SPHERE_RADIUS * horizontal * std::sin(angle);
            star.brightness = 0.55f + 0.45f * nextRandom();
            stars.push_back(star);
        }
    }
    return stars;
}

const LevelData* currentLevel(const GameContext& ctx) {
    if (ctx.levels.empty()) {
        return nullptr;
    }
    int index = ctx.currentLevelIndex;
    if (index < 0 || index >= static_cast<int>(ctx.levels.size())) {
        index = 0;
    }
    return &ctx.levels[static_cast<size_t>(index)];
}

void rotateZTo(const Vec3& dir) {
    const Vec3 unit = normalize(dir);
    if (lengthSq(unit) < 1e-8f) {
        return;
    }

    const Vec3 zAxis{0.0f, 0.0f, 1.0f};
    const float cosine = clamp(dot(zAxis, unit), -1.0f, 1.0f);
    const Vec3 axis = cross(zAxis, unit);

    if (lengthSq(axis) < 1e-8f) {
        if (cosine < 0.0f) {
            glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        }
        return;
    }

    const float angleDeg = std::acos(cosine) * RAD_TO_DEG;
    glRotatef(angleDeg, axis.x, axis.y, axis.z);
}

void drawTube(float baseRadius, float topRadius, float height, int slices = 24) {
    GLUquadric* quadric = gluNewQuadric();
    if (quadric == nullptr) {
        return;
    }
    gluQuadricNormals(quadric, GLU_SMOOTH);
    gluQuadricDrawStyle(quadric, GLU_FILL);
    gluCylinder(quadric, baseRadius, topRadius, height, slices, 1);
    gluDeleteQuadric(quadric);
}

void beginGlowPoints(float pointSize) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POINT_BIT | GL_COLOR_BUFFER_BIT | GL_HINT_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glPointSize(pointSize);
}

void endGlowPoints() {
    glPopAttrib();
}

}

void drawStarfield() {
    const std::vector<Star>& stars = starfield();
    if (stars.empty()) {
        return;
    }

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POINT_BIT);
    glDisable(GL_LIGHTING);
    glPointSize(2.0f);

    glBegin(GL_POINTS);
    for (size_t i = 0; i < stars.size(); ++i) {
        const Star& star = stars[i];
        const float b = star.brightness;
        glColor3f(0.80f * b + 0.20f, 0.86f * b + 0.14f, b);
        glVertex3f(star.pos.x, star.pos.y, star.pos.z);
    }
    glEnd();

    glPopAttrib();
}

void drawSatellite(const GameContext& ctx) {
    const Vec3& p = ctx.satPos;
    const float radius = (ctx.satRadius > 0.0f) ? ctx.satRadius : 0.32f;

    glPushMatrix();
    glTranslatef(p.x, p.y, p.z);

    glColor3f(0.93f, 0.95f, 0.98f);
    glutSolidSphere(radius, 20, 16);

    glColor3f(0.16f, 0.32f, 0.62f);
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(static_cast<float>(side) * radius * 1.22f, 0.0f, 0.0f);
        glScalef(radius * 0.55f, radius * 0.08f, radius * 0.75f);
        glutSolidCube(1.0f);
        glPopMatrix();
    }

    if (ctx.burstTimer > 0.0f) {
        const Vec3 back = (lengthSq(ctx.satVel) > 1e-6f)
                              ? normalize(ctx.satVel) * -1.0f
                              : Vec3{-1.0f, 0.0f, 0.0f};
        const float flicker = 0.75f + 0.25f * std::sin(ctx.simTime * 42.0f);

        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_HINT_BIT | GL_DEPTH_BUFFER_BIT);
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        glPushMatrix();
        rotateZTo(back);
        glTranslatef(0.0f, 0.0f, radius * 0.55f);

        glColor4f(1.0f, 0.55f, 0.12f, 0.65f * flicker);
        drawTube(radius * 0.55f, 0.0f, radius * 1.9f * flicker, 18);

        glColor4f(1.0f, 0.90f, 0.55f, 0.85f * flicker);
        drawTube(radius * 0.24f, 0.0f, radius * 1.05f * flicker, 14);

        glPopMatrix();
        glPopAttrib();
    }

    glPopMatrix();
}

void drawCheckpoints(const GameContext& ctx) {
    const LevelData* level = currentLevel(ctx);
    if (level == nullptr || level->checkpoints.empty()) {
        return;
    }

    const float visualTime = (ctx.state == GameState::PAUSED)
                                 ? ctx.simTime
                                 : static_cast<float>(glutGet(GLUT_ELAPSED_TIME)) * 0.001f;
    const float pulse = 0.5f + 0.5f * std::sin(visualTime * RING_PULSE_SPEED);

    for (size_t i = 0; i < level->checkpoints.size(); ++i) {
        const Checkpoint& ring = level->checkpoints[i];
        const int index = static_cast<int>(i);
        const bool isNext = (index == ctx.nextCheckpoint);
        const bool isCleared = ring.passed || index < ctx.nextCheckpoint;

        float r = 0.90f;
        float g = 0.70f;
        float b = 0.20f;
        float scale = 1.0f;

        if (isNext) {
            r = 0.10f;
            g = 1.00f;
            b = 0.30f;
            scale = 1.0f + 0.06f * pulse;
        } else if (isCleared) {
            r = 0.20f;
            g = 0.70f;
            b = 0.90f;
        }

        const float tube = (ring.tubeRadius > 0.0f) ? ring.tubeRadius : 0.14f;
        const float ringRadius = (ring.radius > 0.0f) ? ring.radius : 1.4f;

        glPushMatrix();
        glTranslatef(ring.pos.x, ring.pos.y, ring.pos.z);
        rotateZTo(ring.normal);

        glColor3f(r, g, b);
        glPushMatrix();
        glScalef(scale, scale, 1.0f);
        glutSolidTorus(tube, ringRadius, RING_TUBE_SLICES, RING_SIDES);
        glPopMatrix();

        if (isNext) {
            glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_HINT_BIT | GL_DEPTH_BUFFER_BIT);
            glDisable(GL_LIGHTING);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);

            const float halo = 0.20f + 0.22f * pulse;
            glColor4f(0.15f, 1.0f, 0.35f, halo);
            glutSolidTorus(tube * 1.9f, ringRadius * scale, 10, RING_SIDES);

            glPopAttrib();
        }

        glPopMatrix();
    }
}

void drawTrail(const GameContext& ctx) {
    if (ctx.trailPoints.empty()) {
        return;
    }

    beginGlowPoints(TRAIL_POINT_SIZE);
    glBegin(GL_POINTS);
    for (size_t i = 0; i < ctx.trailPoints.size(); ++i) {
        const TrailPoint& point = ctx.trailPoints[i];
        const float age = clamp(point.age, 0.0f, TRAIL_MAX_AGE);
        const float life = 1.0f - age / TRAIL_MAX_AGE;

        glColor4f(0.45f + 0.45f * life, 0.85f, 1.0f, 0.95f * life);
        glVertex3f(point.pos.x, point.pos.y, point.pos.z);
    }
    glEnd();
    endGlowPoints();
}

void drawTrajectoryPreview(const GameContext& ctx) {
    if (ctx.state != GameState::AIMING || ctx.previewPoints.empty()) {
        return;
    }

    const size_t count = ctx.previewPoints.size();
    beginGlowPoints(PREVIEW_POINT_SIZE);
    glBegin(GL_POINTS);
    for (size_t i = 0; i < count; ++i) {
        const float t = (count > 1) ? static_cast<float>(i) / static_cast<float>(count - 1) : 0.0f;
        const Vec3& point = ctx.previewPoints[i];
        glColor4f(0.45f, 0.95f, 1.0f, 0.85f * (1.0f - t) + 0.15f);
        glVertex3f(point.x, point.y, point.z);
    }
    glEnd();
    endGlowPoints();

    const Vec3& tip = ctx.previewPoints.back();

    beginGlowPoints(PREVIEW_END_GLOW_SIZE);
    glBegin(GL_POINTS);
    glColor4f(1.0f, 0.70f, 0.16f, 0.30f);
    glVertex3f(tip.x, tip.y, tip.z);
    glEnd();
    endGlowPoints();

    beginGlowPoints(PREVIEW_END_CORE_SIZE);
    glBegin(GL_POINTS);
    glColor4f(1.0f, 0.95f, 0.72f, 1.0f);
    glVertex3f(tip.x, tip.y, tip.z);
    glEnd();
    endGlowPoints();
}

void drawLaunchArrow(const GameContext& ctx) {
    if (ctx.state != GameState::AIMING) {
        return;
    }

    const float yawRad = ctx.yawDeg * DEG_TO_RAD;
    const float pitchRad = ctx.pitchDeg * DEG_TO_RAD;

    Vec3 direction{
        std::cos(pitchRad) * std::cos(yawRad),
        std::sin(pitchRad),
        std::cos(pitchRad) * std::sin(yawRad)};
    direction = normalize(direction);
    if (lengthSq(direction) < 1e-8f) {
        return;
    }

    const float power = clamp(ctx.power, 0.0f, 1.0f);
    const float totalLength = ARROW_MIN_LENGTH + (ARROW_MAX_LENGTH - ARROW_MIN_LENGTH) * power;
    const float shaftLength = totalLength * 0.72f;
    const float headLength = totalLength - shaftLength;
    const float shaftRadius = 0.055f + 0.050f * power;

    float r = 0.90f;
    float g = 0.20f;
    float b = 0.15f;
    if (power < 0.5f) {
        const float t = power * 2.0f;
        r = 0.15f + 0.75f * t;
        g = 0.95f;
        b = 0.25f - 0.15f * t;
    } else {
        const float t = (power - 0.5f) * 2.0f;
        r = 0.90f;
        g = 0.95f - 0.75f * t;
        b = 0.10f;
    }

    const float startOffset = ctx.satRadius * 1.15f;

    glPushMatrix();
    glTranslatef(ctx.satPos.x, ctx.satPos.y, ctx.satPos.z);
    rotateZTo(direction);
    glTranslatef(0.0f, 0.0f, startOffset);

    glColor3f(r, g, b);
    drawTube(shaftRadius, shaftRadius, shaftLength);
    glTranslatef(0.0f, 0.0f, shaftLength);
    drawTube(shaftRadius * 2.3f, 0.0f, headLength);

    glPopMatrix();
}

void drawAsteroids(const GameContext& ctx) {
    const LevelData* level = currentLevel(ctx);
    if (level == nullptr || level->asteroids.empty()) {
        return;
    }

    for (size_t i = 0; i < level->asteroids.size(); ++i) {
        const Asteroid& asteroid = level->asteroids[i];

        Vec3 pos = asteroid.currentPos;
        if (lengthSq(pos) < 1e-6f) {
            const float angle = asteroid.initialAngle + ctx.simTime * asteroid.orbitSpeed;
            pos = Vec3{
                asteroid.orbitRadius * std::cos(angle),
                asteroid.yOffset,
                asteroid.orbitRadius * std::sin(angle)};
        }

        const float radius = (asteroid.radius > 0.0f) ? asteroid.radius : 0.45f;
        const float spin = asteroid.initialAngle * RAD_TO_DEG + static_cast<float>(i) * 37.0f;
        const float tumbleSpeed = ASTEROID_TUMBLE_BASE + static_cast<float>(i) * ASTEROID_TUMBLE_STEP;
        const float tumble = spin + ctx.simTime * tumbleSpeed;

        glPushMatrix();
        glTranslatef(pos.x, pos.y, pos.z);
        glRotatef(tumble, 0.35f, 1.0f, 0.2f);
        glRotatef(tumble * 0.62f, -0.8f, 0.25f, 0.55f);
        glScalef(1.0f, 0.82f, 0.92f);
        glColor3f(0.42f, 0.38f, 0.34f);
        glutSolidSphere(radius, 14, 12);
        glPopMatrix();
    }
}

