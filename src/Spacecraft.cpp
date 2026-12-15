#include "Spacecraft.h"
#include "Shapes.h"
#include "Textures.h"
#include <GL/freeglut.h>
#include <cmath>
#include <cstddef>
#include <vector>

// Owner: Member 4 (3D Visuals, Rings, Trails & Hazards)
// The model flies along +Z with +Y up and +X to its left, about 1.4 units long.

namespace {
constexpr float SHIP_SCALE = 1.1f;
constexpr int HULL_SIDES = 32;
constexpr float LAUNCH_FLAME_SEC = 0.7f;

const Vec3 MAIN_ENGINE{0.0f, 0.0f, -0.72f};
const Vec3 LEFT_ENGINE{0.40f, -0.02f, -0.60f};
const Vec3 RIGHT_ENGINE{-0.40f, -0.02f, -0.60f};

// One cross-section of a round body: its distance along Z and its radius there.
struct Section {
    float z;
    float radius;
};

// Directions of the ship's own axes in the world.
struct ShipFrame {
    Vec3 origin;
    Vec3 left;
    Vec3 up;
    Vec3 forward;

    Vec3 toWorld(const Vec3& p) const {
        return origin + (left * p.x + up * p.y + forward * p.z) * SHIP_SCALE;
    }
};

// Keeps the ship upright while it turns, so it never rolls over on its own.
ShipFrame shipFrame(const Vec3& origin, const Vec3& direction) {
    const Vec3 forward = normalize(direction);
    const bool isVertical = std::fabs(forward.y) > 0.999f;
    const Vec3 skyward = isVertical ? Vec3{0.0f, 0.0f, 1.0f} : Vec3{0.0f, 1.0f, 0.0f};
    const Vec3 left = normalize(cross(skyward, forward));
    return {origin, left, cross(forward, left), forward};
}

// Makes OpenGL draw in the ship's own coordinates.
void applyFrame(const ShipFrame& frame) {
    // OpenGL matrices are stored column by column: the three axes, then the position.
    const GLfloat matrix[] = {
        frame.left.x,    frame.left.y,    frame.left.z,    0.0f,
        frame.up.x,      frame.up.y,      frame.up.z,      0.0f,
        frame.forward.x, frame.forward.y, frame.forward.z, 0.0f,
        frame.origin.x,  frame.origin.y,  frame.origin.z,  1.0f
    };
    glMultMatrixf(matrix);
    glScalef(SHIP_SCALE, SHIP_SCALE, SHIP_SCALE);
}

// `shine` is the strength of the sun's reflection; a higher `sharpness` makes it smaller.
void setPaint(const Vec3& color, float shine, float sharpness) {
    const GLfloat specular[] = {shine, shine, shine, 1.0f};
    glColor3f(color.x, color.y, color.z);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, sharpness);
}

void setWhitePaint() {
    setPaint({0.84f, 0.86f, 0.89f}, 0.5f, 40.0f);
}

void setOrangePaint() {
    setPaint({0.95f, 0.42f, 0.10f}, 0.4f, 40.0f);
}

// Spins an outline around the Z axis, like clay on a potter's wheel (a surface of revolution).
void drawTurnedBody(const std::vector<Section>& sections) {
    const float length = sections.back().z - sections.front().z;
    for (std::size_t i = 0; i + 1 < sections.size(); ++i) {
        const Section& back = sections[i];
        const Section& front = sections[i + 1];
        // Perpendicular to the outline: where the body narrows, the normal leans along Z.
        const Vec3 slope = normalize({front.z - back.z, 0.0f, back.radius - front.radius});
        glBegin(GL_TRIANGLE_STRIP);
        for (int side = 0; side <= HULL_SIDES; ++side) {
            const float u = static_cast<float>(side) / HULL_SIDES;
            const float angle = u * 2.0f * PI_F;
            glNormal3f(slope.x * std::cos(angle), slope.x * std::sin(angle), slope.z);
            for (const Section& section : {front, back}) {
                glTexCoord2f(u, (section.z - sections.front().z) / length);
                glVertex3f(section.radius * std::cos(angle), section.radius * std::sin(angle), section.z);
            }
        }
        glEnd();
    }
}

