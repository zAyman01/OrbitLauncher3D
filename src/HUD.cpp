#include "HUD.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <cstddef>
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
        glutBitmapCharacter(font, static_cast<unsigned char>(ch));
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

    const float winW = static_cast<float>(windowWidth);
    const float winH = static_cast<float>(windowHeight);
    const float titleW = textWidth(title, titleFont);
    const float hintW = textWidth(hint, hintFont);
    const float boxW = std::max(titleW, hintW) + 60.0f;
    const float boxH = 76.0f;
    const float boxX = (winW - boxW) * 0.5f;
    const float boxY = std::max(4.0f, (winH - boxH) * 0.5f);

    glColor3f(0.04f, 0.05f, 0.10f);
    drawRect(boxX, boxY, boxW, boxH);

    glColor3f(r, g, b);
    drawRectOutline(boxX, boxY, boxW, boxH);
    const float titleX = std::max(4.0f, (winW - titleW) * 0.5f);
    drawBitmapText(titleX, boxY + 44.0f, title, titleFont);

    glColor3f(0.90f, 0.95f, 1.0f);
    const float hintX = std::max(4.0f, (winW - hintW) * 0.5f);
    drawBitmapText(hintX, boxY + 14.0f, hint, hintFont);
}
} // namespace

void renderHUD(const GameContext& ctx, int windowWidth, int windowHeight) {
    if (windowWidth <= 0 || windowHeight <= 0) {
        return;
    }

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, static_cast<double>(windowWidth), 0.0, static_cast<double>(windowHeight));

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glLineWidth(1.5f);

    const bool hasLevel = ctx.currentLevelIndex >= 0 &&
                          ctx.currentLevelIndex < static_cast<int>(ctx.levels.size());

    if (hasLevel) {
        const LevelData& lvl = ctx.levels[static_cast<std::size_t>(ctx.currentLevelIndex)];

        int passed = 0;
        for (const Checkpoint& cp : lvl.checkpoints) {
            if (cp.passed) {
                ++passed;
            }
        }
        const int total = static_cast<int>(lvl.checkpoints.size());

        const float top = static_cast<float>(windowHeight) - 32.0f;
        const std::string levelName = (lvl.name != nullptr) ? lvl.name : "Unknown";

        glColor3f(0.90f, 0.95f, 1.0f);
        drawBitmapText(MARGIN, top,
                       "Level " + std::to_string(lvl.id) + "/" +
                       std::to_string(ctx.levels.size()) + ": " + levelName,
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
        const float maxBarW = static_cast<float>(windowWidth) - barX - MARGIN - 55.0f;
        const float barW = std::clamp(maxBarW, 40.0f, FUEL_BAR_WIDTH);

        glColor3f(0.90f, 0.95f, 1.0f);
        drawBitmapText(MARGIN, fuelY, "Fuel:", GLUT_BITMAP_HELVETICA_18);

        glColor3f(0.12f, 0.14f, 0.20f);
        drawRect(barX, barY, barW, FUEL_BAR_HEIGHT);

        if (fuelFrac > 0.0f) {
            if (fuelFrac > 0.5f) {
                glColor3f(0.20f, 0.85f, 0.35f);
            } else if (fuelFrac > 0.25f) {
                glColor3f(0.95f, 0.80f, 0.15f);
            } else {
                glColor3f(0.90f, 0.20f, 0.20f);
            }
            drawRect(barX, barY, barW * fuelFrac, FUEL_BAR_HEIGHT);
        }

        glColor3f(0.90f, 0.95f, 1.0f);
        drawRectOutline(barX, barY, barW, FUEL_BAR_HEIGHT);
        drawBitmapText(barX + barW + 10.0f, fuelY,
                       std::to_string(fuelPercent) + "%",
                       GLUT_BITMAP_HELVETICA_18);
    }

    // Status banner
    if (ctx.state == GameState::CRASHED) {
        const std::string reason = (ctx.crashReason != nullptr && ctx.crashReason[0] != '\0')
            ? (std::string(ctx.crashReason) + "  |  ")
            : std::string();
        drawStatusBanner("CRASHED!", reason + "Press R or Space to retry",
                         0.95f, 0.25f, 0.25f, windowWidth, windowHeight);
    } else if (ctx.state == GameState::LEVEL_WON) {
        drawStatusBanner("LEVEL COMPLETE!", "Press Space for next level  |  R to replay",
                         0.30f, 0.90f, 0.45f, windowWidth, windowHeight);
    } else if (ctx.state == GameState::CAMPAIGN_WON) {
        drawStatusBanner("CAMPAIGN COMPLETE!", "Press Space or R to play again",
                         0.30f, 0.90f, 0.45f, windowWidth, windowHeight);
    } else if (ctx.state == GameState::PAUSED) {
        drawStatusBanner("PAUSED", "Press P to resume  |  R to retry",
                         0.95f, 0.80f, 0.20f, windowWidth, windowHeight);
    } else if (ctx.state == GameState::MENU) {
        drawStatusBanner("ORBIT LAUNCHER 3D", "Press Space to start",
                         0.45f, 0.80f, 1.0f, windowWidth, windowHeight);
    }

    // Controls guide (bottom-left, two short lines)
    glColor3f(0.70f, 0.78f, 0.90f);
    drawBitmapText(MARGIN, MARGIN + 18.0f,
                   "Arrows: aim / power   W/S: pitch",
                   GLUT_BITMAP_HELVETICA_12);
    drawBitmapText(MARGIN, MARGIN,
                   "Space: launch   T: burst   P: pause   R: reset",
                   GLUT_BITMAP_HELVETICA_12);

    glPopAttrib();

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}
