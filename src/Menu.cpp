#include "Menu.h"
#include <cstddef>

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)

namespace {
void openTitle(GameContext& ctx) {
    setState(ctx, GameState::MENU);
}

void openHelp(GameContext& ctx) {
    setState(ctx, GameState::HELP);
}

void openLevelSelect(GameContext& ctx) {
    setState(ctx, GameState::LEVEL_SELECT);
    selectMenuItem(ctx, ctx.currentLevelIndex);
}

// The first level that is not finished yet, or level 1 once all are.
int nextUnfinishedLevel(const GameContext& ctx) {
    for (int i = 0; i < LEVEL_COUNT; ++i) {
        if (ctx.records[static_cast<std::size_t>(i)].bestScore == 0) {
            return i;
        }
    }
    return 0;
}

std::vector<MenuItem> levelItems(const GameContext& ctx) {
    std::vector<MenuItem> items;
    for (int i = 0; i < LEVEL_COUNT; ++i) {
        const LevelData& level = ctx.levels[static_cast<std::size_t>(i)];
        items.push_back({std::to_string(level.id) + "  " + level.name,
                         [](GameContext& game) { loadLevel(game, game.menuIndex); },
                         isLevelUnlocked(ctx, i)});
    }
    items.push_back({"Back", openTitle});
    return items;
}
} // namespace

std::vector<MenuItem> menuItems(const GameContext& ctx) {
    switch (ctx.state) {
    case GameState::MENU:
        return {
            {totalStars(ctx) == 0 ? "Start" : "Continue",
             [](GameContext& game) { loadLevel(game, nextUnfinishedLevel(game)); }},
            {"Levels", openLevelSelect},
            {"How to play", openHelp},
            {"Quit", [](GameContext& game) { game.quitRequested = true; }}
        };
    case GameState::LEVEL_SELECT:
        return levelItems(ctx);
    case GameState::HELP:
        return {{"Back", openTitle}};
    case GameState::PAUSED:
        return {
            {"Resume", [](GameContext& game) { setState(game, GameState::FLYING); }},
            {"Retry", retryLevel},
            {"Levels", openLevelSelect}
        };
    case GameState::CRASHED:
        return {{"Retry", retryLevel}, {"Levels", openLevelSelect}};
    case GameState::LEVEL_WON:
        return {
            {"Next level", [](GameContext& game) { loadLevel(game, game.currentLevelIndex + 1); }},
            {"Replay", retryLevel},
            {"Levels", openLevelSelect}
        };
    case GameState::CAMPAIGN_WON:
        return {{"Levels", openLevelSelect}, {"Replay", retryLevel}, {"Title screen", openTitle}};
    case GameState::AIMING:
    case GameState::FLYING:
        break;
    }
    return {};
}

void selectMenuItem(GameContext& ctx, int index) {
    const int count = static_cast<int>(menuItems(ctx).size());
    if (count == 0) {
        return;
    }
    const int selected = (index + count) % count;
    if (selected != ctx.menuIndex) {
        ctx.pendingSound = GameSound::MENU_MOVE;
    }
    ctx.menuIndex = selected;
    const bool showsLevel = ctx.state == GameState::LEVEL_SELECT && ctx.menuIndex < LEVEL_COUNT;
    if (showsLevel && ctx.menuIndex != ctx.currentLevelIndex) {
        prepareLevel(ctx, ctx.menuIndex);
    }
}

void activateMenuItem(GameContext& ctx) {
    const std::vector<MenuItem> items = menuItems(ctx);
    if (items.empty()) {
        return;
    }
    const MenuItem& item = items[static_cast<std::size_t>(ctx.menuIndex)];
    if (item.isEnabled) {
        item.activate(ctx);
    }
}

void goBack(GameContext& ctx) {
    switch (ctx.state) {
    case GameState::MENU:
        ctx.quitRequested = true;
        break;
    case GameState::LEVEL_SELECT:
    case GameState::HELP:
        openTitle(ctx);
        break;
    case GameState::FLYING:
        setState(ctx, GameState::PAUSED);
        break;
    default:
        openLevelSelect(ctx);
        break;
    }
}
