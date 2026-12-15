#include "Visuals.h"
#include "Physics.h"
#include "Shapes.h"
#include "Textures.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <random>
#include <vector>

// Owner: Member 4 (3D Visuals, Rings, Trails & Hazards)

namespace {
constexpr float TRAIL_POINT_SIZE = 5.0f;
constexpr float PREVIEW_POINT_SIZE = 3.5f;

constexpr int STAR_COUNT = 1800;
constexpr float STAR_SPHERE_RADIUS = 140.0f;

constexpr float RING_PULSE_SPEED = 6.0f;
constexpr int RING_TUBE_SLICES = 16;
constexpr int RING_SIDES = 36;

constexpr float ARROW_MIN_LENGTH = 1.2f;
constexpr float ARROW_MAX_LENGTH = 5.5f;
constexpr float ARROW_START = 0.95f; // Just ahead of the ship's nose.

constexpr float ASTEROID_TUMBLE_BASE = 25.0f;
constexpr float ASTEROID_TUMBLE_STEP = 7.0f;

constexpr int DEBRIS_COUNT = 90;
constexpr float EXPLOSION_SECONDS = 1.6f;

// Star positions and colors, compiled once. The fixed seed keeps the sky identical on every run.
GLuint compileStars() {
    std::mt19937 random(20260517u);
    const auto nextRandom = [&random]() {
        return static_cast<float>(random()) / static_cast<float>(std::mt19937::max());
    };

    const GLuint list = glGenLists(1);
    glNewList(list, GL_COMPILE);
    for (int i = 0; i < STAR_COUNT; ++i) {
        const float y = nextRandom() * 2.0f - 1.0f;
        const float angle = nextRandom() * 2.0f * PI_F;
        const float horizontal = std::sqrt(1.0f - y * y);
        const Vec3 pos = Vec3{horizontal * std::cos(angle), y, horizontal * std::sin(angle)} * STAR_SPHERE_RADIUS;

        // Raising to a power makes bright stars rare, as in the real sky.
        const float brightness = std::pow(nextRandom(), 5.0f);
        const Vec3 color = mix({1.0f, 0.80f, 0.62f}, {0.72f, 0.82f, 1.0f}, nextRandom()) * mix(0.28f, 1.0f, brightness);
        glPointSize(mix(1.0f, 3.2f, brightness));
        glBegin(GL_POINTS);
        glColor3f(color.x, color.y, color.z);
        glVertex3f(pos.x, pos.y, pos.z);
        glEnd();
    }
    glEndList();
    return list;
}

// Green at low power, yellow at half, red at full.
void setPowerColor(float power) {
    if (power < 0.5f) {
        const float t = power * 2.0f;
        glColor3f(0.15f + 0.75f * t, 0.95f, 0.25f - 0.15f * t);
    } else {
        const float t = (power - 0.5f) * 2.0f;
        glColor3f(0.90f, 0.95f - 0.75f * t, 0.10f);
    }
}

void drawNextRing(const Checkpoint& ring) {
    const float seconds = secondsSinceStart();
    const float pulse = 0.5f + 0.5f * std::sin(seconds * RING_PULSE_SPEED);
    const float radius = ring.radius * (1.0f + 0.06f * pulse);

    glColor3f(0.10f, 1.00f, 0.30f);
    glutSolidTorus(ring.tubeRadius, radius, RING_TUBE_SLICES, RING_SIDES);

    beginGlow();
    glColor4f(0.15f, 1.0f, 0.35f, 0.20f + 0.22f * pulse);
    glutSolidTorus(ring.tubeRadius * 1.9f, radius, 10, RING_SIDES);
    endGlow();
}

// Evenly spread directions for explosion debris (a Fibonacci spiral over a sphere).
Vec3 debrisDirection(int index) {
    const float y = 1.0f - 2.0f * (static_cast<float>(index) + 0.5f) / DEBRIS_COUNT;
    const float angle = static_cast<float>(index) * 2.39996f; // The golden angle in radians.
    const float horizontal = std::sqrt(1.0f - y * y);
    return {horizontal * std::cos(angle), y, horizontal * std::sin(angle)};
}
} // namespace

void drawStarfield() {
    static const GLuint list = compileStars();
    glPushAttrib(GL_POINT_BIT | GL_CURRENT_BIT);
    glCallList(list);
    glPopAttrib();
}

void drawExplosion(const GameContext& ctx) {
    const float t = ctx.stateTime / EXPLOSION_SECONDS;
    if (t >= 1.0f) {
        return;
    }
    const float fade = 1.0f - t;
    beginGlow();
    drawGlow(ctx.satPos, 1.0f + 4.0f * t, {1.0f, 0.55f, 0.20f}, fade * fade);
    drawGlow(ctx.satPos, 1.6f * fade, {1.0f, 0.95f, 0.85f}, fade);
    for (int i = 0; i < DEBRIS_COUNT; ++i) {
        const float speed = 1.0f + 2.5f * static_cast<float>(i * 37 % DEBRIS_COUNT) / DEBRIS_COUNT;
        const Vec3 pos = ctx.satPos + debrisDirection(i) * (speed * std::sqrt(t));
        drawGlow(pos, 0.16f, {1.0f, 0.65f, 0.28f}, fade);
    }
    endGlow();
}

