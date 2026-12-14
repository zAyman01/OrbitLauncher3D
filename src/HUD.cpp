#include "HUD.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)

namespace {
constexpr float MARGIN = 20.0f;
constexpr float LINE_HEIGHT = 26.0f;
constexpr float FUEL_BAR_WIDTH = 200.0f;
constexpr float FUEL_BAR_HEIGHT = 16.0f;
constexpr float PI_F = 3.14159265f;
constexpr const char* BEST_SCORE_FILE = "best_score.txt";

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

// Five-point star: filled (earned) or outline only (not earned).
void drawStar(float cx, float cy, float outerR, bool filled) {
    const float innerR = outerR * 0.42f;
    const int count = filled ? 11 : 10;
    glBegin(filled ? GL_TRIANGLE_FAN : GL_LINE_LOOP);
    if (filled) {
        glVertex2f(cx, cy);
    }
    for (int i = 0; i < count; ++i) {
        const float angle = PI_F * 0.5f + static_cast<float>(i) * PI_F / 5.0f;
        const float r = (i % 2 == 0) ? outerR : innerR;
        glVertex2f(cx + r * std::cos(angle), cy + r * std::sin(angle));
    }
    glEnd();
}

std::string fmt1(float v) {
    if (std::fabs(v) < 0.05f) {
        v = 0.0f;
    }
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.1f", static_cast<double>(v));
    return std::string(buf);
}

std::string fmt0(float v) {
    if (std::fabs(v) < 0.5f) {
        v = 0.0f;
    }
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.0f", static_cast<double>(v));
    return std::string(buf);
}

int bestForCurrentLevel(const GameContext& ctx) {
    const std::size_t idx = static_cast<std::size_t>(ctx.currentLevelIndex);
    if (ctx.currentLevelIndex >= 0 && idx < ctx.bestScores.size()) {
        return ctx.bestScores[idx];
    }
    return 0;
}

int totalBestScore(const GameContext& ctx) {
    int total = 0;
    for (int s : ctx.bestScores) {
        total += s;
    }
    return total;
}

// Semi-transparent centered panel: title, optional stars (stars < 0 hides them),
// text lines and a hint line.
void drawOverlayPanel(const std::string& title, int stars,
                      const std::vector<std::string>& lines, const std::string& hint,
                      float r, float g, float b,
                      int windowWidth, int windowHeight) {
    void* titleFont = GLUT_BITMAP_TIMES_ROMAN_24;
    void* textFont = GLUT_BITMAP_HELVETICA_18;

    const float winW = static_cast<float>(windowWidth);
    const float winH = static_cast<float>(windowHeight);

    float contentW = std::max(textWidth(title, titleFont), textWidth(hint, textFont));
    for (const std::string& line : lines) {
        contentW = std::max(contentW, textWidth(line, textFont));
    }
    if (stars >= 0) {
        contentW = std::max(contentW, 132.0f);
    }

    const float starsH = (stars >= 0) ? 46.0f : 0.0f;
    const float boxW = contentW + 70.0f;
    const float boxH = 16.0f + 24.0f + 8.0f + starsH +
                       24.0f * static_cast<float>(lines.size()) + 18.0f + 14.0f;
    const float boxX = std::max(4.0f, (winW - boxW) * 0.5f);
    const float boxY = std::max(4.0f, (winH - boxH) * 0.5f);

    // Translucent background.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.04f, 0.05f, 0.10f, 0.78f);
    drawRect(boxX, boxY, boxW, boxH);
    glDisable(GL_BLEND);

    glColor3f(r, g, b);
    drawRectOutline(boxX, boxY, boxW, boxH);

    float y = boxY + boxH - 16.0f;

    y -= 24.0f;
    glColor3f(r, g, b);
    drawBitmapText(std::max(4.0f, (winW - textWidth(title, titleFont)) * 0.5f), y, title, titleFont);
    y -= 8.0f;

    if (stars >= 0) {
        const float starR = 16.0f;
        const float spacing = 44.0f;
        const float firstX = winW * 0.5f - spacing;
        const float cy = y - 18.0f;
        for (int i = 0; i < 3; ++i) {
            const float cx = firstX + static_cast<float>(i) * spacing;
            if (i < stars) {
                glColor3f(1.0f, 0.82f, 0.20f);
                drawStar(cx, cy, starR, true);
            } else {
                glColor3f(0.50f, 0.55f, 0.65f);
                drawStar(cx, cy, starR, false);
            }
        }
        y -= starsH;
    }

    glColor3f(0.90f, 0.95f, 1.0f);
    for (const std::string& line : lines) {
        y -= 18.0f;
        drawBitmapText(std::max(4.0f, (winW - textWidth(line, textFont)) * 0.5f), y, line, textFont);
        y -= 6.0f;
    }

    y -= 18.0f;
    glColor3f(0.70f, 0.78f, 0.90f);
    drawBitmapText(std::max(4.0f, (winW - textWidth(hint, textFont)) * 0.5f), y, hint, textFont);
}
} // namespace