// Flat plate with the given outline in the X-Z plane, centered on y = 0.
void drawPlate(const std::vector<Vec3>& outline, float thickness) {
    const float half = thickness * 0.5f;
    for (const float side : {1.0f, -1.0f}) {
        glNormal3f(0.0f, side, 0.0f);
        glBegin(GL_POLYGON);
        for (const Vec3& p : outline) {
            glVertex3f(p.x, half * side, p.z);
        }
        glEnd();
    }
    glBegin(GL_QUADS);
    for (std::size_t i = 0; i < outline.size(); ++i) {
        const Vec3& a = outline[i];
        const Vec3& b = outline[(i + 1) % outline.size()];
        const Vec3 outward = normalize({a.z - b.z, 0.0f, b.x - a.x});
        glNormal3f(outward.x, outward.y, outward.z);
        glVertex3f(a.x, half, a.z);
        glVertex3f(b.x, half, b.z);
        glVertex3f(b.x, -half, b.z);
        glVertex3f(a.x, -half, a.z);
    }
    glEnd();
}

void drawHull() {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, hullTexture());
    setPaint({1.0f, 1.0f, 1.0f}, 0.45f, 50.0f);
    glPushMatrix();
    glScalef(1.0f, 0.82f, 1.0f);
    drawTurnedBody({{-0.62f, 0.12f}, {-0.58f, 0.17f}, {-0.35f, 0.20f}, {0.00f, 0.205f}, {0.22f, 0.185f},
                    {0.42f, 0.140f}, {0.58f, 0.085f}, {0.68f, 0.040f}, {0.72f, 0.0f}});
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);

    // Dark glass canopy.
    setPaint({0.02f, 0.05f, 0.10f}, 1.0f, 110.0f);
    glPushMatrix();
    glTranslatef(0.0f, 0.105f, 0.30f);
    glScalef(0.082f, 0.072f, 0.20f);
    glutSolidSphere(1.0, 24, 16);
    glPopMatrix();
}

void drawEngine(const Vec3& nozzle, float radius) {
    glPushMatrix();
    glTranslatef(nozzle.x, nozzle.y, nozzle.z);
    setPaint({0.30f, 0.31f, 0.34f}, 0.8f, 60.0f);
    drawTurnedBody({{0.0f, radius}, {0.06f, radius * 0.82f}, {0.13f, radius * 0.55f}});
    // The hot inside of the bell shines by itself, so it is drawn without lighting.
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_LIGHTING);
    glColor3f(0.35f, 0.62f, 1.0f);
    glTranslatef(0.0f, 0.0f, 0.02f);
    glutSolidCylinder(radius * 0.72f, 0.01, HULL_SIDES, 1);
    glPopAttrib();
    glPopMatrix();
}

void drawWingPod() {
    setPaint({0.80f, 0.82f, 0.86f}, 0.6f, 50.0f);
    glPushMatrix();
    glTranslatef(LEFT_ENGINE.x, LEFT_ENGINE.y, 0.0f);
    drawTurnedBody({{-0.50f, 0.050f}, {-0.45f, 0.075f}, {-0.10f, 0.080f}, {0.02f, 0.060f}, {0.10f, 0.0f}});
    setOrangePaint();
    drawTurnedBody({{-0.22f, 0.082f}, {-0.16f, 0.082f}});
    glPopMatrix();
}

// Swept wing covered in solar cells, with its engine pod and an orange leading edge.
void drawLeftWing() {
    setWhitePaint();
    drawPlate({{0.14f, 0.0f, 0.20f}, {0.86f, 0.0f, -0.30f}, {0.86f, 0.0f, -0.50f}, {0.14f, 0.0f, -0.42f}}, 0.030f);
    setOrangePaint();
    drawPlate({{0.14f, 0.0f, 0.23f}, {0.87f, 0.0f, -0.28f}, {0.87f, 0.0f, -0.33f}, {0.14f, 0.0f, 0.17f}}, 0.038f);

    setPaint({0.03f, 0.08f, 0.30f}, 1.0f, 90.0f);
    for (int column = 0; column < 6; ++column) {
        const float inner = 0.20f + 0.107f * static_cast<float>(column);
        const float outer = inner + 0.095f;
        const auto frontEdge = [](float x) { return 0.11f - (x - 0.14f) * 0.69f; };
        const auto backEdge = [](float x) { return -0.39f - (x - 0.14f) * 0.11f; };
        for (int row = 0; row < 3; ++row) {
            const float start = (static_cast<float>(row) + 0.04f) / 3.0f;
            const float end = (static_cast<float>(row) + 0.96f) / 3.0f;
            drawPlate({{inner, 0.0f, mix(frontEdge(inner), backEdge(inner), start)},
                       {outer, 0.0f, mix(frontEdge(outer), backEdge(outer), start)},
                       {outer, 0.0f, mix(frontEdge(outer), backEdge(outer), end)},
                       {inner, 0.0f, mix(frontEdge(inner), backEdge(inner), end)}}, 0.036f);
        }
    }
    drawWingPod();
}

