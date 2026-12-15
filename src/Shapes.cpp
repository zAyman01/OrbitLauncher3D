#include "Shapes.h"
#include "Noise.h"
#include "Textures.h"
#include <algorithm>
#include <cmath>

// Owner: Member 4 (3D Visuals, Rings, Trails & Hazards)

namespace {
constexpr int SPHERE_SLICES = 96;
constexpr int SPHERE_STACKS = 48;
constexpr int ROCK_SLICES = 40;
constexpr int ROCK_STACKS = 24;
constexpr int ROCK_VARIANTS = 4;

Vec3 rockPoint(const Vec3& direction, int variant) {
    const Vec3 offset{static_cast<float>(variant) * 11.3f, 4.7f, 2.9f};
    const float lumps = fractalNoise(direction * 1.2f + offset, 3) * 0.60f;
    const float dents = craterHeight(direction * 1.6f + offset) * 0.30f;
    return direction * (0.95f + lumps + dents);
}

// Surface normal from two neighboring points, since a noisy shape has no simple formula for it.
Vec3 rockNormal(const Vec3& direction, int variant) {
    const Vec3 helper = (std::fabs(direction.y) < 0.9f) ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f};
    const Vec3 tangentA = normalize(cross(helper, direction));
    const Vec3 tangentB = cross(direction, tangentA);
    const Vec3 center = rockPoint(direction, variant);
    const Vec3 edgeA = rockPoint(normalize(direction + tangentA * 0.05f), variant) - center;
    const Vec3 edgeB = rockPoint(normalize(direction + tangentB * 0.05f), variant) - center;
    return normalize(cross(edgeA, edgeB));
}

void sphereVertex(float u, float v) {
    const Vec3 p = sphereDirection(u, v);
    glTexCoord2f(u, v);
    glNormal3f(p.x, p.y, p.z);
    glVertex3f(p.x, p.y, p.z);
}

void rockVertex(float u, float v, int variant) {
    const Vec3 direction = sphereDirection(u, v);
    const Vec3 normal = rockNormal(direction, variant);
    const Vec3 p = rockPoint(direction, variant);
    glTexCoord2f(u, v);
    glNormal3f(normal.x, normal.y, normal.z);
    glVertex3f(p.x, p.y, p.z);
}

// Records a longitude/latitude grid into a display list, so the GPU keeps the finished mesh.
template <typename EmitVertex>
GLuint compileSphereGrid(int slices, int stacks, EmitVertex emitVertex) {
    const GLuint list = glGenLists(1);
    glNewList(list, GL_COMPILE);
    for (int stack = 0; stack < stacks; ++stack) {
        const float v0 = static_cast<float>(stack) / static_cast<float>(stacks);
        const float v1 = static_cast<float>(stack + 1) / static_cast<float>(stacks);
        glBegin(GL_TRIANGLE_STRIP);
        for (int slice = 0; slice <= slices; ++slice) {
            const float u = static_cast<float>(slice) / static_cast<float>(slices);
            emitVertex(u, v1);
            emitVertex(u, v0);
        }
        glEnd();
    }
    glEndList();
    return list;
}
} // namespace

float secondsSinceStart() {
    return static_cast<float>(glutGet(GLUT_ELAPSED_TIME)) * 0.001f;
}

Vec3 sphereDirection(float u, float v) {
    const float longitude = u * 2.0f * PI_F;
    const float latitude = (v - 0.5f) * PI_F;
    return {
        std::cos(latitude) * std::sin(longitude),
        std::sin(latitude),
        std::cos(latitude) * std::cos(longitude)
    };
}

void drawUnitSphere() {
    static const GLuint list = compileSphereGrid(SPHERE_SLICES, SPHERE_STACKS, sphereVertex);
    glCallList(list);
}

void drawUnitRock(int variant) {
    static GLuint lists[ROCK_VARIANTS] = {};
    const int shape = variant % ROCK_VARIANTS;
    if (lists[shape] == 0) {
        lists[shape] = compileSphereGrid(ROCK_SLICES, ROCK_STACKS,
                                         [shape](float u, float v) { rockVertex(u, v, shape); });
    }
    glCallList(lists[shape]);
}

void rotateZTo(const Vec3& direction) {
    const Vec3 unit = normalize(direction);
    Vec3 axis = cross({0.0f, 0.0f, 1.0f}, unit);
    if (length(axis) < 1e-4f) {
        axis = {1.0f, 0.0f, 0.0f}; // Parallel or opposite to +Z: any perpendicular axis works.
    }
    const float angleDeg = std::acos(std::clamp(unit.z, -1.0f, 1.0f)) * RAD_TO_DEG;
    glRotatef(angleDeg, axis.x, axis.y, axis.z);
}

void beginGlow() {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POINT_BIT | GL_COLOR_BUFFER_BIT |
                 GL_DEPTH_BUFFER_BIT | GL_TEXTURE_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glEnable(GL_POINT_SMOOTH);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    glBindTexture(GL_TEXTURE_2D, glowTexture());
}

void endGlow() {
    glPopAttrib();
}

void drawGlow(const Vec3& pos, float radius, const Vec3& color, float strength) {
    // The rows of the view matrix are the camera's right and up directions in world space.
    GLfloat view[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, view);
    const Vec3 right = normalize({view[0], view[4], view[8]}) * radius;
    const Vec3 up = normalize({view[1], view[5], view[9]}) * radius;

    glEnable(GL_TEXTURE_2D);
    glColor4f(color.x, color.y, color.z, strength);
    glBegin(GL_QUADS);
    for (const auto& corner : {Vec3{-1.0f, -1.0f}, Vec3{1.0f, -1.0f}, Vec3{1.0f, 1.0f}, Vec3{-1.0f, 1.0f}}) {
        const Vec3 p = pos + right * corner.x + up * corner.y;
        glTexCoord2f(corner.x * 0.5f + 0.5f, corner.y * 0.5f + 0.5f);
        glVertex3f(p.x, p.y, p.z);
    }
    glEnd();
    glDisable(GL_TEXTURE_2D);
}
