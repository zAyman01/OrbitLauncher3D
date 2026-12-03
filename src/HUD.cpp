#include "HUD.h"
#include <GL/freeglut.h>
#include <string>

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)

namespace {
void drawBitmapText(float x, float y, const std::string& text, void* font) {
    glRasterPos2f(x, y);
    for (char ch : text) {
        glutBitmapCharacter(font, ch);
    }
}
} // namespace

void renderHUD(const GameContext& ctx, int windowWidth, int windowHeight) {
    (void)ctx;

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, static_cast<double>(windowWidth), 0.0, static_cast<double>(windowHeight));

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    // Phase 1 skeleton banner
    glColor3f(0.90f, 0.95f, 1.0f);
    drawBitmapText(20.0f, static_cast<float>(windowHeight) - 32.0f,
                   "Orbit Launcher 3D - Phase 1 Skeleton",
                   GLUT_BITMAP_HELVETICA_18);

    // TODO (Member 5): Render checkpoints (x/3), fuel bar, attempts, level name,
    // live speed & altitude readouts, and Pause/Win/Crash overlays.

    glPopAttrib();

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}
