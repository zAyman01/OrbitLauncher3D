#include "Noise.h"
#include <cmath>

// Owner: Member 3 (3D Scene, Lighting & Camera)

namespace {
// Scrambles grid coordinates into a repeatable pseudo-random number.
unsigned int hashCell(int x, int y, int z) {
    unsigned int h = static_cast<unsigned int>(x) * 374761393u +
                     static_cast<unsigned int>(y) * 668265263u +
                     static_cast<unsigned int>(z) * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

// The slope contributed by one grid corner: one of 12 fixed directions, picked by the hash.
float cornerSlope(int x, int y, int z, const Vec3& offset) {
    const unsigned int h = hashCell(x, y, z) & 15u;
    const float u = (h < 8u) ? offset.x : offset.y;
    const float v = (h < 4u) ? offset.y : (h == 12u || h == 14u) ? offset.x : offset.z;
    return ((h & 1u) ? -u : u) + ((h & 2u) ? -v : v);
}

float fade(float t) {
    return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}

// Classic Perlin noise: blends the slopes of the 8 surrounding grid corners.
float perlinNoise(const Vec3& p) {
    const int x = static_cast<int>(std::floor(p.x));
    const int y = static_cast<int>(std::floor(p.y));
    const int z = static_cast<int>(std::floor(p.z));
    const Vec3 f{p.x - static_cast<float>(x), p.y - static_cast<float>(y), p.z - static_cast<float>(z)};

    const auto edgeAlongX = [&](int dy, int dz) {
        const Vec3 near{f.x, f.y - static_cast<float>(dy), f.z - static_cast<float>(dz)};
        return mix(cornerSlope(x, y + dy, z + dz, near),
                   cornerSlope(x + 1, y + dy, z + dz, {near.x - 1.0f, near.y, near.z}), fade(f.x));
    };
    return mix(mix(edgeAlongX(0, 0), edgeAlongX(1, 0), fade(f.y)),
               mix(edgeAlongX(0, 1), edgeAlongX(1, 1), fade(f.y)), fade(f.z));
}
} // namespace

float fractalNoise(const Vec3& point, int octaves) {
    float sum = 0.0f;
    float strength = 0.5f;
    Vec3 p = point;
    for (int i = 0; i < octaves; ++i) {
        sum += perlinNoise(p) * strength;
        p = p * 2.03f; // Not exactly 2, so the layers' grids never line up.
        strength *= 0.5f;
    }
    return sum * 1.5f;
}

float craterHeight(const Vec3& point) {
    const int cellX = static_cast<int>(std::floor(point.x));
    const int cellY = static_cast<int>(std::floor(point.y));
    const int cellZ = static_cast<int>(std::floor(point.z));

    // Each grid cell holds one crater; a crater can only reach into neighboring cells.
    float height = 0.0f;
    for (int x = cellX - 1; x <= cellX + 1; ++x) {
        for (int y = cellY - 1; y <= cellY + 1; ++y) {
            for (int z = cellZ - 1; z <= cellZ + 1; ++z) {
                const unsigned int h = hashCell(x, y, z);
                const Vec3 center{
                    static_cast<float>(x) + static_cast<float>(h & 255u) / 255.0f,
                    static_cast<float>(y) + static_cast<float>((h >> 8) & 255u) / 255.0f,
                    static_cast<float>(z) + static_cast<float>((h >> 16) & 255u) / 255.0f
                };
                const float radius = 0.15f + 0.40f * static_cast<float>(h >> 24) / 255.0f;
                const float d = distance(point, center) / radius; // 1 exactly on the rim.
                if (d < 1.6f) {
                    const float bowl = (d < 1.0f) ? d * d - 1.0f : 0.0f;
                    const float rim = std::exp(-(d - 1.0f) * (d - 1.0f) * 30.0f) * 0.45f;
                    height += (bowl + rim) * radius;
                }
            }
        }
    }
    return height;
}
