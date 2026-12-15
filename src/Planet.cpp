#include "Planet.h"
#include "Noise.h"
#include "Physics.h"
#include "Shapes.h"
#include "Textures.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

// Owner: Member 3 (3D Scene, Lighting & Camera)

namespace {
constexpr float PLANET_SPIN_DEG_PER_SEC = 1.5f;
constexpr float CLOUD_SPIN_DEG_PER_SEC = 2.3f;
constexpr float CLOUD_HEIGHT = 1.012f; // In planet radii.

constexpr int MOON_ORBIT_SEGMENTS = 120;
constexpr int HALO_SEGMENTS = 96;

constexpr int RING_BANDS = 90;
constexpr int RING_SEGMENTS = 128;
constexpr float RING_INNER_RADIUS = 1.35f; // In planet radii.
constexpr float RING_OUTER_RADIUS = 2.05f;

constexpr int DISK_BANDS = 60;
constexpr float DISK_INNER_RADIUS = 1.25f; // In black hole radii.
constexpr float DISK_OUTER_RADIUS = 2.90f;
constexpr float DISK_SPIN_DEG_PER_SEC = 30.0f;

// One circle of a glowing band around a body's visible edge.
struct HaloLayer {
    float radius; // Relative to the visible edge.
    float alpha;
};

struct Halo {
    Vec3 color;
    std::vector<HaloLayer> layers;
    bool isSunlit; // An atmosphere only shines where the sun reaches it.
};

Vec3 atmosphereColor(PlanetType type) {
    switch (type) {
    case PlanetType::GOLDEN_DESERT:
        return {0.95f, 0.70f, 0.38f};
    case PlanetType::RED_ROCK:
        return {0.85f, 0.50f, 0.36f};
    case PlanetType::OCEAN:
        return {0.35f, 0.62f, 1.00f};
    case PlanetType::GAS_GIANT:
        return {0.90f, 0.78f, 0.58f};
    case PlanetType::LAVA:
        return {1.00f, 0.32f, 0.12f};
    case PlanetType::ICE:
        return {0.62f, 0.85f, 1.00f};
    case PlanetType::TOXIC:
        return {0.70f, 0.95f, 0.30f};
    case PlanetType::ICE_GIANT:
        return {0.28f, 0.52f, 1.00f};
    case PlanetType::BLACK_HOLE:
        return {1.00f, 0.66f, 0.34f};
    }
    return {};
}

void drawTexturedSphere(GLuint texture, const Vec3& pos, float radius, float spinDeg) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPushMatrix();
    glTranslatef(pos.x, pos.y, pos.z);
    glRotatef(spinDeg, 0.0f, 1.0f, 0.0f);
    glScalef(radius, radius, radius);
    drawUnitSphere();
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);
}

// Adds city lights or lava using GL_LIGHT1, which shines from opposite the sun, so the glow
// appears only where the planet is dark.
void drawNightGlow(const Body& planet, GLuint texture, float spinDeg) {
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glDepthFunc(GL_LEQUAL);
    drawTexturedSphere(texture, planet.pos, planet.radius, spinDeg);
    glPopAttrib();
}

// A slightly larger, see-through sphere that turns faster than the ground.
void drawClouds(const Body& planet, GLuint texture, float spinDeg) {
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    drawTexturedSphere(texture, planet.pos, planet.radius * CLOUD_HEIGHT, spinDeg);
    glPopAttrib();
}

