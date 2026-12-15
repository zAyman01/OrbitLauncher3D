#include "Textures.h"
#include "Math3D.h"
#include "Noise.h"
#include "Shapes.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <thread>
#include <vector>

// Owner: Member 3 (3D Scene, Lighting & Camera)

namespace {
constexpr int MAP_WIDTH = 1024;
constexpr int MAP_HEIGHT = 512;
constexpr int GLOW_SIZE = 128;
constexpr int HULL_SIZE = 512;
constexpr std::size_t PLANET_TYPE_COUNT = static_cast<std::size_t>(PlanetType::BLACK_HOLE) + 1;

struct Texel {
    Vec3 color;
    float alpha = 1.0f;
};

// A painter gives the color of the sphere in direction `p` (a unit vector; +Y is the north pole).
using Painter = Texel (*)(const Vec3& p);
using HeightMap = float (*)(const Vec3& p);

std::array<PlanetTextures, PLANET_TYPE_COUNT> g_planets;
GLuint g_moon = 0;
GLuint g_rock = 0;
GLuint g_milkyWay = 0;
GLuint g_hull = 0;
GLuint g_glow = 0;

GLubyte toByte(float channel) {
    return static_cast<GLubyte>(std::clamp(channel, 0.0f, 1.0f) * 255.0f);
}

void storeTexel(std::vector<GLubyte>& pixels, std::size_t index, const Texel& texel) {
    pixels[index * 4 + 0] = toByte(texel.color.x);
    pixels[index * 4 + 1] = toByte(texel.color.y);
    pixels[index * 4 + 2] = toByte(texel.color.z);
    pixels[index * 4 + 3] = toByte(texel.alpha);
}

GLuint uploadTexture(const std::vector<GLubyte>& pixels, int width, int height, GLint wrap) {
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGBA, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    return texture;
}

// Asks the painter for the color of every pixel in a band of rows.
void paintRows(Painter paint, int firstRow, int lastRow, std::vector<GLubyte>& pixels) {
    for (int row = firstRow; row < lastRow; ++row) {
        const float v = (static_cast<float>(row) + 0.5f) / MAP_HEIGHT;
        for (int column = 0; column < MAP_WIDTH; ++column) {
            const float u = (static_cast<float>(column) + 0.5f) / MAP_WIDTH;
            storeTexel(pixels, static_cast<std::size_t>(row * MAP_WIDTH + column), paint(sphereDirection(u, v)));
        }
    }
}

// Each CPU core paints its own band of rows, which keeps startup short.
GLuint paintSphere(Painter paint) {
    std::vector<GLubyte> pixels(static_cast<std::size_t>(MAP_WIDTH * MAP_HEIGHT * 4));
    const int threadCount = static_cast<int>(std::max(1u, std::thread::hardware_concurrency()));

    std::vector<std::thread> threads;
    for (int i = 0; i < threadCount; ++i) {
        threads.emplace_back(paintRows, paint, MAP_HEIGHT * i / threadCount,
                             MAP_HEIGHT * (i + 1) / threadCount, std::ref(pixels));
    }
    for (std::thread& thread : threads) {
        thread.join();
    }
    return uploadTexture(pixels, MAP_WIDTH, MAP_HEIGHT, GL_REPEAT);
}

// White spot whose opacity fades from the center to the edge.
GLuint paintGlow() {
    std::vector<GLubyte> pixels(static_cast<std::size_t>(GLOW_SIZE * GLOW_SIZE * 4));
    const float center = (GLOW_SIZE - 1) * 0.5f;
    for (int y = 0; y < GLOW_SIZE; ++y) {
        for (int x = 0; x < GLOW_SIZE; ++x) {
            const float r = std::hypot(static_cast<float>(x) - center, static_cast<float>(y) - center) / center;
            const float falloff = std::max(0.0f, 1.0f - r);
            storeTexel(pixels, static_cast<std::size_t>(y * GLOW_SIZE + x),
                       {{1.0f, 1.0f, 1.0f}, falloff * falloff * falloff});
        }
    }
    return uploadTexture(pixels, GLOW_SIZE, GLOW_SIZE, GL_CLAMP);
}

// White plates of slightly different shades with dark gaps, an orange band, and a dirty tail.
Texel paintHullPoint(float u, float v) {
    constexpr float PLATES_AROUND = 12.0f;
    constexpr float PLATES_ALONG = 11.0f;
    const float row = std::floor(v * PLATES_ALONG);
    const float across = u * PLATES_AROUND + (std::fmod(row, 2.0f) * 0.5f); // Staggered like bricks.
    const float column = std::fmod(std::floor(across), PLATES_AROUND);
    const float edgeU = std::fabs(across - std::floor(across) - 0.5f);
    const float edgeV = std::fabs(v * PLATES_ALONG - row - 0.5f);
    const float gap = smoothstep(0.470f, 0.492f, std::max(edgeU, edgeV));

    const bool isOrangeBand = row == 7.0f;
    const Vec3 paint = isOrangeBand ? Vec3{0.95f, 0.42f, 0.10f} : Vec3{0.88f, 0.89f, 0.92f};
    const float plateShade = 1.0f + 0.35f * fractalNoise({column * 3.7f + 0.5f, row * 5.3f + 0.5f, 0.5f}, 2);
    const float soot = smoothstep(0.30f, 0.0f, v) * 0.5f;
    return {paint * (plateShade * (1.0f - 0.65f * gap) * (1.0f - soot))};
}

GLuint paintHull() {
    std::vector<GLubyte> pixels(static_cast<std::size_t>(HULL_SIZE * HULL_SIZE * 4));
    for (int y = 0; y < HULL_SIZE; ++y) {
        for (int x = 0; x < HULL_SIZE; ++x) {
            storeTexel(pixels, static_cast<std::size_t>(y * HULL_SIZE + x),
                       paintHullPoint(static_cast<float>(x) / HULL_SIZE, static_cast<float>(y) / HULL_SIZE));
        }
    }
    return uploadTexture(pixels, HULL_SIZE, HULL_SIZE, GL_REPEAT);
}

// Fakes relief by brightening slopes that face west, the side the sun shines from.
float reliefShade(HeightMap height, const Vec3& p, float strength) {
    const Vec3 east = normalize(cross({0.0f, 1.0f, 0.0f}, p));
    const float rise = height(p + east * 0.006f) - height(p);
    return std::clamp(1.0f + rise * strength, 0.45f, 1.5f);
}

// --- Golden desert: dunes and darker rock plains ---

float desertHeight(const Vec3& p) {
    const Vec3 warp = p * 2.2f + Vec3{1.0f, 1.0f, 1.0f} * (fractalNoise(p * 3.0f, 3) * 0.25f);
    return fractalNoise(warp, 7);
}

Texel paintDesert(const Vec3& p) {
    const float height = desertHeight(p);
    const float dunes = fractalNoise({p.x * 9.0f, p.y * 26.0f, p.z * 9.0f}, 4);
    Vec3 color = mix({0.40f, 0.23f, 0.08f}, {0.86f, 0.60f, 0.22f}, smoothstep(-0.35f, 0.15f, height));
    color = mix(color, {1.00f, 0.86f, 0.52f}, smoothstep(0.10f, 0.55f, height + dunes * 0.3f));
    return {color * reliefShade(desertHeight, p, 9.0f)};
}

// --- Red rock: rust plains, dark basalt, craters, and polar ice ---

float redRockHeight(const Vec3& p) {
    return fractalNoise(p * 2.4f, 7) + craterHeight(p * 5.0f) * 0.35f;
}

Texel paintRedRock(const Vec3& p) {
    const float tone = fractalNoise(p * 1.6f + Vec3{7.0f, 0.0f, 3.0f}, 6);
    Vec3 color = mix({0.27f, 0.13f, 0.09f}, {0.72f, 0.34f, 0.17f}, smoothstep(-0.30f, 0.10f, tone));
    color = mix(color, {0.87f, 0.57f, 0.36f}, smoothstep(0.10f, 0.50f, tone));
    color = color * reliefShade(redRockHeight, p, 8.0f);
    const float ice = smoothstep(0.88f, 0.92f, std::fabs(p.y) + fractalNoise(p * 6.0f, 4) * 0.08f);
    return {mix(color, {0.93f, 0.94f, 0.96f}, ice)};
}

// --- Ocean world: seas, continents, ice caps, clouds, and city lights ---

float oceanWorldHeight(const Vec3& p) {
    return fractalNoise(p * 1.7f + Vec3{4.2f, 1.3f, 8.8f}, 8);
}

Texel paintOceanWorld(const Vec3& p) {
    const float height = oceanWorldHeight(p);
    const float latitude = std::fabs(p.y);

    const Vec3 sea = mix({0.01f, 0.05f, 0.17f}, {0.05f, 0.30f, 0.42f}, smoothstep(-0.18f, 0.04f, height));
    const float dryness = smoothstep(-0.10f, 0.25f, fractalNoise(p * 2.6f, 5) + 0.35f - latitude * 0.8f);
    Vec3 land = mix({0.10f, 0.25f, 0.07f}, {0.66f, 0.53f, 0.31f}, dryness);
    land = mix(land, {0.40f, 0.34f, 0.28f}, smoothstep(0.22f, 0.42f, height));
    land = land * reliefShade(oceanWorldHeight, p, 10.0f);

    const Vec3 ground = mix(sea, land, smoothstep(0.035f, 0.050f, height));
    const float ice = smoothstep(0.80f, 0.87f, latitude + fractalNoise(p * 5.0f, 5) * 0.15f);
    return {mix(ground, {0.92f, 0.95f, 0.98f}, ice)};
}

Texel paintClouds(const Vec3& p) {
    const Vec3 swirl = p * 2.0f + Vec3{1.0f, 0.4f, 1.0f} * (fractalNoise(p * 2.0f, 4) * 0.9f);
    const float density = fractalNoise({swirl.x, swirl.y * 2.2f, swirl.z}, 7);
    return {{1.0f, 1.0f, 1.0f}, smoothstep(0.02f, 0.42f, density) * 0.92f};
}

Texel paintCityLights(const Vec3& p) {
    const bool isHabitable = oceanWorldHeight(p) > 0.06f && std::fabs(p.y) < 0.75f;
    const float region = smoothstep(-0.1f, 0.2f, fractalNoise(p * 5.0f, 3));
    const float lights = smoothstep(0.10f, 0.35f, fractalNoise(p * 60.0f, 3));
    return {Vec3{1.0f, 0.78f, 0.42f} * (isHabitable ? region * lights : 0.0f)};
}

// --- Gas giant: wind-torn bands and one great storm ---

Texel paintGasGiant(const Vec3& p) {
    const float turbulence = fractalNoise({p.x * 3.0f, p.y * 9.0f, p.z * 3.0f}, 6);
    const float bandPosition = p.y * 7.0f + turbulence * 0.55f;
    const float band = fractalNoise({0.5f, bandPosition, 0.5f}, 3);
    Vec3 color = mix({0.50f, 0.32f, 0.20f}, {0.86f, 0.72f, 0.54f}, smoothstep(-0.30f, 0.10f, band));
    color = mix(color, {0.96f, 0.91f, 0.81f}, smoothstep(0.08f, 0.40f, band));
    color = color * (1.0f + 0.22f * fractalNoise({p.x * 8.0f, p.y * 40.0f, p.z * 8.0f}, 4));

    const Vec3 fromStorm = p - Vec3{0.45f, -0.35f, 0.82f};
    const float stormDistance = length({fromStorm.x, fromStorm.y * 2.1f, fromStorm.z}) + turbulence * 0.05f;
    color = mix({0.74f, 0.30f, 0.16f}, color, smoothstep(0.14f, 0.27f, stormDistance));
    return {color * (1.0f - 0.35f * p.y * p.y)};
}

// --- Lava world: black crust split by glowing cracks ---

float crackStrength(const Vec3& p) {
    const Vec3 warp = p * 2.6f + Vec3{1.0f, 1.0f, 1.0f} * (fractalNoise(p * 4.0f, 4) * 0.5f);
    const float distanceFromCrack = std::fabs(fractalNoise(warp, 6));
    const float activity = smoothstep(-0.35f, 0.25f, fractalNoise(p * 1.8f + Vec3{3.0f, 9.0f, 1.0f}, 3));
    return (1.0f - smoothstep(0.0f, 0.075f, distanceFromCrack)) * activity;
}

float lavaCrustHeight(const Vec3& p) {
    return fractalNoise(p * 5.0f, 6) + craterHeight(p * 4.0f) * 0.2f;
}

Vec3 lavaGlow(const Vec3& p) {
    const float heat = crackStrength(p);
    return Vec3{1.0f, 0.36f * heat + 0.12f, 0.10f * heat} * heat;
}

Texel paintLavaCrust(const Vec3& p) {
    const float tone = smoothstep(-0.4f, 0.4f, fractalNoise(p * 3.0f, 6));
    const Vec3 crust = mix({0.08f, 0.06f, 0.06f}, {0.30f, 0.22f, 0.19f}, tone);
    return {crust * reliefShade(lavaCrustHeight, p, 7.0f) + lavaGlow(p) * 0.9f};
}

Texel paintLavaGlow(const Vec3& p) {
    return {lavaGlow(p)};
}

// --- Ice world: frozen plains split by long rust-colored cracks ---

float iceHeight(const Vec3& p) {
    return fractalNoise(p * 3.5f, 6) + craterHeight(p * 7.0f) * 0.10f;
}

Texel paintIce(const Vec3& p) {
    const Vec3 warp = p * 1.8f + Vec3{1.0f, 1.0f, 1.0f} * (fractalNoise(p * 2.5f, 3) * 0.35f);
    const float wideCrack = 1.0f - smoothstep(0.0f, 0.030f, std::fabs(fractalNoise(warp, 4)));
    const float thinCrack = 1.0f - smoothstep(0.0f, 0.035f, std::fabs(fractalNoise(warp * 3.0f, 3)));
    const float tone = smoothstep(-0.35f, 0.35f, fractalNoise(p * 2.2f + Vec3{6.0f, 2.0f, 4.0f}, 6));
    Vec3 color = mix({0.42f, 0.60f, 0.76f}, {0.90f, 0.95f, 0.98f}, tone);
    color = mix(color, {0.26f, 0.42f, 0.58f}, thinCrack * 0.6f);
    color = mix(color, {0.48f, 0.30f, 0.24f}, wideCrack * 0.75f);
    return {color * reliefShade(iceHeight, p, 6.0f)};
}

// --- Toxic world: dark swamps under thick yellow-green haze ---

float toxicHeight(const Vec3& p) {
    return fractalNoise(p * 2.8f + Vec3{2.0f, 7.0f, 5.0f}, 7);
}

Texel paintToxicGround(const Vec3& p) {
    const float height = toxicHeight(p);
    Vec3 color = mix({0.05f, 0.16f, 0.10f}, {0.30f, 0.34f, 0.12f}, smoothstep(-0.10f, 0.10f, height));
    color = mix(color, {0.46f, 0.36f, 0.22f}, smoothstep(0.12f, 0.45f, height));
    return {color * reliefShade(toxicHeight, p, 9.0f)};
}

Texel paintToxicClouds(const Vec3& p) {
    const Vec3 swirl = p * 1.6f + Vec3{1.0f, 0.3f, 1.0f} * (fractalNoise(p * 1.8f, 5) * 1.1f);
    const float density = fractalNoise({swirl.x, swirl.y * 3.0f, swirl.z}, 7);
    const Vec3 color = mix({0.46f, 0.56f, 0.16f}, {0.88f, 0.90f, 0.52f}, smoothstep(-0.2f, 0.4f, density));
    return {color, mix(0.25f, 0.95f, smoothstep(-0.22f, 0.22f, density))};
}

// --- Ice giant: calm blue bands, thin white clouds, and one dark storm ---

Texel paintIceGiant(const Vec3& p) {
    const float drift = fractalNoise({p.x * 1.5f, p.y * 5.0f, p.z * 1.5f}, 4);
    const float band = fractalNoise({0.5f, p.y * 4.0f + drift * 0.35f, 0.5f}, 3);
    Vec3 color = mix({0.07f, 0.20f, 0.62f}, {0.25f, 0.55f, 0.92f}, smoothstep(-0.35f, 0.35f, band));
    const float wisps = fractalNoise({p.x * 3.0f, p.y * 24.0f, p.z * 3.0f}, 6);
    color = mix(color, {0.88f, 0.94f, 1.0f}, smoothstep(0.22f, 0.55f, wisps) * 0.7f);

    const Vec3 fromStorm = p - Vec3{0.30f, 0.30f, 0.90f};
    const float stormDistance = length({fromStorm.x, fromStorm.y * 2.2f, fromStorm.z}) + drift * 0.05f;
    return {mix({0.03f, 0.09f, 0.34f}, color, smoothstep(0.12f, 0.24f, stormDistance))};
}

// --- Moon, asteroids, and sky ---

float moonHeight(const Vec3& p) {
    return craterHeight(p * 2.5f) * 0.9f + craterHeight(p * 6.0f) * 0.5f +
           craterHeight(p * 14.0f) * 0.25f + fractalNoise(p * 6.0f, 5) * 0.12f;
}

Texel paintMoon(const Vec3& p) {
    const float seas = smoothstep(-0.05f, 0.30f, fractalNoise(p * 1.3f + Vec3{2.0f, 5.0f, 1.0f}, 5));
    const float gray = mix(0.66f, 0.34f, seas) + fractalNoise(p * 12.0f, 4) * 0.10f;
    return {Vec3{1.0f, 0.98f, 0.94f} * (gray * reliefShade(moonHeight, p, 14.0f))};
}

Texel paintRock(const Vec3& p) {
    const float gray = 0.62f + fractalNoise(p * 7.0f, 6) * 0.55f + craterHeight(p * 5.0f) * 0.5f;
    return {Vec3{0.84f, 0.76f, 0.68f} * gray};
}

// A faint band of unresolved stars and dust along a tilted great circle.
Texel paintMilkyWay(const Vec3& p) {
    const float offPlane = dot(p, normalize({0.45f, 0.80f, -0.35f})) + fractalNoise(p * 2.0f, 4) * 0.12f;
    const float band = std::exp(-offPlane * offPlane * 14.0f);
    const float dust = smoothstep(-0.05f, 0.35f, fractalNoise(p * 4.5f + Vec3{9.0f, 2.0f, 5.0f}, 6));
    const float cloud = 0.55f + fractalNoise(p * 6.0f, 6);
    const Vec3 tint = mix({0.30f, 0.36f, 0.55f}, {0.62f, 0.50f, 0.42f}, band * band);
    return {tint * (band * std::max(0.0f, cloud) * (1.0f - 0.8f * dust) * 0.42f)};
}

PlanetTextures& planetSlot(PlanetType type) {
    return g_planets[static_cast<std::size_t>(type)];
}
} // namespace

