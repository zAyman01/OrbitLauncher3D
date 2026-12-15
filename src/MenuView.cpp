#include "MenuView.h"
#include "Menu.h"
#include "Ui.h"
#include <algorithm>
#include <cstddef>
#include <utility>
#include <string>
#include <vector>

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)
// Every screen shares one layout: a left column with a heading, details, and entries, while the
// 3D scene stays visible on the right.

namespace {
constexpr float LEFT = 72.0f;
constexpr float COLUMN_WIDTH = 460.0f;
constexpr float ITEM_HEIGHT = 40.0f;
constexpr float LINE = 27.0f;

// Keeps the explosion in view for a moment before the crash menu covers it.
constexpr float CRASH_MENU_DELAY = 0.9f;

float headingTop(float windowHeight) {
    return windowHeight * 0.11f;
}

// First menu entry: directly below the details that each screen shows under its heading.
float itemsTop(GameState state, float windowHeight) {
    switch (state) {
    case GameState::LEVEL_SELECT:
        return headingTop(windowHeight) + 70.0f;
    case GameState::HELP:
        return headingTop(windowHeight) + 476.0f;
    case GameState::LEVEL_WON:
    case GameState::CAMPAIGN_WON:
        return headingTop(windowHeight) + 352.0f;
    default:
        return windowHeight * 0.44f;
    }
}

Rect itemRect(GameState state, int index, float windowHeight) {
    return {LEFT, itemsTop(state, windowHeight) + static_cast<float>(index) * ITEM_HEIGHT, COLUMN_WIDTH, ITEM_HEIGHT};
}

bool isMenuVisible(const GameContext& ctx) {
    const bool isExploding = ctx.state == GameState::CRASHED && ctx.stateTime < CRASH_MENU_DELAY;
    return !menuItems(ctx).empty() && !isExploding;
}

const char* rankName(int stars) {
    if (stars >= 3 * LEVEL_COUNT) {
        return "Orbital legend";
    }
    if (stars >= 18) {
        return "Commander";
    }
    if (stars >= 10) {
        return "Captain";
    }
    return (stars >= 4) ? "Pilot" : "Cadet";
}

void drawItems(const GameContext& ctx, float windowHeight) {
    const std::vector<MenuItem> items = menuItems(ctx);
    for (std::size_t i = 0; i < items.size(); ++i) {
        const int index = static_cast<int>(i);
        const Rect rect = itemRect(ctx.state, index, windowHeight);
        const bool isSelected = index == ctx.menuIndex;
        if (isSelected) {
            drawRect(rect, {0.98f, 0.75f, 0.33f, 0.24f}, {0.98f, 0.75f, 0.33f, 0.0f});
            drawRect({rect.x, rect.y, 4.0f, rect.h}, SUN_GOLD, SUN_GOLD);
        }
        const Color color = !items[i].isEnabled ? Color{0.42f, 0.48f, 0.56f} : isSelected ? ICE_WHITE : MUTED;
        drawText(rect.x + 20.0f, rect.y + 8.0f, items[i].label, BODY_TEXT, color);
    }
}

void drawHeading(const std::string& heading, float y, const Color& color) {
    drawText(LEFT, y, heading, HEADING_TEXT, color);
}

void drawTitleScreen(const GameContext& ctx, float windowHeight) {
    drawText(LEFT - 4.0f, windowHeight * 0.17f, "Orbit Launcher", TITLE_TEXT, ICE_WHITE);
    drawText(LEFT, windowHeight * 0.17f + 92.0f, "One launch. Every ring. Let gravity do the rest.",
             BODY_TEXT, MUTED);

    const float y = windowHeight - 86.0f;
    drawText(LEFT, y, rankName(totalStars(ctx)), BODY_TEXT, SUN_GOLD);
    drawText(LEFT, y + 30.0f,
             std::to_string(totalStars(ctx)) + " of " + std::to_string(3 * LEVEL_COUNT) +
                 " stars      Total score " + formatPoints(totalBestScore(ctx)),
             SMALL_TEXT, MUTED);
}

void drawLevelSelect(const GameContext& ctx, float windowWidth, float windowHeight) {
    drawHeading("Levels", headingTop(windowHeight), ICE_WHITE);
    for (int i = 0; i < LEVEL_COUNT; ++i) {
        const LevelRecord& record = ctx.records[static_cast<std::size_t>(i)];
        const Rect rect = itemRect(ctx.state, i, windowHeight);
        if (!isLevelUnlocked(ctx, i)) {
            drawText(rect.x + rect.w, rect.y + 11.0f, "Locked", SMALL_TEXT, {0.42f, 0.48f, 0.56f}, Align::RIGHT);
            continue;
        }
        drawStars(rect.x + 280.0f, rect.y + rect.h * 0.5f, 9.0f, record.stars);
        if (record.bestScore > 0) {
            drawText(rect.x + rect.w, rect.y + 8.0f, formatPoints(record.bestScore), BODY_TEXT, ICE_WHITE,
                     Align::RIGHT);
        }
    }

    if (ctx.menuIndex >= LEVEL_COUNT) {
        return;
    }
    const LevelData& level = currentLevel(ctx);
    // Under the planet on the right, which is the world this text describes.
    const float right = windowWidth - LEFT;
    const std::string previousLevel = std::to_string(ctx.menuIndex);
    drawText(right, windowHeight - 104.0f, level.planetName, HEADING_TEXT, SUN_GOLD, Align::RIGHT);
    drawText(right, windowHeight - 52.0f,
             isLevelUnlocked(ctx, ctx.menuIndex) ? level.briefing
                                                 : "Finish level " + previousLevel + " to unlock this one.",
             BODY_TEXT, MUTED, Align::RIGHT);
}

void drawHelp(float windowHeight) {
    struct Control {
        const char* key;
        const char* effect;
    };
    constexpr Control CONTROLS[] = {
        {"Left / Right", "Turn the launch direction"},
        {"W / S", "Tilt it up or down"},
        {"Up / Down", "Change launch power, which costs fuel"},
        {"Space", "Launch"},
        {"T", "Short engine burst, costs 10 fuel"},
        {"R", "Retry, costs 100 points"},
        {"Mouse, wheel", "Turn and zoom the camera"},
        {"C", "Overview, top-down, or follow camera"},
        {"F", "Full screen"},
        {"M", "Sound on or off"}
    };
    const float top = headingTop(windowHeight);
    drawHeading("How to play", top, ICE_WHITE);
    drawText(LEFT, top + 60.0f, "Fly through the green ring first. Gravity bends your path.", BODY_TEXT, MUTED);
    drawText(LEFT, top + 60.0f + LINE, "Ring centers, blue fuel cells, spare fuel, and speed all score.",
             BODY_TEXT, MUTED);
    float y = top + 140.0f;
    for (const Control& control : CONTROLS) {
        drawText(LEFT, y, control.key, BODY_TEXT, SUN_GOLD);
        drawText(LEFT + 170.0f, y, control.effect, BODY_TEXT, ICE_WHITE);
        y += LINE + 5.0f;
    }
}

void drawScoreLine(float y, const std::string& label, int points) {
    drawText(LEFT, y, label, BODY_TEXT, MUTED);
    drawText(LEFT + 300.0f, y, formatPoints(points), BODY_TEXT, ICE_WHITE, Align::RIGHT);
}

void drawWinReport(const GameContext& ctx, const std::string& heading, float windowHeight) {
    const Score& score = ctx.score;
    float y = headingTop(windowHeight);
    drawHeading(heading, y, GO_GREEN);
    drawStars(LEFT, y + 80.0f, 18.0f, ctx.earnedStars);

    y += 122.0f;
    const std::pair<const char*, int> lines[] = {
        {"Level cleared", score.clear}, {"Ring accuracy", score.rings}, {"Fuel cells", score.cells},
        {"Fuel left", score.fuel},      {"Fast flight", score.time},    {"Retries", score.retries}
    };
    for (const auto& [label, points] : lines) {
        drawScoreLine(y, label, points);
        y += LINE;
    }
    drawText(LEFT, y + 8.0f, formatPoints(score.total()), HEADING_TEXT, SUN_GOLD);
    if (ctx.isNewRecord) {
        drawText(LEFT + 150.0f, y + 24.0f, "New best", BODY_TEXT, GO_GREEN);
    }
}
} // namespace