void drawLeftFin() {
    glPushMatrix();
    glTranslatef(0.09f, 0.10f, 0.0f);
    glRotatef(62.0f, 0.0f, 0.0f, 1.0f); // Stands the plate up, leaning outward.
    setWhitePaint();
    drawPlate({{0.0f, 0.0f, -0.28f}, {0.26f, 0.0f, -0.52f}, {0.26f, 0.0f, -0.64f}, {0.0f, 0.0f, -0.58f}}, 0.022f);
    setOrangePaint();
    drawPlate({{0.20f, 0.0f, -0.465f}, {0.265f, 0.0f, -0.52f}, {0.265f, 0.0f, -0.645f}, {0.20f, 0.0f, -0.63f}}, 0.026f);
    glPopMatrix();
}

void drawModel() {
    glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_ENABLE_BIT | GL_TEXTURE_BIT);
    drawHull();
    for (const float side : {1.0f, -1.0f}) {
        glPushMatrix();
        glScalef(side, 1.0f, 1.0f); // The right half is a mirror image of the left.
        drawLeftWing();
        drawLeftFin();
        glPopMatrix();
    }
    drawEngine(MAIN_ENGINE, 0.13f);
    drawEngine(LEFT_ENGINE, 0.065f);
    drawEngine(RIGHT_ENGINE, 0.065f);
    glPopAttrib();
}

// Records the whole ship once, so each frame only replays it.
GLuint compileModel() {
    const GLuint list = glGenLists(1);
    glNewList(list, GL_COMPILE);
    drawModel();
    glEndList();
    return list;
}

// A row of glows behind the nozzle that shrink and turn from blue-white to orange.
void drawFlame(const ShipFrame& frame, const Vec3& nozzle, float width, float flameLength) {
    constexpr int PUFFS = 12;
    for (int i = 0; i < PUFFS; ++i) {
        const float t = static_cast<float>(i) / PUFFS;
        const Vec3 color = mix({0.70f, 0.86f, 1.0f}, {1.0f, 0.42f, 0.10f}, t);
        const Vec3 pos = frame.toWorld(nozzle - Vec3{0.0f, 0.0f, flameLength * t});
        drawGlow(pos, width * mix(1.0f, 0.35f, t), color, 0.9f * (1.0f - t * 0.7f));
    }
}

void drawExhaust(const GameContext& ctx, const ShipFrame& frame) {
    const float flicker = 0.85f + 0.15f * std::sin(ctx.simTime * 90.0f);
    const bool isLaunching = ctx.state == GameState::FLYING && ctx.simTime < LAUNCH_FLAME_SEC;
    const bool isThrusting = isLaunching || isBurstFiring(ctx);
    const float power = isThrusting ? flicker : 0.22f; // Idle engines only glow.
    drawFlame(frame, MAIN_ENGINE, 0.16f + 0.30f * power, 1.5f * power);
    drawFlame(frame, LEFT_ENGINE, 0.08f + 0.16f * power, 1.0f * power);
    drawFlame(frame, RIGHT_ENGINE, 0.08f + 0.16f * power, 1.0f * power);
}

// Like an aircraft: red on the left wingtip, green on the right, and a white flash on the tail.
void drawNavigationLights(const ShipFrame& frame) {
    const int ms = glutGet(GLUT_ELAPSED_TIME);
    const float blink = (ms % 1000 < 500) ? 1.0f : 0.25f;
    drawGlow(frame.toWorld({0.87f, 0.0f, -0.40f}), 0.14f, {1.0f, 0.15f, 0.10f}, blink);
    drawGlow(frame.toWorld({-0.87f, 0.0f, -0.40f}), 0.14f, {0.15f, 1.0f, 0.30f}, blink);
    if (ms % 1500 < 90) {
        drawGlow(frame.toWorld({0.0f, 0.20f, -0.45f}), 0.40f, {1.0f, 1.0f, 1.0f}, 1.0f);
    }
}
} // namespace

void drawSpacecraft(const GameContext& ctx) {
    static const GLuint model = compileModel();
    const Vec3 direction = (ctx.state == GameState::AIMING) ? aimDirection(ctx) : ctx.satVel;
    const ShipFrame frame = shipFrame(drawnSatellitePos(ctx), direction);

    glPushMatrix();
    applyFrame(frame);
    glCallList(model);
    glPopMatrix();

    beginGlow();
    drawExhaust(ctx, frame);
    drawNavigationLights(frame);
    endGlow();
}
