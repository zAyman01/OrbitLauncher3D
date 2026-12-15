#include "HUD.h"
#include "Ui.h"
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <string>

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)

namespace {
constexpr float MARGIN = 28.0f;
constexpr float LINE = 26.0f;
constexpr float GAUGE_WIDTH = 220.0f;
constexpr float GAUGE_HEIGHT = 8.0f;
constexpr float MESSAGE_SECONDS = 1.4f;

std::string formatNumber(const char* format, float number) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), format, static_cast<double>(number));
    return buffer;
}

void drawGauge(float x, float y, float fill, const Color& color) {
    const Color track{0.30f, 0.36f, 0.45f, 0.55f};
    drawRect({x, y, GAUGE_WIDTH, GAUGE_HEIGHT}, track, track);
    drawRect({x, y, GAUGE_WIDTH * fill, GAUGE_HEIGHT}, color, color);
}

void drawFuel(const GameContext& ctx, float y) {
    const float ratio = ctx.fuel / currentLevel(ctx).maxFuel;
    const Color& color = (ratio > 0.5f) ? GO_GREEN : (ratio > 0.25f) ? SUN_GOLD : ALERT_RED;
    drawText(MARGIN, y, "Fuel", SMALL_TEXT, MUTED);
    drawText(MARGIN + GAUGE_WIDTH, y, formatNumber("%.0f%%", ratio * 100.0f), SMALL_TEXT, ICE_WHITE,
             Align::RIGHT);
    drawGauge(MARGIN, y + 22.0f, ratio, color);
}

// Top-left: where you are and what is left to do.
void drawMission(const GameContext& ctx) {
    const LevelData& level = currentLevel(ctx);
    drawText(MARGIN, MARGIN, std::to_string(level.id) + "  " + level.name, BODY_TEXT, ICE_WHITE);
    drawText(MARGIN, MARGIN + 30.0f,
             "Ring " + std::to_string(ctx.nextCheckpoint) + " of " + std::to_string(level.checkpoints.size()) +
             "    Attempt " + std::to_string(ctx.attempts), SMALL_TEXT, MUTED);
    drawFuel(ctx, MARGIN + 64.0f);
}

// Top-right: points collected so far in this attempt, and the score to beat.
void drawScore(const GameContext& ctx, float right) {
    const LevelRecord& record = ctx.records[static_cast<std::size_t>(ctx.currentLevelIndex)];
    drawText(right, MARGIN - 8.0f, formatPoints(ctx.score.total()), HEADING_TEXT, ICE_WHITE, Align::RIGHT);
    if (record.bestScore > 0) {
        drawText(right, MARGIN + 40.0f, "Best " + formatPoints(record.bestScore), SMALL_TEXT, MUTED, Align::RIGHT);
    }
}

void drawReadout(float right, float y, const std::string& label, const std::string& reading) {
    drawText(right - 100.0f, y + 4.0f, label, SMALL_TEXT, MUTED, Align::RIGHT);
    drawText(right, y, reading, BODY_TEXT, ICE_WHITE, Align::RIGHT);
}

// Bottom-right: aim settings before launch, live flight data after it.
void drawInstruments(const GameContext& ctx, float right, float bottom) {
    if (ctx.state == GameState::AIMING) {
        drawReadout(right, bottom - 3.0f * LINE, "Yaw", formatNumber("%.0f deg", ctx.yawDeg));
        drawReadout(right, bottom - 2.0f * LINE, "Pitch", formatNumber("%.0f deg", ctx.pitchDeg));
        drawReadout(right, bottom - LINE, "Power", formatNumber("%.0f%%", ctx.power * 100.0f));
        return;
    }
    const Body& planet = currentLevel(ctx).planet;
    const float altitude = std::max(0.0f, distance(ctx.satPos, planet.pos) - planet.radius);
    drawReadout(right, bottom - 2.0f * LINE, "Speed", formatNumber("%.1f", length(ctx.satVel)));
    drawReadout(right, bottom - LINE, "Altitude", formatNumber("%.1f", altitude));
}

void drawKeyHints(const GameContext& ctx, float bottom) {
    const bool isAiming = ctx.state == GameState::AIMING;
    drawText(MARGIN, bottom - 2.0f * 22.0f,
             isAiming ? "Left/Right  yaw      W/S  pitch      Up/Down  power" : "T  engine burst      R  retry",
             SMALL_TEXT, MUTED);
    drawText(MARGIN, bottom - 22.0f,
             isAiming ? "Space  launch      C  camera      Esc  levels" : "C  camera      Esc  pause",
             SMALL_TEXT, MUTED);
}

void drawMessage(const GameContext& ctx, float centerX, float y) {
    const float age = ctx.simTime - ctx.messageTime;
    if (ctx.message.empty() || age > MESSAGE_SECONDS) {
        return;
    }
    Color color = SUN_GOLD;
    color.a = 1.0f - age / MESSAGE_SECONDS;
    drawText(centerX, y - age * 24.0f, ctx.message, HEADING_TEXT, color, Align::CENTER);
}
} // namespace

void renderHUD(const GameContext& ctx, int windowWidth, int windowHeight) {
    const float width = static_cast<float>(windowWidth);
    const float height = static_cast<float>(windowHeight);

    beginUi(width, height);
    drawMission(ctx);
    drawScore(ctx, width - MARGIN);
    drawInstruments(ctx, width - MARGIN, height - MARGIN);
    drawKeyHints(ctx, height - MARGIN);
    drawMessage(ctx, width * 0.5f, height * 0.16f);
    endUi();
}
