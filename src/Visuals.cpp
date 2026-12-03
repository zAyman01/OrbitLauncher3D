#include "Visuals.h"
#include <GL/freeglut.h>

// Owner: Member 4 (3D Visuals, Rings, Trails & Hazards)

void drawStarfield() {
    // TODO (Member 4): Render deterministic 3D background stars on a distant sphere.
}

void drawSatellite(const GameContext& ctx) {
    // TODO (Member 4): Render white 3D satellite sphere + T-burst thruster flare.
    const Vec3& p = ctx.satPos;
    glPushMatrix();
    glTranslatef(p.x, p.y, p.z);
    glColor3f(0.95f, 0.97f, 1.0f);
    glutSolidSphere(ctx.satRadius, 16, 16);
    glPopMatrix();
}

void drawCheckpoints(const GameContext& ctx) {
    // TODO (Member 4): Render glutSolidTorus rings aligned to ring.normal
    // with color/pulse coding for Active (green), Upcoming (amber), Cleared (cyan).
    (void)ctx;
}

void drawTrail(const GameContext& ctx) {
    // TODO (Member 4): Render fading dotted 3D trail with GL_BLEND alpha by age.
    (void)ctx;
}

void drawTrajectoryPreview(const GameContext& ctx) {
    // TODO (Member 4): Render pre-launch predicted trajectory dots when AIMING.
    (void)ctx;
}

void drawLaunchArrow(const GameContext& ctx) {
    // TODO (Member 4): Render 3D launch vector arrow scaled by power.
    (void)ctx;
}

void drawAsteroids(const GameContext& ctx) {
    // TODO (Member 4): Render orbiting 3D asteroid hazards.
    (void)ctx;
}