void createTextures() {
    planetSlot(PlanetType::GOLDEN_DESERT) = {paintSphere(paintDesert), 0, 0};
    planetSlot(PlanetType::RED_ROCK) = {paintSphere(paintRedRock), 0, 0};
    planetSlot(PlanetType::OCEAN) = {
        paintSphere(paintOceanWorld), paintSphere(paintClouds), paintSphere(paintCityLights)
    };
    planetSlot(PlanetType::GAS_GIANT) = {paintSphere(paintGasGiant), 0, 0};
    planetSlot(PlanetType::LAVA) = {paintSphere(paintLavaCrust), 0, paintSphere(paintLavaGlow)};
    planetSlot(PlanetType::ICE) = {paintSphere(paintIce), 0, 0};
    planetSlot(PlanetType::TOXIC) = {paintSphere(paintToxicGround), paintSphere(paintToxicClouds), 0};
    planetSlot(PlanetType::ICE_GIANT) = {paintSphere(paintIceGiant), 0, 0};
    // A black hole has no surface, so its slot stays empty.
    g_moon = paintSphere(paintMoon);
    g_rock = paintSphere(paintRock);
    g_milkyWay = paintSphere(paintMilkyWay);
    g_hull = paintHull();
    g_glow = paintGlow();
}

const PlanetTextures& planetTextures(PlanetType type) {
    return planetSlot(type);
}

GLuint moonTexture() {
    return g_moon;
}

GLuint rockTexture() {
    return g_rock;
}

GLuint milkyWayTexture() {
    return g_milkyWay;
}

GLuint hullTexture() {
    return g_hull;
}

GLuint glowTexture() {
    return g_glow;
}
