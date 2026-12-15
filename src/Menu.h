#pragma once

#include "Game.h"
#include <string>
#include <vector>

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)
// What each menu offers and what choosing it does. MenuView draws it.

struct MenuItem {
    std::string label;
    void (*activate)(GameContext& ctx);
    bool isEnabled = true;
};

// Entries of the current screen; empty while aiming or flying.
std::vector<MenuItem> menuItems(const GameContext& ctx);

// Highlights an entry, wrapping around at both ends. Level select also shows that level's planet.
void selectMenuItem(GameContext& ctx, int index);
void activateMenuItem(GameContext& ctx);

// The Esc key: one screen back, pausing a flight, or quitting from the title screen.
void goBack(GameContext& ctx);
