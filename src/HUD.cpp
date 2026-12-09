#include "HUD.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <string>

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)

namespace {
constexpr float MARGIN = 20.0f;
constexpr float LINE_HEIGHT = 26.0f;
constexpr float FUEL_BAR_WIDTH = 200.0f;
constexpr float FUEL_BAR_HEIGHT = 16.0f;

void drawBitmapText(float x, float y, const std::string& text, void* font) {
    glRasterPos2f(x, y);
    for (char ch : text) {
        glutBitmapCharacter(font, ch);
    }
}

float textWidth(const std::string& text, void* font) {
    return static_cast<float>(
        glutBitmapLength(font, reinterpret_cast<const unsigned char*>(text.c_str())));
}

void drawRect(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void drawRectOutline(float x, float y, float w, float h) {
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void drawStatusBanner(const std::string& title, const std::string& hint,
                      float r, float g, float b,
                      int windowWidth, int windowHeight) {
    void* titleFont = GLUT_BITMAP_TIMES_ROMAN_24;
    void* hintFont = GLUT_BITMAP_HELVETICA_18;

    const float titleW = textWidth(title, titleFont);
    const float hintW = textWidth(hint, hintFont);
    const float boxW = std::max(titleW, hintW) + 60.0f;
    const float boxH = 76.0f;
    const float boxX = (static_cast<float>(windowWidth) - boxW) * 0.5f;
    const float boxY = static_cast<float>(windowHeight) * 0.6f;

    glColor3f(0.04f, 0.05f, 0.10f);
    drawRect(boxX, boxY, boxW, boxH);

    glColor3f(r, g, b);
    drawRectOutline(boxX, boxY, boxW, boxH);
    drawBitmapText((static_cast<float>(windowWidth) - titleW) * 0.5f,
                   boxY + 44.0f, title, titleFont);

    glColor3f(0.90f, 0.95f, 1.0f);
    drawBitmapText((static_cast<float>(windowWidth) - hintW) * 0.5f,
                   boxY + 14.0f, hint, hintFont);
}
} // namespace

void renderHUD(const GameContext& ctx, int windowWidth, int windowHeight) {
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

    const bool hasLevel = ctx.currentLevelIndex >= 0 &&
                          ctx.currentLevelIndex < static_cast<int>(ctx.levels.size());

    if (hasLevel) {
        const LevelData& lvl = ctx.levels[ctx.currentLevelIndex];

        int passed = 0;
        for (const Checkpoint& cp : lvl.checkpoints) {
            if (cp.passed) {
                ++passed;
            }
        }
        const int total = static_cast<int>(lvl.checkpoints.size());

        const float top = static_cast<float>(windowHeight) - 32.0f;

        glColor3f(0.90f, 0.95f, 1.0f);
        drawBitmapText(MARGIN, top,
                       std::string("Level: ") + lvl.name,
                       GLUT_BITMAP_HELVETICA_18);
        drawBitmapText(MARGIN, top - LINE_HEIGHT,
                       "Checkpoints: " + std::to_string(passed) + "/" + std::to_string(total),
                       GLUT_BITMAP_HELVETICA_18);
        drawBitmapText(MARGIN, top - 2.0f * LINE_HEIGHT,
                       "Attempt: " + std::to_string(ctx.attempts),
                       GLUT_BITMAP_HELVETICA_18);

        // Fuel bar
        float fuelFrac = 0.0f;
        if (lvl.maxFuel > 0.0f) {
            fuelFrac = std::clamp(ctx.fuel / lvl.maxFuel, 0.0f, 1.0f);
        }
        const int fuelPercent = static_cast<int>(fuelFrac * 100.0f + 0.5f);

        const float fuelY = top - 3.0f * LINE_HEIGHT;
        const float barX = MARGIN + 70.0f;
        const float barY = fuelY - 3.0f;

        glColor3f(0.90f, 0.95f, 1.0f);
        drawBitmapText(MARGIN, fuelY, "Fuel:", GLUT_BITMAP_HELVETICA_18);

        glColor3f(0.12f, 0.14f, 0.20f);
        drawRect(barX, barY, FUEL_BAR_WIDTH, FUEL_BAR_HEIGHT);

        if (fuelFrac > 0.5f) {
            glColor3f(0.20f, 0.85f, 0.35f);
        } else if (fuelFrac > 0.25f) {
            glColor3f(0.95f, 0.80f, 0.15f);
        } else {
            glColor3f(0.90f, 0.20f, 0.20f);
        }
        drawRect(barX, barY, FUEL_BAR_WIDTH * fuelFrac, FUEL_BAR_HEIGHT);

        glColor3f(0.90f, 0.95f, 1.0f);
        drawRectOutline(barX, barY, FUEL_BAR_WIDTH, FUEL_BAR_HEIGHT);
        drawBitmapText(barX + FUEL_BAR_WIDTH + 10.0f, fuelY,
                       std::to_string(fuelPercent) + "%",
                       GLUT_BITMAP_HELVETICA_18);
    }

    // Status banner
    if (ctx.state == GameState::CRASHED) {
        drawStatusBanner("CRASHED!", "Press R to retry",
                         0.95f, 0.25f, 0.25f, windowWidth, windowHeight);
    } else if (ctx.state == GameState::LEVEL_WON) {
        drawStatusBanner("LEVEL COMPLETE!", "Press Space to continue",
                         0.30f, 0.90f, 0.45f, windowWidth, windowHeight);
    }

    // Controls guide (bottom-left, two short lines)
    glColor3f(0.70f, 0.78f, 0.90f);
    drawBitmapText(MARGIN, MARGIN + 18.0f,
                   "Arrows: aim / power   W/S: pitch",
                   GLUT_BITMAP_HELVETICA_12);
    drawBitmapText(MARGIN, MARGIN,
                   "Space: launch   R: reset attempt",
                   GLUT_BITMAP_HELVETICA_12);

    glPopAttrib();

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}