// Draws a glowing band around the body's visible edge, always facing the camera.
void drawHalo(const Body& planet, const Vec3& eye, const Halo& halo) {
    // From a finite distance the visible edge is a circle slightly nearer and smaller than the
    // planet's equator-sized one.
    const Vec3 toEye = eye - planet.pos;
    const float nearness = planet.radius / length(toEye);
    const Vec3 center = planet.pos + normalize(toEye) * (planet.radius * nearness);
    const float edgeRadius = planet.radius * std::sqrt(std::max(0.0f, 1.0f - nearness * nearness));
    const Vec3 axisA = normalize(cross(toEye, (std::fabs(normalize(toEye).y) < 0.9f)
                                                  ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f}));
    const Vec3 axisB = normalize(cross(axisA, toEye));

    beginGlow();
    glDisable(GL_DEPTH_TEST);
    for (std::size_t i = 0; i + 1 < halo.layers.size(); ++i) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int segment = 0; segment <= HALO_SEGMENTS; ++segment) {
            const float angle = 2.0f * PI_F * static_cast<float>(segment) / HALO_SEGMENTS;
            const Vec3 outward = axisA * std::cos(angle) + axisB * std::sin(angle);
            const float sunlight = halo.isSunlit ? smoothstep(-0.45f, 0.60f, dot(outward, SUN_DIRECTION)) : 1.0f;
            for (const HaloLayer& layer : {halo.layers[i], halo.layers[i + 1]}) {
                const Vec3 p = center + outward * (edgeRadius * layer.radius);
                glColor4f(halo.color.x, halo.color.y, halo.color.z, layer.alpha * sunlight);
                glVertex3f(p.x, p.y, p.z);
            }
        }
        glEnd();
    }
    endGlow();
}

void drawAtmosphere(const LevelData& level, const Vec3& eye) {
    static const std::vector<HaloLayer> layers = {
        {0.80f, 0.00f}, {0.93f, 0.16f}, {1.00f, 0.60f}, {1.015f, 0.42f}, {1.045f, 0.14f}, {1.11f, 0.00f}
    };
    drawHalo(level.planet, eye, {atmosphereColor(level.planetType), layers, true});
}

bool isInPlanetShadow(const Vec3& p) {
    const float alongSun = dot(p, SUN_DIRECTION);
    return alongSun < 0.0f && length(p - SUN_DIRECTION * alongSun) < 1.0f;
}

// Ice rings around a planet of radius 1, with gaps between bands and the planet's shadow on them.
GLuint compileIceRings() {
    const GLuint list = glGenLists(1);
    glNewList(list, GL_COMPILE);
    for (int band = 0; band < RING_BANDS; ++band) {
        const float t = static_cast<float>(band) / RING_BANDS;
        const float width = (RING_OUTER_RADIUS - RING_INNER_RADIUS) / RING_BANDS;
        const float radius = mix(RING_INNER_RADIUS, RING_OUTER_RADIUS, t);
        const float edgeFade = smoothstep(0.0f, 0.06f, t) * (1.0f - smoothstep(0.94f, 1.0f, t));
        const float mainGap = smoothstep(0.015f, 0.035f, std::fabs(t - 0.68f));
        const float density = std::clamp(0.55f + fractalNoise({t * 22.0f, 0.5f, 0.5f}, 4), 0.08f, 0.9f);

        glBegin(GL_TRIANGLE_STRIP);
        for (int segment = 0; segment <= RING_SEGMENTS; ++segment) {
            const float angle = 2.0f * PI_F * static_cast<float>(segment) / RING_SEGMENTS;
            const Vec3 outward{std::cos(angle), 0.0f, std::sin(angle)};
            const float light = isInPlanetShadow(outward * radius) ? 0.10f : 0.95f;
            glColor4f(0.90f * light, 0.82f * light, 0.68f * light, density * edgeFade * mainGap);
            glVertex3f(outward.x * radius, 0.0f, outward.z * radius);
            glVertex3f(outward.x * (radius + width), 0.0f, outward.z * (radius + width));
        }
        glEnd();
    }
    glEndList();
    return list;
}

void drawIceRings(const Body& planet) {
    static const GLuint list = compileIceRings();
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glPushMatrix();
    glTranslatef(planet.pos.x, planet.pos.y, planet.pos.z);
    glScalef(planet.radius, planet.radius, planet.radius);
    glCallList(list);
    glPopMatrix();
    glPopAttrib();
}