void drawFuelCells(const GameContext& ctx) {
    const float seconds = secondsSinceStart();
    for (const FuelCell& cell : currentLevel(ctx).fuelCells) {
        if (cell.collected) {
            continue;
        }
        glPushMatrix();
        glTranslatef(cell.pos.x, cell.pos.y, cell.pos.z);
        glRotatef(seconds * 70.0f, 0.2f, 1.0f, 0.1f);
        glScalef(0.24f, 0.36f, 0.24f);
        glColor3f(0.35f, 0.85f, 1.0f);
        glutSolidOctahedron();
        glPopMatrix();

        beginGlow();
        drawGlow(cell.pos, 1.0f, {0.25f, 0.70f, 1.0f}, 0.55f);
        endGlow();
    }
}

void drawCheckpoints(const GameContext& ctx) {
    const std::vector<Checkpoint>& rings = currentLevel(ctx).checkpoints;
    for (std::size_t i = 0; i < rings.size(); ++i) {
        const Checkpoint& ring = rings[i];

        glPushMatrix();
        glTranslatef(ring.pos.x, ring.pos.y, ring.pos.z);
        rotateZTo(ring.normal);
        if (static_cast<int>(i) == ctx.nextCheckpoint) {
            drawNextRing(ring);
        } else {
            if (ring.passed) {
                glColor3f(0.20f, 0.70f, 0.90f);
            } else {
                glColor3f(0.90f, 0.70f, 0.20f);
            }
            glutSolidTorus(ring.tubeRadius, ring.radius, RING_TUBE_SLICES, RING_SIDES);
        }
        glPopMatrix();
    }
}

void drawTrail(const GameContext& ctx) {
    beginGlow();
    glPointSize(TRAIL_POINT_SIZE);
    glBegin(GL_POINTS);
    for (const TrailPoint& point : ctx.trailPoints) {
        const float life = 1.0f - (ctx.simTime - point.createdAt) / TRAIL_LIFETIME;
        glColor4f(0.45f + 0.45f * life, 0.85f, 1.0f, 0.95f * life);
        glVertex3f(point.pos.x, point.pos.y, point.pos.z);
    }
    glEnd();
    endGlow();
}

void drawTrajectoryPreview(const GameContext& ctx) {
    const std::vector<Vec3>& points = ctx.previewPoints;
    if (ctx.state != GameState::AIMING || points.empty()) {
        return;
    }

    beginGlow();
    glPointSize(PREVIEW_POINT_SIZE);
    glBegin(GL_POINTS);
    for (std::size_t i = 0; i < points.size(); ++i) {
        const float progress = static_cast<float>(i) / static_cast<float>(points.size());
        glColor4f(0.45f, 0.95f, 1.0f, 1.0f - 0.85f * progress);
        glVertex3f(points[i].x, points[i].y, points[i].z);
    }
    glEnd();

    drawGlow(points.back(), 0.7f, {1.0f, 0.72f, 0.30f}, 0.9f);
    endGlow();
}

void drawLaunchArrow(const GameContext& ctx) {
    if (ctx.state != GameState::AIMING) {
        return;
    }

    const float totalLength = ARROW_MIN_LENGTH + (ARROW_MAX_LENGTH - ARROW_MIN_LENGTH) * ctx.power;
    const float shaftLength = totalLength * 0.72f;
    const float shaftRadius = 0.030f + 0.030f * ctx.power;

    glPushMatrix();
    glTranslatef(ctx.satPos.x, ctx.satPos.y, ctx.satPos.z);
    rotateZTo(aimDirection(ctx));
    glTranslatef(0.0f, 0.0f, ARROW_START);

    setPowerColor(ctx.power);
    glutSolidCylinder(shaftRadius, shaftLength, 24, 1);
    glTranslatef(0.0f, 0.0f, shaftLength);
    glutSolidCone(shaftRadius * 3.0f, totalLength - shaftLength, 24, 1);

    glPopMatrix();
}

void drawAsteroids(const GameContext& ctx) {
    const float time = drawnTime(ctx);
    const std::vector<Asteroid>& asteroids = currentLevel(ctx).asteroids;

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, rockTexture());
    glColor3f(0.90f, 0.88f, 0.86f);
    for (std::size_t i = 0; i < asteroids.size(); ++i) {
        const Asteroid& asteroid = asteroids[i];
        const float index = static_cast<float>(i);
        const Vec3 pos = computeAsteroidPos(asteroid, time);
        // Offset the start angle and speed per rock so they do not tumble in unison.
        const float tumbleDeg = asteroid.initialAngle * RAD_TO_DEG + index * 37.0f +
                                time * (ASTEROID_TUMBLE_BASE + index * ASTEROID_TUMBLE_STEP);

        glPushMatrix();
        glTranslatef(pos.x, pos.y, pos.z);
        glRotatef(tumbleDeg, 0.35f, 1.0f, 0.2f);
        glRotatef(tumbleDeg * 0.62f, -0.8f, 0.25f, 0.55f);
        glScalef(asteroid.radius, asteroid.radius, asteroid.radius);
        drawUnitRock(static_cast<int>(i));
        glPopMatrix();
    }
    glDisable(GL_TEXTURE_2D);
}