void loadBestScores(GameContext& ctx) {
    std::ifstream in(BEST_SCORE_FILE);
    if (!in) {
        return; // No file yet: keep the defaults.
    }
    auto loaded = ctx.bestScores;
    for (std::size_t i = 0; i < loaded.size(); ++i) {
        int value = 0;
        if (!(in >> value)) {
            break; // Short or damaged file: keep what we have for the rest.
        }
        loaded[i] = std::max(0, value);
    }
    ctx.bestScores = loaded;
}

void saveBestScores(const GameContext& ctx) {
    auto merged = ctx.bestScores;
    for (int& score : merged) {
        score = std::max(0, score);
    }
    {
        std::ifstream in(BEST_SCORE_FILE);
        if (in) {
            for (std::size_t i = 0; i < merged.size(); ++i) {
                int value = 0;
                if (!(in >> value)) {
                    break;
                }
                merged[i] = std::max(merged[i], std::max(0, value));
            }
        }
    }
    std::ofstream out(BEST_SCORE_FILE, std::ios::trunc);
    if (!out) {
        return;
    }
    for (std::size_t i = 0; i < merged.size(); ++i) {
        out << merged[i] << (i + 1 < merged.size() ? ' ' : '\n');
    }
}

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

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_COLOR_BUFFER_BIT);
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
        const std::string levelLine = "Level " + std::to_string(lvl.id) + "/" +
                                      std::to_string(ctx.levels.size()) + ": " + levelName;
        const std::string checkpointLine =
            "Checkpoints: " + std::to_string(passed) + "/" + std::to_string(total);
        const std::string attemptLine = "Attempt: " + std::to_string(ctx.attempts);

        glColor3f(0.90f, 0.95f, 1.0f);
        drawBitmapText(MARGIN, top, levelLine, GLUT_BITMAP_HELVETICA_18);
        drawBitmapText(MARGIN, top - LINE_HEIGHT, checkpointLine, GLUT_BITMAP_HELVETICA_18);
        drawBitmapText(MARGIN, top - 2.0f * LINE_HEIGHT, attemptLine, GLUT_BITMAP_HELVETICA_18);

        // Fuel bar
        float fuelFrac = 0.0f;
        if (lvl.maxFuel > 0.0f) {
            fuelFrac = std::clamp(ctx.fuel / lvl.maxFuel, 0.0f, 1.0f);
        }
        const int fuelPercent = static_cast<int>(fuelFrac * 100.0f + 0.5f);
        const std::string fuelPercentText = std::to_string(fuelPercent) + "%";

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
                       fuelPercentText,
                       GLUT_BITMAP_HELVETICA_18);

        // Live telemetry (top-right when room permits; stacked below fuel bar on narrow windows).
        const float speed = length(ctx.satVel);
        const float altitude =
            std::max(0.0f, distance(ctx.satPos, lvl.planet.pos) - lvl.planet.radius);

        std::vector<std::string> telemetry;
        telemetry.push_back("Speed: " + fmt1(speed) + " u/s");
        telemetry.push_back("Altitude: " + fmt1(altitude) + " u");
        telemetry.push_back("Best Score: " + std::to_string(bestForCurrentLevel(ctx)));
        if (ctx.state == GameState::AIMING) {
            telemetry.push_back("Yaw: " + fmt0(ctx.yawDeg) + " deg");
            telemetry.push_back("Pitch: " + fmt0(ctx.pitchDeg) + " deg");
            telemetry.push_back("Power: " + fmt0(std::clamp(ctx.power, 0.0f, 1.0f) * 100.0f) + "%");
        }

        float leftColumnEnd = MARGIN + std::max({
            textWidth(levelLine, GLUT_BITMAP_HELVETICA_18),
            textWidth(checkpointLine, GLUT_BITMAP_HELVETICA_18),
            textWidth(attemptLine, GLUT_BITMAP_HELVETICA_18)
        });
        leftColumnEnd = std::max(
            leftColumnEnd,
            barX + barW + 10.0f + textWidth(fuelPercentText, GLUT_BITMAP_HELVETICA_18));

        float maxTelemetryW = 0.0f;
        for (const std::string& line : telemetry) {
            maxTelemetryW = std::max(maxTelemetryW, textWidth(line, GLUT_BITMAP_HELVETICA_18));
        }

        const bool fitsTopRight =
            static_cast<float>(windowWidth) - MARGIN - maxTelemetryW >= leftColumnEnd + MARGIN;

        glColor3f(0.90f, 0.95f, 1.0f);
        for (std::size_t i = 0; i < telemetry.size(); ++i) {
            const float w = textWidth(telemetry[i], GLUT_BITMAP_HELVETICA_18);
            const float x = fitsTopRight
                ? std::max(MARGIN, static_cast<float>(windowWidth) - MARGIN - w)
                : MARGIN;
            const float y = fitsTopRight
                ? top - static_cast<float>(i) * LINE_HEIGHT
                : fuelY - static_cast<float>(i + 1) * LINE_HEIGHT;
            drawBitmapText(x, y, telemetry[i], GLUT_BITMAP_HELVETICA_18);
        }
    }

    // Status overlays
    const int stars = std::clamp(ctx.lastLevelStars, 0, 3);
    if (ctx.state == GameState::CRASHED) {
        std::vector<std::string> lines;
        if (ctx.crashReason != nullptr && ctx.crashReason[0] != '\0') {
            lines.push_back(ctx.crashReason);
        }
        drawOverlayPanel("CRASHED!", -1, lines, "Press R or Space to retry",
                         0.95f, 0.25f, 0.25f, windowWidth, windowHeight);
    } else if (ctx.state == GameState::LEVEL_WON) {
        std::vector<std::string> lines;
        lines.push_back("Level Score: " + std::to_string(ctx.lastLevelScore));
        lines.push_back("Best Score: " + std::to_string(bestForCurrentLevel(ctx)));
        lines.push_back("Total Score: " + std::to_string(totalBestScore(ctx)));
        drawOverlayPanel("LEVEL COMPLETE!", stars, lines,
                         "Press Space for next level  |  R to replay",
                         0.30f, 0.90f, 0.45f, windowWidth, windowHeight);
    } else if (ctx.state == GameState::CAMPAIGN_WON) {
        std::vector<std::string> lines;
        lines.push_back("Final Level Score: " + std::to_string(ctx.lastLevelScore));
        lines.push_back("Total Score: " + std::to_string(totalBestScore(ctx)));
        drawOverlayPanel("CAMPAIGN COMPLETE!", stars, lines,
                         "Press Space or R to play again",
                         0.30f, 0.90f, 0.45f, windowWidth, windowHeight);
    } else if (ctx.state == GameState::PAUSED) {
        drawOverlayPanel("PAUSED", -1, std::vector<std::string>(),
                         "Press P to resume  |  R to retry",
                         0.95f, 0.80f, 0.20f, windowWidth, windowHeight);
    } else if (ctx.state == GameState::MENU) {
        drawOverlayPanel("ORBIT LAUNCHER 3D", -1, std::vector<std::string>(),
                         "Press Space to start",
                         0.45f, 0.80f, 1.0f, windowWidth, windowHeight);
    }

    // Controls guide (bottom-left, three short lines)
    glColor3f(0.70f, 0.78f, 0.90f);
    drawBitmapText(MARGIN, MARGIN + 36.0f,
                   "Arrows: aim / power   W/S: pitch",
                   GLUT_BITMAP_HELVETICA_12);
    drawBitmapText(MARGIN, MARGIN + 18.0f,
                   "Space: launch   T: burst   P: pause   R: reset",
                   GLUT_BITMAP_HELVETICA_12);
    drawBitmapText(MARGIN, MARGIN,
                   "C: camera   J/L/I/K or mouse drag: orbit",
                   GLUT_BITMAP_HELVETICA_12);

    glPopAttrib();

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}