// Glowing gas spiraling into a black hole of radius 1, hottest (whitest) near the inner edge.
GLuint compileAccretionDisk() {
    const auto diskVertex = [](float t, float angle) {
        const float radius = mix(DISK_INNER_RADIUS, DISK_OUTER_RADIUS, t);
        const float swirl = angle + t * 5.0f; // Twists the streaks, because inner gas orbits faster.
        const float streaks = 0.55f + fractalNoise({std::cos(swirl) * 2.0f, t * 14.0f, std::sin(swirl) * 2.0f}, 5);
        const float edgeFade = smoothstep(0.0f, 0.05f, t) * (1.0f - smoothstep(0.35f, 1.0f, t));
        const Vec3 color = mix({1.0f, 0.88f, 0.68f}, {1.0f, 0.30f, 0.06f}, smoothstep(0.0f, 0.55f, t));
        glColor4f(color.x, color.y, color.z, std::clamp(streaks * 1.3f, 0.0f, 1.0f) * edgeFade);
        glVertex3f(radius * std::cos(angle), 0.0f, radius * std::sin(angle));
    };

    const GLuint list = glGenLists(1);
    glNewList(list, GL_COMPILE);
    for (int band = 0; band < DISK_BANDS; ++band) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int segment = 0; segment <= RING_SEGMENTS; ++segment) {
            const float angle = 2.0f * PI_F * static_cast<float>(segment) / RING_SEGMENTS;
            diskVertex(static_cast<float>(band) / DISK_BANDS, angle);
            diskVertex(static_cast<float>(band + 1) / DISK_BANDS, angle);
        }
        glEnd();
    }
    glEndList();
    return list;
}

// Black sphere, a bright ring of bent light around its edge, and the disk of hot gas.
void drawBlackHole(const Body& hole, const Vec3& eye, float seconds) {
    static const GLuint disk = compileAccretionDisk();
    static const std::vector<HaloLayer> bentLight = {
        {0.97f, 0.00f}, {1.00f, 0.95f}, {1.05f, 0.80f}, {1.14f, 0.30f}, {1.35f, 0.10f}, {1.90f, 0.00f}
    };

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glColor3f(0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(hole.pos.x, hole.pos.y, hole.pos.z);
    glScalef(hole.radius, hole.radius, hole.radius);
    drawUnitSphere();
    glPopMatrix();
    glPopAttrib();

    drawHalo(hole, eye, {atmosphereColor(PlanetType::BLACK_HOLE), bentLight, false});

    beginGlow();
    glPushMatrix();
    glTranslatef(hole.pos.x, hole.pos.y, hole.pos.z);
    glRotatef(-seconds * DISK_SPIN_DEG_PER_SEC, 0.0f, 1.0f, 0.0f);
    glScalef(hole.radius, hole.radius, hole.radius);
    glCallList(disk);
    glPopMatrix();
    endGlow();
}
} // namespace

void drawPlanet(const LevelData& level, const Vec3& eye, float seconds) {
    const Body& planet = level.planet;
    if (level.planetType == PlanetType::BLACK_HOLE) {
        drawBlackHole(planet, eye, seconds);
        return;
    }
    const PlanetTextures& textures = planetTextures(level.planetType);
    const float spinDeg = seconds * PLANET_SPIN_DEG_PER_SEC;

    glColor3f(1.0f, 1.0f, 1.0f);
    drawTexturedSphere(textures.surface, planet.pos, planet.radius, spinDeg);
    if (textures.nightGlow != 0) {
        drawNightGlow(planet, textures.nightGlow, spinDeg);
    }
    if (textures.clouds != 0) {
        drawClouds(planet, textures.clouds, seconds * CLOUD_SPIN_DEG_PER_SEC);
    }
    drawAtmosphere(level, eye);
    if (level.planetType == PlanetType::GAS_GIANT) {
        drawIceRings(planet);
    }
}

void drawMoonOrbit(const MoonConfig& moon) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.50f, 0.60f, 0.78f, 0.35f);

    // Sample computeMoonBody directly so the guide ring matches physics inclination identically.
    MoonConfig sample = moon;
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < MOON_ORBIT_SEGMENTS; ++i) {
        sample.initialAngle = 2.0f * PI_F * static_cast<float>(i) / MOON_ORBIT_SEGMENTS;
        const Vec3 point = computeMoonBody(sample, 0.0f).pos;
        glVertex3f(point.x, point.y, point.z);
    }
    glEnd();
    glPopAttrib();
}

void drawMoon(const MoonConfig& moon, float time) {
    const Body body = computeMoonBody(moon, time);
    // Like our own moon, it is tidally locked: one side always faces the planet.
    const float spinDeg = std::atan2(body.pos.x, body.pos.z) * RAD_TO_DEG;
    glColor3f(1.0f, 1.0f, 1.0f);
    drawTexturedSphere(moonTexture(), body.pos, body.radius, spinDeg);
}