void renderMenu(const GameContext& ctx, int windowWidth, int windowHeight) {
    if (!isMenuVisible(ctx)) {
        return;
    }
    const float width = static_cast<float>(windowWidth);
    const float height = static_cast<float>(windowHeight);

    beginUi(width, height);
    const float shadeWidth = std::max(width * 0.62f, LEFT + COLUMN_WIDTH + 260.0f);
    drawRect({0.0f, 0.0f, shadeWidth, height}, {0.0f, 0.01f, 0.03f, 0.88f}, {0.0f, 0.01f, 0.03f, 0.0f});
    switch (ctx.state) {
    case GameState::MENU:
        drawTitleScreen(ctx, height);
        break;
    case GameState::LEVEL_SELECT:
        drawLevelSelect(ctx, width, height);
        break;
    case GameState::HELP:
        drawHelp(height);
        break;
    case GameState::PAUSED:
        drawHeading("Paused", height * 0.30f, ICE_WHITE);
        break;
    case GameState::CRASHED:
        drawHeading(ctx.crashReason, height * 0.30f, ALERT_RED);
        break;
    case GameState::LEVEL_WON:
        drawWinReport(ctx, "Level complete", height);
        break;
    case GameState::CAMPAIGN_WON:
        drawWinReport(ctx, "Final level complete", height);
        break;
    case GameState::AIMING:
    case GameState::FLYING:
        break;
    }
    drawItems(ctx, height);
    endUi();
}

int menuItemAt(const GameContext& ctx, int windowHeight, int mouseX, int mouseY) {
    if (!isMenuVisible(ctx)) {
        return -1;
    }
    const int count = static_cast<int>(menuItems(ctx).size());
    const float x = static_cast<float>(mouseX);
    const float y = static_cast<float>(mouseY);
    for (int i = 0; i < count; ++i) {
        const Rect rect = itemRect(ctx.state, i, static_cast<float>(windowHeight));
        if (x >= rect.x && x < rect.x + rect.w && y >= rect.y && y < rect.y + rect.h) {
            return i;
        }
    }
    return -1;
}
